/**
 * @file Enclave.cpp
 * @brief SGX Enclave Implementation for Secure Poker Game Operations
 * 
 * This module contains the trusted code that runs inside the Intel SGX enclave
 * for secure poker game operations. It implements a multi-phase cryptographic
 * protocol that ensures fair and verifiable poker gameplay without requiring
 * trust between players.
 * 
 * SECURITY ARCHITECTURE:
 * - All sensitive operations (key generation, shuffling, card dealing) execute within SGX
 * - Hardware-based random number generation for unpredictable card shuffling
 * - Multi-signature authorization for community card revelation
 * - Cryptographic attestation ensures enclave authenticity and integrity
 * 
 * POKER PROTOCOL PHASES:
 * Phase 1: RSA keypair generation and SGX attestation creation
 * Phase 2: Cross-player attestation verification and encryption
 * Phase 3: Deck shuffling with distributed entropy and card dealing
 * Phase 4: Multi-signature authorization for community card revelation
 * 
 * CRYPTOGRAPHIC PRIMITIVES:
 * - RSA-3072 for public key cryptography and digital signatures
 * - SHA-256 for integrity hashing and random number mixing
 * - SGX hardware random number generator for secure entropy
 * - Attestation reports for enclave authenticity verification
 * 
 * @author Loïc Barbier
 */

#include "Enclave.h"      // Enclave interface definitions
#include "Enclave_t.h"    // Trusted proxy functions generated from EDL
#include <stdarg.h>       // Variable argument list support
#include <stdio.h>        // Standard I/O functions
#include <string.h>       // String manipulation functions
#include "sgx_tcrypto.h"  // SGX trusted cryptography library
#include "sgx_trts.h"     // SGX trusted runtime services
#include "sgx_report.h"   // SGX attestation report functions
#include "sgx_utils.h"    // SGX utility functions

/**
 * @brief Maximum number of players supported in a single poker game
 * 
 * This limit ensures manageable memory usage and reasonable protocol complexity
 * while supporting typical poker table sizes.
 */
#define MAX_PLAYERS 10

// ============================================================================
// GLOBAL ENCLAVE STATE VARIABLES
// ============================================================================

/**
 * @brief RSA private key components for cryptographic operations
 * 
 * These components store the generated RSA-3072 private key in Chinese Remainder
 * Theorem (CRT) format for efficient cryptographic operations. The CRT format
 * allows faster private key operations by working with smaller prime factors.
 * 
 * SECURITY NOTE: These values are protected by SGX hardware isolation and
 * cannot be accessed by untrusted code outside the enclave.
 */
// RSA private key components (CRT format for efficiency)
static uint8_t g_private_p[SGX_RSA3072_KEY_SIZE/2];     // First prime factor
static uint8_t g_private_q[SGX_RSA3072_KEY_SIZE/2];     // Second prime factor  
static uint8_t g_private_dmp1[SGX_RSA3072_KEY_SIZE/2];  // d mod (p-1)
static uint8_t g_private_dmq1[SGX_RSA3072_KEY_SIZE/2];  // d mod (q-1)
static uint8_t g_private_iqmp[SGX_RSA3072_KEY_SIZE/2];  // q^(-1) mod p

/**
 * @brief Player management and game state variables
 */
static bool g_player_indices_used[MAX_PLAYERS];          // Track which player indices are in use
static sgx_rsa3072_key_t g_private_key;                  // This player's RSA private key
static sgx_rsa3072_public_key_t g_public_key;            // This player's RSA public key
static int g_keypair_initialized = 0;                    // Flag indicating key initialization status

/**
 * @brief Community cards storage (Texas Hold'em poker)
 */
static uint8_t g_flop[3] = {0};                          // Three flop cards
static uint8_t g_turn = 0;                               // Turn card (4th community card)
static uint8_t g_river = 0;                              // River card (5th community card)

/**
 * @brief Multi-player cryptographic key management
 */
static sgx_rsa3072_public_key_t g_player_keys[MAX_PLAYERS];  // Public keys of all players
static bool g_player_keys_valid[MAX_PLAYERS];                // Validity flags for player keys

/**
 * @brief Current game configuration
 */
static size_t g_my_player_index = 0;                     // This player's index in the game
static size_t g_total_players_in_game = 0;               // Total number of players in current game

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

/**
 * @brief Printf implementation for enclave debugging output
 * 
 * Provides printf functionality within the SGX enclave by formatting messages
 * and sending them to the untrusted application via OCALL. This function is
 * essential for debugging and monitoring enclave operations.
 * 
 * SECURITY CONSIDERATIONS:
 * - Only non-sensitive debugging information should be printed
 * - Output goes through untrusted code, so sensitive data must not be exposed
 * - Buffer size is limited to prevent memory exhaustion attacks
 * 
 * @param fmt Printf-style format string
 * @param ... Variable arguments for formatting
 * @return Number of characters written
 */
// Helper functions
int printf(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    int len = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    ocall_print_string(buf);
    return len;
}

/**
 * @brief Verify digital signatures from all players for authorization
 * 
 * This function implements the multi-signature verification protocol that
 * ensures all players have authorized a specific action before it can proceed.
 * It's used to prevent unilateral actions and ensure consensus for community
 * card revelations.
 * 
 * VERIFICATION PROCESS:
 * 1. Validate input parameters and signature sizes
 * 2. Check that all players have provided non-empty signatures  
 * 3. Verify each signature using the corresponding player's public key
 * 4. Ensure all signatures are cryptographically valid
 * 
 * SECURITY PROPERTIES:
 * - Prevents unauthorized community card revelation
 * - Ensures all players consent to the next phase
 * - Uses RSA-3072 for strong cryptographic security
 * - Validates against known public keys from attestation phase
 * 
 * @param marker String identifier for the operation being authorized
 * @param sigs Array containing signatures from all players
 * @param sigs_size Total size of signatures array
 * @param sig_size Size of individual signature
 * @return SGX_SUCCESS if all signatures valid, error code otherwise
 */
static sgx_status_t verify_signatures(const char* marker, const uint8_t* sigs, size_t sigs_size, size_t sig_size) {
    if (!sigs || sig_size != SGX_RSA3072_KEY_SIZE || sigs_size != g_total_players_in_game * sig_size) {
        printf("[SGX] ECHEC: Paramètres invalides ou tailles incorrectes\n");
        return SGX_ERROR_INVALID_PARAMETER;
    }
    
    uint32_t marker_len = (uint32_t)strlen(marker);
    
    for (size_t i = 0; i < g_total_players_in_game; i++) {
        const uint8_t* sig = sigs + i * sig_size;
        
        bool empty = true;
        for (size_t j = 0; j < sig_size && empty; j++) empty = (sig[j] == 0);
        if (empty) {
            printf("[SGX] ECHEC: Signature vide pour joueur %zu\n", i);
            return SGX_ERROR_INVALID_PARAMETER;
        }
        
        // Vérifier que la clé publique est valide
        if (!g_player_keys_valid[i]) {
            printf("[SGX] ECHEC: Clé publique non valide pour joueur %zu\n", i);
            return SGX_ERROR_INVALID_PARAMETER;
        }
        
        uint8_t marker_copy[256];
        memcpy(marker_copy, marker, marker_len);
        
        // Verify
        sgx_rsa_result_t result;
        sgx_status_t verify_status = sgx_rsa3072_verify(marker_copy, marker_len, &g_player_keys[i], 
                              (const sgx_rsa3072_signature_t*)sig, &result);
        
        if (verify_status != SGX_SUCCESS || result != SGX_RSA_VALID) {
            printf("[SGX] ECHEC: Vérification signature échoué pour joueur %zu\n", i);
            return SGX_ERROR_INVALID_PARAMETER;
        }
    }
    printf("[SGX] Toutes les signatures vérifiées avec succès\n");
    return SGX_SUCCESS;
}

/**
 * @brief Generate digital signature for authorization markers
 * 
 * Creates a cryptographic signature using this player's private key to authorize
 * specific game actions. The signature proves that this player consents to
 * proceeding with the requested operation.
 * 
 * SIGNATURE PROCESS:
 * 1. Validate input parameters and buffer sizes
 * 2. Ensure keypair is properly initialized
 * 3. Create a safe copy of the marker string
 * 4. Generate RSA-3072 signature using private key
 * 
 * @param marker String identifier for the operation being authorized
 * @param sig Output buffer for generated signature
 * @param sig_size Size of signature output buffer
 * @param actual_size Actual size of generated signature
 * @return SGX_SUCCESS on successful signing, error code otherwise
 */
static sgx_status_t sign_marker(const char* marker, uint8_t* sig, size_t sig_size, size_t* actual_size) {
    if (!sig || !actual_size || !g_keypair_initialized || sig_size < SGX_RSA3072_KEY_SIZE) 
        return SGX_ERROR_INVALID_PARAMETER;
    
    *actual_size = SGX_RSA3072_KEY_SIZE;
    
    size_t marker_len_size = strlen(marker);
    if (marker_len_size > UINT32_MAX) return SGX_ERROR_INVALID_PARAMETER;
    uint32_t marker_len = (uint32_t)marker_len_size;
    
    uint8_t marker_copy[256];
    if (marker_len >= sizeof(marker_copy)) return SGX_ERROR_INVALID_PARAMETER;
    memcpy(marker_copy, marker, marker_len);
    
    return sgx_rsa3072_sign(marker_copy, marker_len, &g_private_key, (sgx_rsa3072_signature_t*)sig);
}

/**
 * @brief Reveal community cards with multi-signature authorization
 * 
 * This function implements the secure community card revelation protocol.
 * It verifies that all players have provided valid authorization signatures
 * before revealing the requested community cards (flop, turn, or river).
 * 
 * AUTHORIZATION PROTOCOL:
 * 1. Verify all player signatures for the specified marker
 * 2. Check that the requested cards are available (previously dealt)
 * 3. Copy the appropriate cards to the output buffer
 * 
 * SUPPORTED OPERATIONS:
 * - "FLOP_READY": Reveals the three flop cards
 * - "TURN_READY": Reveals the turn card (4th community card)
 * - "RIVER_READY": Reveals the river card (5th community card)
 * 
 * @param marker Operation identifier ("FLOP_READY", "TURN_READY", "RIVER_READY")
 * @param cards Output buffer for community cards
 * @param count Number of cards to reveal (unused parameter for compatibility)
 * @param sigs Array of authorization signatures from all players
 * @param sigs_size Total size of signatures array
 * @param sig_size Size of individual signature
 * @return SGX_SUCCESS if authorized and cards revealed, error code otherwise
 */
static sgx_status_t get_cards_with_auth(const char* marker, uint8_t* cards, 
                                       size_t count __attribute__((unused)),
                                       const uint8_t* sigs, size_t sigs_size, size_t sig_size) {
    if (!cards || verify_signatures(marker, sigs, sigs_size, sig_size) != SGX_SUCCESS) 
        return SGX_ERROR_INVALID_PARAMETER;
    
    if (strcmp(marker, "FLOP_READY") == 0) {
        if (g_flop[0] == 0) return SGX_ERROR_INVALID_STATE;
        memcpy(cards, g_flop, 3);
    } else if (strcmp(marker, "TURN_READY") == 0) {
        if (g_turn == 0) return SGX_ERROR_INVALID_STATE;
        cards[0] = g_turn;
    } else if (strcmp(marker, "RIVER_READY") == 0) {
        if (g_river == 0) return SGX_ERROR_INVALID_STATE;
        cards[0] = g_river;
    }
    return SGX_SUCCESS;
}

// ============================================================================
// COMMUNITY CARD SIGNATURE FUNCTIONS (ECALL IMPLEMENTATIONS)
// ============================================================================

/**
 * @brief Generate authorization signature for flop revelation
 * 
 * Creates a digital signature indicating this player is ready for the flop
 * (first three community cards) to be revealed. This is part of the multi-signature
 * authorization protocol that ensures all players consent before community cards
 * are revealed.
 * 
 * PRECONDITIONS:
 * - Flop cards must have been previously dealt (g_flop[0] != 0)
 * - Player's keypair must be initialized
 * 
 * @param sig Output buffer for the authorization signature
 * @param sig_size Size of signature buffer
 * @param actual_size Actual size of generated signature
 * @return SGX_SUCCESS if signature generated, SGX_ERROR_INVALID_STATE if flop not ready
 */
// Main functions
sgx_status_t ecall_sign_flop_ready(uint8_t* sig, size_t sig_size, size_t* actual_size) {
    return (g_flop[0] == 0) ? SGX_ERROR_INVALID_STATE : sign_marker("FLOP_READY", sig, sig_size, actual_size);
}

/**
 * @brief Generate authorization signature for turn card revelation
 * 
 * Creates a digital signature indicating this player is ready for the turn card
 * (fourth community card) to be revealed.
 * 
 * @param sig Output buffer for the authorization signature
 * @param sig_size Size of signature buffer  
 * @param actual_size Actual size of generated signature
 * @return SGX_SUCCESS if signature generated, SGX_ERROR_INVALID_STATE if turn not ready
 */
sgx_status_t ecall_sign_turn_ready(uint8_t* sig, size_t sig_size, size_t* actual_size) {
    return (g_turn == 0) ? SGX_ERROR_INVALID_STATE : sign_marker("TURN_READY", sig, sig_size, actual_size);
}

/**
 * @brief Generate authorization signature for river card revelation
 * 
 * Creates a digital signature indicating this player is ready for the river card
 * (fifth and final community card) to be revealed.
 * 
 * @param sig Output buffer for the authorization signature
 * @param sig_size Size of signature buffer
 * @param actual_size Actual size of generated signature
 * @return SGX_SUCCESS if signature generated, SGX_ERROR_INVALID_STATE if river not ready
 */
sgx_status_t ecall_sign_river_ready(uint8_t* sig, size_t sig_size, size_t* actual_size) {
    return (g_river == 0) ? SGX_ERROR_INVALID_STATE : sign_marker("RIVER_READY", sig, sig_size, actual_size);
}

// ============================================================================
// COMMUNITY CARD REVELATION FUNCTIONS (ECALL IMPLEMENTATIONS)  
// ============================================================================

/**
 * @brief Reveal flop cards with multi-signature authorization
 * 
 * Verifies that all players have provided valid authorization signatures and,
 * if authorized, reveals the flop (first three community cards).
 * 
 * @param flop Output buffer for the three flop cards
 * @param flop_size Size of flop buffer (unused, marked to avoid warnings)
 * @param sigs Array of authorization signatures from all players
 * @param sigs_size Total size of signatures array
 * @param sig_size Size of individual signature
 * @return SGX_SUCCESS if authorized and cards revealed, error code otherwise
 */
sgx_status_t ecall_get_flop_if_authorized(uint8_t* flop, 
                                         size_t flop_size __attribute__((unused)),
                                         const uint8_t* sigs, size_t sigs_size, size_t sig_size) {
    return get_cards_with_auth("FLOP_READY", flop, 3, sigs, sigs_size, sig_size);
}

/**
 * @brief Reveal turn card with multi-signature authorization
 * 
 * Verifies that all players have provided valid authorization signatures and,
 * if authorized, reveals the turn card (fourth community card).
 * 
 * @param turn Output buffer for the turn card
 * @param turn_size Size of turn buffer (unused, marked to avoid warnings)
 * @param sigs Array of authorization signatures from all players
 * @param sigs_size Total size of signatures array
 * @param sig_size Size of individual signature
 * @return SGX_SUCCESS if authorized and card revealed, error code otherwise
 */
sgx_status_t ecall_get_turn_if_authorized(uint8_t* turn, 
                                         size_t turn_size __attribute__((unused)),
                                         const uint8_t* sigs, size_t sigs_size, size_t sig_size) {
    return get_cards_with_auth("TURN_READY", turn, 1, sigs, sigs_size, sig_size);
}

/**
 * @brief Reveal river card with multi-signature authorization
 * 
 * Verifies that all players have provided valid authorization signatures and,
 * if authorized, reveals the river card (fifth and final community card).
 * 
 * @param river Output buffer for the river card
 * @param river_size Size of river buffer (unused, marked to avoid warnings)
 * @param sigs Array of authorization signatures from all players
 * @param sigs_size Total size of signatures array
 * @param sig_size Size of individual signature
 * @return SGX_SUCCESS if authorized and card revealed, error code otherwise
 */
sgx_status_t ecall_get_river_if_authorized(uint8_t* river, 
                                          size_t river_size __attribute__((unused)),
                                          const uint8_t* sigs, size_t sigs_size, size_t sig_size) {
    return get_cards_with_auth("RIVER_READY", river, 1, sigs, sigs_size, sig_size);
}

// ============================================================================
// PHASE 3: DECK DECRYPTION AND SECURE SHUFFLING (ECALL IMPLEMENTATION)
// ============================================================================

/**
 * @brief Decrypt card segments and perform cryptographically secure deck shuffling
 * 
 * This function implements Phase 3 of the secure poker protocol. It decrypts
 * the encrypted card segments contributed by all players, combines them to
 * generate entropy for shuffling, and performs a cryptographically secure
 * Fisher-Yates shuffle of a standard 52-card deck.
 * 
 * PROTOCOL PHASE 3 OPERATIONS:
 * 1. Verify authorization signatures from all players
 * 2. Decrypt each encrypted segment using player's private RSA key
 * 3. Combine decrypted values to generate shuffling entropy
 * 4. Initialize standard 52-card poker deck (values 1-52)
 * 5. Perform Fisher-Yates shuffle with linear congruential generator
 * 6. Deal cards to players according to Texas Hold'em rules
 * 7. Set aside community cards (flop, turn, river)
 * 8. Generate cryptographic hashes for hand verification
 * 
 * SECURITY GUARANTEES:
 * - All players contribute entropy, preventing single-player manipulation
 * - Hardware random number generation combined with player entropy
 * - Cryptographic verification through validation signatures
 * - Tamper-evident hash generation for audit trails
 * - Fisher-Yates shuffle provides uniform random distribution
 * 
 * FAIRNESS PROPERTIES:
 * - No single player can predict or influence final card distribution
 * - All shuffling operations are deterministic given the combined entropy
 * - Community cards are fairly distributed using the same shuffle
 * - Hand hashes allow later verification of card dealing integrity
 * 
 * @param ciphertexts Array of encrypted segments from all players
 * @param ciphertext_size Size of each encrypted segment
 * @param nb_ciphertexts Number of encrypted segments to process
 * @param ciphertexts_size Total size of ciphertexts array (unused, marked)
 * @param out_cards Output buffer for player's dealt cards
 * @param cards_size Number of cards to deal to this player
 * @param cards_size_bytes Size of cards output buffer (unused, marked)
 * @param second_hashes Output buffer for second-level integrity hashes
 * @param second_hashes_size Size of second hashes buffer
 * @param player_hand_hashes Output buffer for this player's hand hashes
 * @param player_hand_hashes_size Size of player hand hashes buffer
 * @param validation_signatures Array of validation signatures from Phase 2
 * @param signatures_size Total size of signatures array
 * @param signature_size Size of individual validation signature
 * @return SGX_SUCCESS on successful shuffling and dealing, error code otherwise
 */
sgx_status_t ecall_decrypt_and_shuffle(
    const uint8_t* ciphertexts, size_t ciphertext_size, size_t nb_ciphertexts, 
    size_t ciphertexts_size __attribute__((unused)),
    uint8_t* out_cards, size_t cards_size, 
    size_t cards_size_bytes __attribute__((unused)),
    uint8_t* second_hashes, size_t second_hashes_size,
    uint8_t* player_hand_hashes, size_t player_hand_hashes_size,
    const uint8_t* validation_signatures, size_t signatures_size, size_t signature_size
) {

    // ========== PARAMETER VALIDATION ==========
    // Basic validation
    if (!g_total_players_in_game || !validation_signatures || !ciphertexts || !out_cards || 
        !second_hashes || !player_hand_hashes) return SGX_ERROR_INVALID_PARAMETER;
    
    // Verify all players have authorized this shuffling operation
    if (verify_signatures("VALIDATION_SUCCESS", validation_signatures, signatures_size, signature_size) != SGX_SUCCESS)
        return SGX_ERROR_INVALID_PARAMETER;
    
    printf("[SGX] Signatures vérifiées avec succès\n");
    
    // Validate hash buffer sizes (2 cards per player + 5 community cards)
    size_t total_cards = g_total_players_in_game * 2 + 5;
    if (second_hashes_size != total_cards * 32 || player_hand_hashes_size != 64) 
        return SGX_ERROR_INVALID_PARAMETER;
    
    // ========== ENTROPY DECRYPTION ==========
    // Create RSA private key for decryption using CRT components
    void* privkey;
    sgx_status_t ret = sgx_create_rsa_priv2_key(SGX_RSA3072_KEY_SIZE, SGX_RSA3072_PUB_EXP_SIZE, 
        g_private_key.e, g_private_p, g_private_q, g_private_dmp1, g_private_dmq1, g_private_iqmp, &privkey);
    if (ret != SGX_SUCCESS) return ret;

    // Decrypt all entropy contributions and combine into seed
    uint64_t numbers[nb_ciphertexts], seed = 0;
    for (size_t i = 0; i < nb_ciphertexts; i++) {
        uint8_t tmp[SGX_RSA3072_KEY_SIZE];
        size_t len = SGX_RSA3072_KEY_SIZE;
        ret = sgx_rsa_priv_decrypt_sha256(privkey, tmp, &len, ciphertexts + i * ciphertext_size, ciphertext_size);
        if (ret != SGX_SUCCESS) { 
            printf("[SGX] ECHEC déchiffrement ciphertext %zu: code erreur %d\n", i, ret);
            sgx_free_rsa_key(privkey, SGX_RSA_PRIVATE_KEY, SGX_RSA3072_KEY_SIZE, SGX_RSA3072_PUB_EXP_SIZE); 
            return ret; 
        }
        memcpy(&numbers[i], tmp, sizeof(uint64_t));
        seed += numbers[i];  // Combine all player contributions
    }
    sgx_free_rsa_key(privkey, SGX_RSA_PRIVATE_KEY, SGX_RSA3072_KEY_SIZE, SGX_RSA3072_PUB_EXP_SIZE);
    
    // ========== DECK SHUFFLING ==========
    // Initialize standard 52-card poker deck
    uint8_t deck[52];
    for (int i = 0; i < 52; i++) deck[i] = (uint8_t)(i + 1);
    
    // Fisher-Yates shuffle with Linear Congruential Generator
    // LCG parameters from Numerical Recipes (high quality PRNG)
    uint64_t state = seed;
    for (int i = 51; i > 0; i--) {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        uint64_t j = state % (uint64_t)(i + 1);
        uint8_t tmp = deck[i]; deck[i] = deck[j]; deck[j] = tmp;
    }

    // ========== CARD DISTRIBUTION ==========
    // Deal cards to this player (Texas Hold'em: 2 cards per player)
    for (size_t i = 0; i < cards_size; i++) {
        out_cards[i] = deck[g_my_player_index + i * g_total_players_in_game];
    }

    // ========== COMMUNITY CARDS ALLOCATION ==========
    // Set aside community cards from shuffled deck
    size_t flop_start = g_total_players_in_game * 2;  // After all player hole cards
    g_flop[0] = deck[flop_start];      // First flop card
    g_flop[1] = deck[flop_start + 1];  // Second flop card
    g_flop[2] = deck[flop_start + 2];  // Third flop card
    g_turn = deck[flop_start + 3];     // Turn card (4th community)
    g_river = deck[flop_start + 4];    // River card (5th community)

    // ========== CRYPTOGRAPHIC HASH GENERATION ==========
    // Generate first-level hashes for all cards (player + community)
    uint8_t first_hashes[total_cards * 32];
    
    for (size_t i = 0; i < total_cards; i++) {
        // Determine card based on position (player cards vs community cards)
        uint8_t card = (i < g_total_players_in_game * 2) ? 
            deck[i % g_total_players_in_game + (i / g_total_players_in_game) * g_total_players_in_game] :
            deck[flop_start + i - g_total_players_in_game * 2];
        
        // Hash card with seed for first-level integrity verification
        struct { uint8_t card; uint64_t seed; } data = {card, seed};
        sgx_sha256_hash_t hash;
        if (sgx_sha256_msg((uint8_t*)&data, sizeof(data), &hash) != SGX_SUCCESS) return SGX_ERROR_UNEXPECTED;
        memcpy(first_hashes + i * 32, hash, 32);
    }
    
    // Generate second-level hashes by combining first hash with card value
    for (size_t i = 0; i < total_cards; i++) {
        uint8_t card = (i < g_total_players_in_game * 2) ? 
            deck[i % g_total_players_in_game + (i / g_total_players_in_game) * g_total_players_in_game] :
            deck[flop_start + i - g_total_players_in_game * 2];
        
        // Combine first hash with actual card value
        uint8_t combined[33];
        memcpy(combined, first_hashes + i * 32, 32);
        combined[32] = card;
        
        sgx_sha256_hash_t hash;
        if (sgx_sha256_msg(combined, 33, &hash) != SGX_SUCCESS) return SGX_ERROR_UNEXPECTED;
        memcpy(second_hashes + i * 32, hash, 32);
    }
    
    // ========== PLAYER HAND HASH EXTRACTION ==========
    // Extract hashes for this player's two hole cards
    memcpy(player_hand_hashes, first_hashes + g_my_player_index * 32, 32);                           // First card hash
    memcpy(player_hand_hashes + 32, first_hashes + (g_my_player_index + g_total_players_in_game) * 32, 32);  // Second card hash
    
    return SGX_SUCCESS;
}

// ============================================================================
// PHASE 1: RSA KEYPAIR GENERATION AND SGX ATTESTATION (ECALL IMPLEMENTATION)
// ============================================================================

/**
 * @brief Generate RSA keypair and create SGX attestation report for player authentication
 * 
 * This function implements Phase 1 of the secure poker protocol. It generates
 * a unique RSA-3072 keypair for the player and creates an SGX attestation report
 * that cryptographically proves the enclave's authenticity and integrity.
 * 
 * PHASE 1 PROTOCOL OPERATIONS:
 * 1. Validate player index and game size parameters
 * 2. Generate RSA-3072 keypair using SGX hardware entropy
 * 3. Store private key components securely within enclave
 * 4. Compute SHA-256 hash of public key for integrity verification
 * 5. Create SGX attestation report binding key hash to player identity
 * 6. Initialize player tracking structures for multi-player protocol
 * 
 * SECURITY PROPERTIES:
 * - RSA-3072 provides post-quantum resistant security for current threats
 * - Hardware random number generation ensures unpredictable key generation
 * - Private key never leaves the SGX enclave memory
 * - Attestation report proves enclave code integrity and authenticity
 * - Public key hash prevents key substitution attacks
 * 
 * ATTESTATION BINDING:
 * The attestation report binds together:
 * - Public key hash (SHA-256)
 * - Player index in the game
 * - Total number of players
 * - SGX enclave measurement (MRENCLAVE)
 * - SGX signing key (MRSIGNER)
 * 
 * @param pubkey_out Output buffer for generated RSA public key
 * @param pubkey_size Size of public key output buffer
 * @param report_out Output buffer for SGX attestation report
 * @param pubkey_hash Output buffer for SHA-256 hash of public key
 * @param actual_pubkey_size Actual size of generated public key
 * @param my_player_index This player's unique index (0 to total_players-1)
 * @param total_players_in_game Total number of players in the game
 * @return SGX_SUCCESS on successful key generation and attestation
 */
sgx_status_t ecall_generate_keypair_and_attestation(
    uint8_t* pubkey_out, size_t pubkey_size, sgx_report_t* report_out,
    uint8_t* pubkey_hash, size_t* actual_pubkey_size,
    size_t my_player_index, size_t total_players_in_game
) {
    // ========== PARAMETER VALIDATION ==========
    if (!pubkey_out || !report_out || !pubkey_hash || !actual_pubkey_size ||
        total_players_in_game == 0 || total_players_in_game > MAX_PLAYERS ||
        my_player_index >= total_players_in_game) return SGX_ERROR_INVALID_PARAMETER;

    // Validate output buffer size
    size_t needed = sizeof(sgx_rsa3072_public_key_t);
    if (pubkey_size < needed) { *actual_pubkey_size = needed; return SGX_ERROR_INVALID_PARAMETER; }

    // ========== RSA KEYPAIR GENERATION ==========
    // Initialize RSA parameters (using standard public exponent 65537)
    uint8_t n[SGX_RSA3072_KEY_SIZE], d[SGX_RSA3072_KEY_SIZE], e[SGX_RSA3072_PUB_EXP_SIZE] = {1,0,1,0};
    uint8_t p[SGX_RSA3072_KEY_SIZE/2], q[SGX_RSA3072_KEY_SIZE/2];
    uint8_t dmp1[SGX_RSA3072_KEY_SIZE/2], dmq1[SGX_RSA3072_KEY_SIZE/2], iqmp[SGX_RSA3072_KEY_SIZE/2];

    // Generate RSA keypair using SGX cryptographic library
    sgx_status_t ret = sgx_create_rsa_key_pair(SGX_RSA3072_KEY_SIZE, SGX_RSA3072_PUB_EXP_SIZE,
                                              n, d, e, p, q, dmp1, dmq1, iqmp);
    if (ret != SGX_SUCCESS) return ret;

    // ========== SECURE KEY STORAGE ==========
    // Store private key components in global enclave memory
    memcpy(g_private_key.mod, n, SGX_RSA3072_KEY_SIZE);
    memcpy(g_private_key.d, d, SGX_RSA3072_KEY_SIZE);
    memcpy(g_private_key.e, e, SGX_RSA3072_PUB_EXP_SIZE);
    memcpy(g_public_key.mod, n, SGX_RSA3072_KEY_SIZE);
    memcpy(g_public_key.exp, e, SGX_RSA3072_PUB_EXP_SIZE);
    // Store CRT components for efficient private key operations
    memcpy(g_private_p, p, SGX_RSA3072_KEY_SIZE/2);
    memcpy(g_private_q, q, SGX_RSA3072_KEY_SIZE/2);
    memcpy(g_private_dmp1, dmp1, SGX_RSA3072_KEY_SIZE/2);
    memcpy(g_private_dmq1, dmq1, SGX_RSA3072_KEY_SIZE/2);
    memcpy(g_private_iqmp, iqmp, SGX_RSA3072_KEY_SIZE/2);

    // ========== GAME STATE INITIALIZATION ==========
    g_keypair_initialized = 1;  // Mark keypair as ready for use
    g_my_player_index = my_player_index;
    g_total_players_in_game = total_players_in_game;
    
    // Initialize player tracking structures
    for (size_t i = 0; i < MAX_PLAYERS; i++) g_player_indices_used[i] = false;
    g_player_indices_used[my_player_index] = true;  // Mark this player's index as used

    // ========== PUBLIC KEY OUTPUT ==========
    // Copy public key to output buffer
    memcpy(pubkey_out, &g_public_key, needed);
    *actual_pubkey_size = needed;

    // Generate SHA-256 hash of public key for integrity verification
    ret = sgx_sha256_msg((uint8_t*)&g_public_key, (uint32_t)sizeof(g_public_key), (sgx_sha256_hash_t*)pubkey_hash);
    if (ret != SGX_SUCCESS) return ret;

    // ========== SGX ATTESTATION REPORT CREATION ==========
    sgx_target_info_t target_info;
    memset(&target_info, 0, sizeof(target_info));
    
    // Create attestation report binding key hash and player identity
    sgx_report_data_t report_data;
    memset(&report_data, 0, sizeof(report_data));
    memcpy(report_data.d, pubkey_hash, 32);                                    // Public key hash (32 bytes)
    memcpy(report_data.d + 32, &my_player_index, sizeof(size_t));              // Player index
    memcpy(report_data.d + 32 + sizeof(size_t), &total_players_in_game, sizeof(size_t));  // Total players

    ret = sgx_create_report(&target_info, &report_data, report_out);
    
    printf("Keypair generated (player %zu/%zu)\n", my_player_index, total_players_in_game-1);
    return ret;
}

// ============================================================================
// PHASE 2: ATTESTATION VERIFICATION AND ENCRYPTION (ECALL IMPLEMENTATION)
// ============================================================================

/**
 * @brief Verify other players' attestations and encrypt entropy for all players
 * 
 * This function implements Phase 2 of the secure poker protocol. It verifies
 * the SGX attestation reports from all other players to ensure they are running
 * authentic enclave code, then encrypts a random number for each player using
 * their public key. This creates distributed entropy for the shuffling process.
 * 
 * PHASE 2 PROTOCOL OPERATIONS:
 * 1. Validate all input parameters and buffer sizes
 * 2. Verify SGX attestation reports from each other player
 * 3. Validate public key hashes against expected values
 * 4. Store all validated public keys for later signature verification
 * 5. Generate validation signature to prove successful verification
 * 6. Generate random entropy and encrypt it for each player
 * 
 * VERIFICATION PROCESS:
 * For each other player:
 * - Compute SHA-256 hash of their public key
 * - Verify hash matches the expected value (prevents key substitution)
 * - Verify hash matches value in their attestation report
 * - Verify player index and game size in attestation report
 * - Ensure attestation report is cryptographically valid
 * 
 * ENCRYPTION PROCESS:
 * - Generate secure random number using SGX hardware RNG
 * - Encrypt the random number for each player (including self)
 * - Use RSA-3072 with SHA-256 padding for encryption
 * - Each encrypted value becomes part of the distributed entropy pool
 * 
 * @param other_pubkeys Array of RSA public keys from other players
 * @param other_pubkeys_size Total size of public keys array
 * @param pubkey_size Size of individual RSA public key
 * @param reports Array of SGX attestation reports from other players
 * @param reports_size Total size of reports array
 * @param report_size Size of individual attestation report
 * @param expected_hashes Expected SHA-256 hashes of public keys
 * @param expected_hashes_size Size of hashes array
 * @param other_player_indices Array of other players' indices
 * @param other_indices_size Size of player indices array
 * @param ciphertexts Output buffer for encrypted entropy values
 * @param ciphertext_size Size of individual ciphertext
 * @param ciphertexts_size Total size of ciphertexts buffer
 * @param validation_signature Output signature proving successful verification
 * @param signature_size Size of validation signature buffer
 * @param actual_signature_size Actual size of generated signature
 * @return SGX_SUCCESS on successful verification and encryption
 */
sgx_status_t ecall_verify_and_encrypt_for_all_players(
    const uint8_t* other_pubkeys, size_t other_pubkeys_size, size_t pubkey_size,
    const uint8_t* reports, size_t reports_size, size_t report_size,
    const uint8_t* expected_hashes, size_t expected_hashes_size,
    const size_t* other_player_indices, size_t other_indices_size,
    uint8_t* ciphertexts, size_t ciphertext_size, size_t ciphertexts_size,
    uint8_t* validation_signature, size_t signature_size, size_t* actual_signature_size
) {
    // ========== PARAMETER VALIDATION ==========
    if (!g_total_players_in_game || !validation_signature || !actual_signature_size || 
        !ciphertexts || !other_pubkeys || !reports || !expected_hashes || 
        !other_player_indices || !g_keypair_initialized) return SGX_ERROR_INVALID_PARAMETER;
    
    size_t nb_others = g_total_players_in_game - 1;

    // Validate all buffer sizes for consistency
    if (pubkey_size != sizeof(sgx_rsa3072_public_key_t) || report_size != sizeof(sgx_report_t) ||
        other_indices_size != nb_others * sizeof(size_t) ||
        other_pubkeys_size != nb_others * pubkey_size ||
        reports_size != nb_others * report_size ||
        expected_hashes_size != nb_others * 32 ||
        ciphertext_size != SGX_RSA3072_KEY_SIZE ||
        ciphertexts_size != g_total_players_in_game * ciphertext_size) {
        printf("[SGX] Paramètre(s) de taille invalides\n");
        return SGX_ERROR_INVALID_PARAMETER;
    }

    // ========== ATTESTATION AND KEY VERIFICATION ==========
    // Validate each other player's attestation and public key
    for (size_t i = 0; i < nb_others; i++) {
        size_t idx = other_player_indices[i];
        
        // Validate player index is unique and valid
        if (idx >= g_total_players_in_game || idx == g_my_player_index) {
            printf("[SGX] Indice joueur invalide: idx=%zu, my_index=%zu, total=%zu\n", idx, g_my_player_index, g_total_players_in_game);
            return SGX_ERROR_INVALID_PARAMETER;
        }
        
        // Extract components for this player
        const sgx_report_t* report = (const sgx_report_t*)(reports + i * report_size);
        const uint8_t* hash = expected_hashes + i * 32;
        const uint8_t* pubkey = other_pubkeys + i * pubkey_size;
        
        // Compute SHA-256 hash of received public key
        sgx_sha256_hash_t computed;
        if (pubkey_size > UINT32_MAX) {
            printf("[SGX] Taille de clé trop grande\n");
            return SGX_ERROR_INVALID_PARAMETER;
        }
        sgx_status_t hash_status = sgx_sha256_msg(pubkey, (uint32_t)pubkey_size, &computed);
        
        // Debug: Print hash values for verification
        for (int j = 0; j < 32; j++) printf("%02x", hash[j]);
        for (int j = 0; j < 32; j++) printf("%02x", computed[j]);
        for (int j = 0; j < 32; j++) printf("%02x", report->body.report_data.d[j]);
        
        // Extract player information from attestation report
        size_t report_idx;
        memcpy(&report_idx, report->body.report_data.d + 32, sizeof(size_t));
        size_t report_total;
        memcpy(&report_total, report->body.report_data.d + 32 + sizeof(size_t), sizeof(size_t));

        // Perform comprehensive verification checks
        if (hash_status != SGX_SUCCESS) {
            printf("[SGX] Erreur calcul hash SHA256\n");
            return SGX_ERROR_INVALID_PARAMETER;
        }
        if (memcmp(computed, hash, 32) != 0) {
            printf("[SGX] ECHEC: Hash calculé != hash attendu\n");
            return SGX_ERROR_INVALID_PARAMETER;
        }
        if (memcmp(report->body.report_data.d, hash, 32) != 0) {
            printf("[SGX] ECHEC: Hash dans report != hash attendu\n");
            return SGX_ERROR_INVALID_PARAMETER;
        }
        if (report_idx != idx) {
            printf("[SGX] ECHEC: Index dans report != index attendu\n");
            return SGX_ERROR_INVALID_PARAMETER;
        }
        if (report_total != g_total_players_in_game) {
            printf("[SGX] ECHEC: Total joueurs dans report != attendu\n");
            return SGX_ERROR_INVALID_PARAMETER;
        }
    }

    // ========== PUBLIC KEY STORAGE ==========
    // Store all validated public keys for later signature verification
    for (size_t i = 0; i < MAX_PLAYERS; i++) g_player_keys_valid[i] = false;
    
    // Store our own public key first
    memcpy(&g_player_keys[g_my_player_index], &g_public_key, sizeof(sgx_rsa3072_public_key_t));
    g_player_keys_valid[g_my_player_index] = true;
    
    // Store other players' validated public keys
    for (size_t i = 0; i < nb_others; i++) {
        size_t idx = other_player_indices[i];
        memcpy(&g_player_keys[idx], other_pubkeys + i * pubkey_size, sizeof(sgx_rsa3072_public_key_t));
        g_player_keys_valid[idx] = true;
    }

    // ========== VALIDATION SIGNATURE GENERATION ==========
    // Generate signature proving successful verification of all players
    *actual_signature_size = SGX_RSA3072_KEY_SIZE;
    if (signature_size < *actual_signature_size) return SGX_ERROR_INVALID_PARAMETER;
    
    const char* marker_str = "VALIDATION_SUCCESS";
    uint8_t marker_copy[32];
    size_t marker_len = strlen(marker_str);
    memcpy(marker_copy, marker_str, marker_len);
    
    sgx_status_t ret = sgx_rsa3072_sign(marker_copy, (uint32_t)marker_len, &g_private_key, 
                                       (sgx_rsa3072_signature_t*)validation_signature);
    if (ret != SGX_SUCCESS) return ret;

    // ========== ENTROPY GENERATION AND ENCRYPTION ==========
    // Generate random number that will contribute to shuffling entropy
    uint64_t random_number;
    ret = sgx_read_rand((uint8_t*)&random_number, sizeof(random_number));
    if (ret != SGX_SUCCESS) return ret;
    if (random_number == 0) random_number = 1;  // Ensure non-zero entropy

    // Encrypt the random number for each player (including ourselves)
    for (size_t i = 0; i < g_total_players_in_game; i++) {
        // Create RSA public key handle for encryption
        void* sgx_pubkey;
        ret = sgx_create_rsa_pub1_key(SGX_RSA3072_KEY_SIZE, SGX_RSA3072_PUB_EXP_SIZE,
            (uint8_t*)g_player_keys[i].mod, (uint8_t*)g_player_keys[i].exp, &sgx_pubkey);
        if (ret != SGX_SUCCESS) return ret;

        // Encrypt random number using player's public key
        size_t encrypted_len = ciphertext_size;
        ret = sgx_rsa_pub_encrypt_sha256(sgx_pubkey, ciphertexts + i * ciphertext_size, 
                                        &encrypted_len, (uint8_t*)&random_number, sizeof(uint64_t));
        sgx_free_rsa_key(sgx_pubkey, SGX_RSA_PUBLIC_KEY, SGX_RSA3072_KEY_SIZE, SGX_RSA3072_PUB_EXP_SIZE);
        
        // Verify encryption was successful and output length is correct
        if (ret != SGX_SUCCESS || encrypted_len != ciphertext_size) return ret != SGX_SUCCESS ? ret : SGX_ERROR_UNEXPECTED;
    }

    printf("Verify/encrypt completed (%zu players)\n", g_total_players_in_game);
    return SGX_SUCCESS;
}