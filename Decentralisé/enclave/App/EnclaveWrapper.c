/**
 * @file EnclaveWrapper.c
 * @brief SGX Enclave Wrapper for Secure Poker Game Operations
 * 
 * This module provides a C wrapper interface for Intel SGX enclave operations
 * in the secure poker game system. It handles all trusted execution environment
 * interactions including key generation, cryptographic operations, card shuffling,
 * and secure random number generation.
 * 
 * SECURITY ARCHITECTURE:
 * - Intel SGX provides hardware-based trusted execution environment
 * - All sensitive poker operations (card dealing, shuffling) execute within enclave
 * - Cryptographic attestation ensures enclave integrity and authenticity
 * - Multi-phase protocol prevents cheating and ensures fair gameplay
 * 
 * POKER GAME PHASES:
 * Phase 1: Key generation and attestation for all players
 * Phase 2: Cross-player encryption and validation
 * Phase 3: Deck shuffling and card distribution
 * Phase 4: Community card revelation with multi-signature authorization
 * 
 * @author Loïc Barbier
 */

#include "Enclave_u.h"    // SGX untrusted proxy functions generated from EDL
#include <sgx_urts.h>     // SGX untrusted runtime system
#include <stdint.h>       // Standard integer types
#include <stdio.h>        // Standard I/O functions
#include <string.h>       // String manipulation functions

/**
 * @brief Global enclave identifier for SGX operations
 * 
 * This global variable stores the enclave ID returned by sgx_create_enclave().
 * It uniquely identifies the loaded enclave instance and is used for all
 * subsequent ECALL operations. A value of 0 indicates no enclave is loaded.
 */
sgx_enclave_id_t global_eid = 0;

// ============================================================================
// BASIC ENCLAVE MANAGEMENT FUNCTIONS
// ============================================================================

/**
 * @brief Initialize and load the SGX enclave from file
 * 
 * Creates and initializes an Intel SGX enclave from the specified signed
 * enclave file. This function must be called before any other enclave
 * operations can be performed.
 * 
 * INITIALIZATION PROCESS:
 * 1. Load the signed enclave binary (.so file)
 * 2. Verify enclave signature and integrity
 * 3. Initialize enclave memory and execution environment
 * 4. Store global enclave ID for subsequent operations
 * 
 * SECURITY CONSIDERATIONS:
 * - Only signed enclaves can be loaded in production mode
 * - Debug mode allows unsigned enclaves for development
 * - Enclave measurement ensures code integrity
 * 
 * @param enclave_path Path to the signed enclave binary file
 * @return 0 on success, -1 on failure
 */
int ew_init_enclave(const char* enclave_path) {
    sgx_status_t ret = sgx_create_enclave(enclave_path, SGX_DEBUG_FLAG, NULL, NULL, &global_eid, NULL);
    return (ret == SGX_SUCCESS) ? 0 : -1;
}

/**
 * @brief Safely destroy and cleanup the SGX enclave
 * 
 * Properly destroys the loaded enclave, releasing all associated resources
 * and clearing sensitive data from memory. This function should be called
 * when the poker game ends or the application shuts down.
 * 
 * CLEANUP OPERATIONS:
 * - Securely destroy enclave memory pages
 * - Clear cryptographic keys and sensitive data
 * - Release SGX resources and handles
 * - Reset global enclave ID to indicate no active enclave
 * 
 * SECURITY NOTE:
 * Intel SGX automatically clears enclave memory upon destruction,
 * preventing sensitive data leakage.
 */
void ew_destroy_enclave(void) {
    if (global_eid != 0) {
        sgx_destroy_enclave(global_eid);
        global_eid = 0;
    }
}

/**
 * @brief Check if enclave is properly initialized and ready for operations
 * 
 * @return 1 if enclave is loaded and ready, 0 if not initialized
 */
int ew_is_enclave_ready(void) {
    return (global_eid != 0) ? 1 : 0;
}

/**
 * @brief Print current enclave status for debugging and monitoring
 * 
 * Outputs the current enclave state including the enclave ID if loaded.
 * Useful for debugging initialization issues and monitoring enclave lifecycle.
 */
void ew_print_status(void) {
    if (global_eid != 0) {
        printf("EnclaveWrapper: Enclave loaded (EID: %lu)\n", (unsigned long)global_eid);
    } else {
        printf("EnclaveWrapper: No enclave loaded\n");
    }
}

// ============================================================================
// SGX PHASE 1: CRYPTOGRAPHIC KEY GENERATION AND ATTESTATION
// ============================================================================

/**
 * @brief Generate player keypair and create SGX attestation report
 * 
 * This function initiates Phase 1 of the secure poker protocol by generating
 * a unique cryptographic keypair for the player and creating an SGX attestation
 * report that proves the enclave's integrity and authenticity.
 * 
 * PHASE 1 PROTOCOL:
 * 1. Generate ECDSA keypair using hardware random number generator
 * 2. Create SGX attestation report containing enclave measurement
 * 3. Compute hash of public key for integrity verification
 * 4. Bind player index to prevent identity substitution attacks
 * 
 * SECURITY GUARANTEES:
 * - Keys generated within SGX with hardware entropy
 * - Attestation report proves enclave authenticity
 * - Public key hash prevents tampering
 * - Player indexing prevents Sybil attacks
 * 
 * @param pubkey_out Buffer to store generated public key
 * @param pubkey_size Size of public key buffer
 * @param report_out SGX attestation report structure
 * @param pubkey_hash Hash of the generated public key
 * @param actual_pubkey_size Actual size of generated public key
 * @param my_player_index This player's unique index in the game
 * @param total_players_in_game Total number of players in current game
 * @return 0 on success, -1 on failure
 */
int ew_generate_keypair_and_attestation(
    uint8_t* pubkey_out, size_t pubkey_size, 
    sgx_report_t* report_out,
    uint8_t* pubkey_hash,
    size_t* actual_pubkey_size,
    size_t my_player_index,
    size_t total_players_in_game
) {
    if (!pubkey_out || !report_out || !pubkey_hash || !actual_pubkey_size || global_eid == 0) {
        return -1;
    }
    
    sgx_status_t retval;
    sgx_status_t ret = ecall_generate_keypair_and_attestation(
        global_eid,
        &retval, 
        pubkey_out, pubkey_size,
        report_out,
        pubkey_hash,
        actual_pubkey_size,
        my_player_index,
        total_players_in_game
    );
    
    return (ret == SGX_SUCCESS && retval == SGX_SUCCESS) ? 0 : -1;
}

// ============================================================================
// SGX PHASE 2: CROSS-PLAYER ENCRYPTION AND VALIDATION
// ============================================================================

/**
 * @brief Verify other players' attestations and encrypt cards for distribution
 * 
 * This function implements Phase 2 of the secure poker protocol by verifying
 * the authenticity of all other players' enclaves and encrypting a portion
 * of the card deck using each player's public key.
 * 
 * PHASE 2 PROTOCOL:
 * 1. Verify SGX attestation reports from all other players
 * 2. Validate public key hashes for integrity checking
 * 3. Encrypt card segments using each player's public key
 * 4. Generate validation signature for protocol compliance
 * 
 * SECURITY MECHANISMS:
 * - Attestation verification prevents malicious enclave participation
 * - Public key validation ensures cryptographic integrity
 * - Segmented encryption distributes trust across all players
 * - Validation signatures prevent protocol deviation
 * 
 * CRYPTOGRAPHIC DESIGN:
 * Each player encrypts a unique segment of the deck using other players'
 * public keys. This creates a distributed encryption scheme where no single
 * player can unilaterally decrypt the entire deck.
 * 
 * @param other_pubkeys Array of other players' public keys
 * @param other_pubkeys_size Total size of public keys array
 * @param pubkey_size Size of individual public key
 * @param reports Array of SGX attestation reports
 * @param reports_size Total size of reports array
 * @param report_size Size of individual attestation report
 * @param expected_hashes Expected hashes of public keys for validation
 * @param expected_hashes_size Size of expected hashes array
 * @param other_player_indices Array of other players' indices
 * @param other_indices_size Size of player indices array
 * @param ciphertexts Output buffer for encrypted card segments
 * @param ciphertext_size Size of individual ciphertext
 * @param ciphertexts_size Total size of ciphertexts buffer
 * @param validation_signature Output buffer for validation signature
 * @param signature_size Size of signature buffer
 * @param actual_signature_size Actual size of generated signature
 * @return 0 on success, -1 on failure
 */
int ew_verify_and_encrypt_for_all_players(
    const uint8_t* other_pubkeys, size_t other_pubkeys_size, size_t pubkey_size,
    const uint8_t* reports, size_t reports_size, size_t report_size,
    const uint8_t* expected_hashes, size_t expected_hashes_size,
    const size_t* other_player_indices, size_t other_indices_size,
    uint8_t* ciphertexts, size_t ciphertext_size, size_t ciphertexts_size,
    uint8_t* validation_signature, size_t signature_size, size_t* actual_signature_size
) {
    if (!other_pubkeys || !reports || !expected_hashes || !other_player_indices ||
        !ciphertexts || !validation_signature || !actual_signature_size || global_eid == 0) {
        return -1;
    }
    
    sgx_status_t retval;
    sgx_status_t ret = ecall_verify_and_encrypt_for_all_players(
        global_eid,
        &retval,
        other_pubkeys, other_pubkeys_size, pubkey_size,
        reports, reports_size, report_size,
        expected_hashes, expected_hashes_size,
        other_player_indices, other_indices_size,
        ciphertexts, ciphertext_size, ciphertexts_size,
        validation_signature, signature_size, actual_signature_size
    );
    
    return (ret == SGX_SUCCESS && retval == SGX_SUCCESS) ? 0 : -1;
}

// ============================================================================
// SGX PHASE 3: DECK DECRYPTION AND SECURE SHUFFLING
// ============================================================================

/**
 * @brief Decrypt card segments and perform secure deck shuffling
 * 
 * This function implements Phase 3 of the secure poker protocol by decrypting
 * the encrypted card segments from all players and performing a cryptographically
 * secure shuffle of the complete deck.
 * 
 * PHASE 3 PROTOCOL:
 * 1. Decrypt card segments using player's private key
 * 2. Combine all decrypted segments into complete deck
 * 3. Perform Fisher-Yates shuffle using hardware random numbers
 * 4. Distribute cards to players according to poker rules
 * 5. Generate integrity hashes for hand verification
 * 
 * SECURITY FEATURES:
 * - Hardware random number generation for unpredictable shuffling
 * - Cryptographic validation of all encrypted segments
 * - Individual player hand hashes for later verification
 * - Second-level hashes for additional integrity checking
 * 
 * FAIRNESS GUARANTEES:
 * - No player can predict or influence the final card order
 * - All players contribute entropy to the shuffling process
 * - Verifiable randomness through SGX attestation
 * - Tamper-evident hash generation for audit trails
 * 
 * @param ciphertexts Array of encrypted card segments from all players
 * @param ciphertext_size Size of individual encrypted segment
 * @param nb_ciphertexts Number of encrypted segments
 * @param ciphertexts_size Total size of ciphertexts array
 * @param out_cards Output buffer for shuffled and dealt cards
 * @param cards_size Number of cards to output
 * @param cards_size_bytes Size of cards output buffer in bytes
 * @param second_hashes Output buffer for second-level integrity hashes
 * @param second_hashes_size Size of second hashes buffer
 * @param player_hand_hashes Output buffer for individual player hand hashes
 * @param player_hand_hashes_size Size of player hand hashes buffer
 * @param validation_signatures Array of validation signatures from Phase 2
 * @param signatures_size Total size of signatures array
 * @param signature_size Size of individual signature
 * @return 0 on success, -1 on failure
 */
int ew_decrypt_and_shuffle(
    const uint8_t* ciphertexts, size_t ciphertext_size, size_t nb_ciphertexts, size_t ciphertexts_size,
    uint8_t* out_cards, size_t cards_size, size_t cards_size_bytes,
    uint8_t* second_hashes, size_t second_hashes_size,
    uint8_t* player_hand_hashes, size_t player_hand_hashes_size,
    const uint8_t* validation_signatures, size_t signatures_size, size_t signature_size
) {
    if (!ciphertexts || !out_cards || !second_hashes || !player_hand_hashes || 
        !validation_signatures || global_eid == 0) {
        return -1;
    }
    
    sgx_status_t retval;
    sgx_status_t ret = ecall_decrypt_and_shuffle(
        global_eid,
        &retval,
        ciphertexts, ciphertext_size, nb_ciphertexts, ciphertexts_size,
        out_cards, cards_size, cards_size_bytes,
        second_hashes, second_hashes_size,
        player_hand_hashes, player_hand_hashes_size,
        validation_signatures, signatures_size, signature_size
    );
    
    return (ret == SGX_SUCCESS && retval == SGX_SUCCESS) ? 0 : -1;
}

// ============================================================================
// COMMUNITY CARDS AUTHORIZATION SIGNATURE FUNCTIONS
// ============================================================================

/**
 * @brief Generate cryptographic signature authorizing flop revelation
 * 
 * Creates a cryptographic signature that authorizes the revelation of the
 * flop (first three community cards) in Texas Hold'em poker. This signature
 * is part of a multi-signature scheme where all players must sign before
 * community cards can be revealed.
 * 
 * AUTHORIZATION PROTOCOL:
 * - Each player generates a signature when ready for flop revelation
 * - All signatures are collected and verified before card revelation
 * - Prevents premature or unauthorized community card disclosure
 * - Ensures all players consent to the next phase of the game
 * 
 * @param signature Output buffer for the generated signature
 * @param signature_size Size of signature buffer
 * @param actual_signature_size Actual size of generated signature
 * @return 0 on success, -1 on failure
 */
int ew_sign_flop_ready(uint8_t* signature, size_t signature_size, size_t* actual_signature_size) {
    if (!signature || !actual_signature_size || global_eid == 0) {
        return -1;
    }
    
    sgx_status_t retval;
    sgx_status_t ret = ecall_sign_flop_ready(
        global_eid,
        &retval,
        signature, signature_size, actual_signature_size
    );
    
    return (ret == SGX_SUCCESS && retval == SGX_SUCCESS) ? 0 : -1;
}

/**
 * @brief Generate cryptographic signature authorizing turn card revelation
 * 
 * Creates a cryptographic signature that authorizes the revelation of the
 * turn card (fourth community card) in Texas Hold'em poker.
 * 
 * @param signature Output buffer for the generated signature
 * @param signature_size Size of signature buffer
 * @param actual_signature_size Actual size of generated signature
 * @return 0 on success, -1 on failure
 */
int ew_sign_turn_ready(uint8_t* signature, size_t signature_size, size_t* actual_signature_size) {
    if (!signature || !actual_signature_size || global_eid == 0) {
        return -1;
    }
    
    sgx_status_t retval;
    sgx_status_t ret = ecall_sign_turn_ready(
        global_eid,
        &retval,
        signature, signature_size, actual_signature_size
    );
    
    return (ret == SGX_SUCCESS && retval == SGX_SUCCESS) ? 0 : -1;
}

/**
 * @brief Generate cryptographic signature authorizing river card revelation
 * 
 * Creates a cryptographic signature that authorizes the revelation of the
 * river card (fifth and final community card) in Texas Hold'em poker.
 * 
 * @param signature Output buffer for the generated signature
 * @param signature_size Size of signature buffer
 * @param actual_signature_size Actual size of generated signature
 * @return 0 on success, -1 on failure
 */
int ew_sign_river_ready(uint8_t* signature, size_t signature_size, size_t* actual_signature_size) {
    if (!signature || !actual_signature_size || global_eid == 0) {
        return -1;
    }
    
    sgx_status_t retval;
    sgx_status_t ret = ecall_sign_river_ready(
        global_eid,
        &retval,
        signature, signature_size, actual_signature_size
    );
    
    return (ret == SGX_SUCCESS && retval == SGX_SUCCESS) ? 0 : -1;
}

// ============================================================================
// COMMUNITY CARDS REVELATION FUNCTIONS
// ============================================================================

/**
 * @brief Reveal flop cards if all players have provided authorization signatures
 * 
 * Verifies that all players have provided valid authorization signatures and,
 * if authorized, reveals the flop (first three community cards) from the
 * previously shuffled deck.
 * 
 * MULTI-SIGNATURE VERIFICATION:
 * 1. Verify each player's signature using their public key
 * 2. Ensure all players have signed for flop revelation
 * 3. Check signature authenticity and integrity
 * 4. Only reveal cards if all signatures are valid
 * 
 * SECURITY PROPERTIES:
 * - Prevents unilateral card revelation by any single player
 * - Ensures all players consent to the next game phase
 * - Maintains cryptographic audit trail of all revelations
 * - Preserves game state integrity through SGX protection
 * 
 * @param flop Output buffer for the three flop cards
 * @param flop_size_bytes Size of flop buffer in bytes (should be 3 bytes)
 * @param all_player_signatures Array of signatures from all players
 * @param signatures_size Total size of signatures array
 * @param signature_size Size of individual signature
 * @return 0 on success, -1 on failure or unauthorized access
 */
int ew_get_flop_if_authorized(
    uint8_t* flop, size_t flop_size_bytes,
    const uint8_t* all_player_signatures, size_t signatures_size, size_t signature_size
) {
    if (!flop || !all_player_signatures || global_eid == 0) {
        return -1;
    }
    
    sgx_status_t retval;
    sgx_status_t ret = ecall_get_flop_if_authorized(
        global_eid,
        &retval,
        flop, flop_size_bytes,
        all_player_signatures, signatures_size, signature_size
    );
    
    return (ret == SGX_SUCCESS && retval == SGX_SUCCESS) ? 0 : -1;
}

/**
 * @brief Reveal turn card if all players have provided authorization signatures
 * 
 * Verifies all player authorization signatures and reveals the turn card
 * (fourth community card) if properly authorized.
 * 
 * @param turn Output buffer for the turn card
 * @param turn_size_bytes Size of turn buffer in bytes (should be 1 byte)
 * @param all_player_signatures Array of signatures from all players
 * @param signatures_size Total size of signatures array
 * @param signature_size Size of individual signature
 * @return 0 on success, -1 on failure or unauthorized access
 */
int ew_get_turn_if_authorized(
    uint8_t* turn, size_t turn_size_bytes,
    const uint8_t* all_player_signatures, size_t signatures_size, size_t signature_size
) {
    if (!turn || !all_player_signatures || global_eid == 0) {
        return -1;
    }
    
    sgx_status_t retval;
    sgx_status_t ret = ecall_get_turn_if_authorized(
        global_eid,
        &retval,
        turn, turn_size_bytes,
        all_player_signatures, signatures_size, signature_size
    );
    
    return (ret == SGX_SUCCESS && retval == SGX_SUCCESS) ? 0 : -1;
}

/**
 * @brief Reveal river card if all players have provided authorization signatures
 * 
 * Verifies all player authorization signatures and reveals the river card
 * (fifth and final community card) if properly authorized.
 * 
 * @param river Output buffer for the river card
 * @param river_size_bytes Size of river buffer in bytes (should be 1 byte)
 * @param all_player_signatures Array of signatures from all players
 * @param signatures_size Total size of signatures array
 * @param signature_size Size of individual signature
 * @return 0 on success, -1 on failure or unauthorized access
 */
int ew_get_river_if_authorized(
    uint8_t* river, size_t river_size_bytes,
    const uint8_t* all_player_signatures, size_t signatures_size, size_t signature_size
) {
    if (!river || !all_player_signatures || global_eid == 0) {
        return -1;
    }
    
    sgx_status_t retval;
    sgx_status_t ret = ecall_get_river_if_authorized(
        global_eid,
        &retval,
        river, river_size_bytes,
        all_player_signatures, signatures_size, signature_size
    );
    
    return (ret == SGX_SUCCESS && retval == SGX_SUCCESS) ? 0 : -1;
}

// ============================================================================
// SGX OCALL IMPLEMENTATION
// ============================================================================

/**
 * @brief OCALL implementation for secure string printing from within enclave
 * 
 * This function implements the OCALL (Outside Call) mechanism that allows
 * the SGX enclave to print strings to the untrusted application's console.
 * OCALLs are the only way for code running inside the enclave to interact
 * with the outside world.
 * 
 * SECURITY CONSIDERATIONS:
 * - Only strings are printed, no sensitive data should be passed
 * - Output is immediately flushed to ensure visibility
 * - Used primarily for debugging and status messages
 * - Does not compromise enclave security as only non-sensitive data is output
 * 
 * USAGE IN ENCLAVE:
 * - Enclave code calls this function to display messages
 * - Useful for debugging enclave operations
 * - Provides visibility into enclave execution flow
 * 
 * @param str Null-terminated string to print to stdout
 */
// ========== STUB OCALL ==========
void ocall_print_string(const char* str) {
    if (str) {
        fputs(str, stdout);
        fflush(stdout);
    }
}