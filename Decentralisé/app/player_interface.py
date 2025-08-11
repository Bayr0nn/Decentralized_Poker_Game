"""
Secure Poker Game Player Interface
==================================
Author: Loïc Barbier
Description: Interactive player interface for secure poker game using blockchain,
             smart contracts, and SGX enclaves for cryptographic security.
"""

import sys
import time
import os
import ctypes
import json
from web3 import Web3
from web3.middleware import ExtraDataToPOAMiddleware
from Crypto.Hash import keccak

# =============================================================================
# COMMAND LINE ARGUMENT VALIDATION
# =============================================================================

if len(sys.argv) != 2 or sys.argv[1] not in ["1", "2", "3"]:
    print("Usage: python3 player_interface.py [1|2|3]")
    sys.exit(1)

# =============================================================================
# BLOCKCHAIN CONNECTION SETUP
# =============================================================================

player_id = sys.argv[1]
rpc_ports = {"1": 8545, "2": 8546, "3": 8547}

# Initialize Web3 connection to the appropriate Besu node
w3 = Web3(Web3.HTTPProvider(f"http://127.0.0.1:{rpc_ports[player_id]}"))
w3.middleware_onion.inject(ExtraDataToPOAMiddleware, layer=0)
w3.strict_bytes_type_checking = False

# =============================================================================
# ACCOUNT AND CONTRACT INITIALIZATION
# =============================================================================

# Load player's Ethereum address
with open(f"blockchain/besu-network/keys/node{player_id}.addr") as f:
    address = Web3.to_checksum_address(f.read().strip())

# Load player's private key for transaction signing
with open(f"blockchain/besu-network/node{player_id}/key") as f:
    priv_key = f.read().strip()

# Load compiled smart contract artifacts
with open("blockchain/compiled_contracts.json", "r") as f:
    compiled_contracts = json.load(f)

# Load contract registry address
with open("blockchain/registry_address.txt") as f:
    registry_address = f.read().strip()

# =============================================================================
# SMART CONTRACT INITIALIZATION
# =============================================================================

# Initialize Contract Registry
abi_registry = compiled_contracts["blockchain/contracts/ContractRegistry.sol:ContractRegistry"]["abi"]
registry = w3.eth.contract(address=registry_address, abi=abi_registry)

# Get PokerToken contract from registry
name_bytes32 = w3.to_bytes(text="PokerToken").ljust(32, b'\0')
token_address = registry.functions.getContract(name_bytes32).call()
abi_token = compiled_contracts["blockchain/contracts/PokerToken.sol:PokerToken"]["abi"]
token = w3.eth.contract(address=token_address, abi=abi_token)

# Get GameManager contract from registry
name_bytes32_gm = w3.to_bytes(text="GameManager").ljust(32, b'\0')
gm_address = registry.functions.getContract(name_bytes32_gm).call()
abi_gm = compiled_contracts["blockchain/contracts/GameManager.sol:GameManager"]["abi"]
game_manager = w3.eth.contract(address=gm_address, abi=abi_gm)

# =============================================================================
# SGX ENCLAVE INITIALIZATION
# =============================================================================

# Load SGX enclave shared library and initialize
lib = ctypes.CDLL(os.path.abspath("enclave/App/EnclaveWrapper.so"))
assert lib.ew_init_enclave(b"enclave/enclave.signed.so") == 0

# =============================================================================
# SGX ENCLAVE CTYPES STRUCTURE DEFINITIONS
# =============================================================================

class SGXReport(ctypes.Structure):
    """SGX attestation report structure for remote attestation."""
    _fields_ = [("data", ctypes.c_uint8 * 432)]

# =============================================================================
# SGX ENCLAVE FUNCTION PROTOTYPES
# =============================================================================

# Configure enclave function signatures for proper type checking and safety

# Key generation and attestation
lib.ew_generate_keypair_and_attestation.restype = ctypes.c_int
lib.ew_generate_keypair_and_attestation.argtypes = [
    ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t,
    ctypes.POINTER(SGXReport), ctypes.POINTER(ctypes.c_uint8),
    ctypes.POINTER(ctypes.c_size_t), ctypes.c_size_t, ctypes.c_size_t
]

# Verification and encryption for all players
lib.ew_verify_and_encrypt_for_all_players.restype = ctypes.c_int
lib.ew_verify_and_encrypt_for_all_players.argtypes = [
    ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t, ctypes.c_size_t,
    ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t, ctypes.c_size_t,
    ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t,
    ctypes.POINTER(ctypes.c_size_t), ctypes.c_size_t,
    ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t, ctypes.c_size_t,
    ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)
]

# Decryption and card shuffling
lib.ew_decrypt_and_shuffle.restype = ctypes.c_int
lib.ew_decrypt_and_shuffle.argtypes = [
    ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t, ctypes.c_size_t, ctypes.c_size_t,
    ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t, ctypes.c_size_t,
    ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t,
    ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t,
    ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t, ctypes.c_size_t
]

# Phase readiness signatures
lib.ew_sign_flop_ready.restype = lib.ew_sign_turn_ready.restype = lib.ew_sign_river_ready.restype = ctypes.c_int
lib.ew_sign_flop_ready.argtypes = lib.ew_sign_turn_ready.argtypes = lib.ew_sign_river_ready.argtypes = [
    ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)
]

# Community card authorization checks
lib.ew_get_flop_if_authorized.restype = lib.ew_get_turn_if_authorized.restype = lib.ew_get_river_if_authorized.restype = ctypes.c_int
lib.ew_get_flop_if_authorized.argtypes = [
    ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t,
    ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t, ctypes.c_size_t
]
lib.ew_get_turn_if_authorized.argtypes = lib.ew_get_river_if_authorized.argtypes = [
    ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t,
    ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t, ctypes.c_size_t
]

# =============================================================================
# GLOBAL GAME STATE VARIABLES
# =============================================================================

# Player's hole cards received from SGX enclave
my_cards = None

# Flag indicating if the game setup phase is complete
game_started = False

# Player's index in the game (0-based)
my_index = 0

# List of all player addresses in the game
players_list = []

# Hash of player's public key for verification
my_pubkey_hash = None

# Cryptographic hashes of player's cards for verification
my_hand_hashes = None

# Polling interval for blockchain state checks
wait_time = 0.1

# Community cards revealed during the game
community_cards = []

# =============================================================================
# BLOCKCHAIN TRANSACTION UTILITIES
# =============================================================================

def send_tx(tx_func, max_retries=11):
    """
    Send a blockchain transaction with automatic retry logic.
    
    Args:
        tx_func: Smart contract function to execute
        max_retries: Maximum number of retry attempts
        
    Returns:
        Transaction receipt on success, None on failure
    """
    for attempt in range(max_retries):
        try:
            # Build transaction with current nonce and gas price
            nonce = w3.eth.get_transaction_count(address)
            tx = tx_func.build_transaction({
                'from': address, 
                'nonce': nonce, 
                'gasPrice': w3.to_wei("1", "gwei"), 
                'chainId': 1234
            })
            
            # Sign transaction with private key
            signed = w3.eth.account.sign_transaction(tx, priv_key)
            
            # Estimate gas and display on first attempt
            estimated = w3.eth.estimate_gas(tx)
            if attempt == 0: 
                print(f"⛽ Estimated gas: {estimated}")
            
            # Send transaction and wait for receipt
            tx_hash = w3.eth.send_raw_transaction(signed.raw_transaction)
            receipt = w3.eth.wait_for_transaction_receipt(tx_hash)
            
            # Check transaction status
            if receipt.status != 1:
                print(f"❌ Transaction failed (attempt {attempt + 1}/{max_retries})")
                if attempt < max_retries - 1:
                    print(f"🔄 Retrying...")
                    time.sleep(wait_time)
                    continue
                else:
                    print("❌ All retry attempts failed")
                    return None
            else:
                if attempt > 0: 
                    print(f"✅ Transaction successful (after {attempt + 1} attempts)")
                return receipt
                
        except Exception as e:
            print(f"❌ Transaction error (attempt {attempt + 1}/{max_retries}): {e}")
            if attempt < max_retries - 1:
                print(f"🔄 Retrying...")
                time.sleep(wait_time)
                continue
            else:
                print("❌ All retry attempts failed")
                return None
    return None

class PokerActionError(Exception): 
    """Custom exception for poker game action errors."""
    pass

# =============================================================================
# SGX SECURE GAME SETUP PHASES
# =============================================================================

def sgx_phase_1_generate_key_and_attestation():
    """
    SGX Phase 1: Generate cryptographic keypair and attestation report.
    
    This phase creates a secure keypair within the SGX enclave and generates
    an attestation report to prove the authenticity of the enclave.
    
    Returns:
        bool: True if successful, False otherwise
    """
    global my_index, players_list, my_pubkey_hash
    
    print("🔐 SGX Phase 1: Generating key and attestation...")
    
    # Get current players and determine our position
    players_list = get_players()
    my_index = players_list.index(address)
    total_players = len(players_list)
    print(f"👤 You are player {my_index + 1}")
    
    # Prepare buffers for SGX enclave call
    pubkey_size = 388
    pubkey_buffer = (ctypes.c_uint8 * pubkey_size)()
    report_buffer = SGXReport()
    pubkey_hash_buffer = (ctypes.c_uint8 * 32)()
    actual_pubkey_size = ctypes.c_size_t()
    
    # Call SGX enclave to generate keypair and attestation
    result = lib.ew_generate_keypair_and_attestation(
        pubkey_buffer, pubkey_size, ctypes.byref(report_buffer), pubkey_hash_buffer,
        ctypes.byref(actual_pubkey_size), my_index, total_players
    )
    
    if result != 0:
        print("❌ Error during key generation in enclave")
        return False
    
    # Extract generated data
    pubkey_bytes = bytes(pubkey_buffer[:actual_pubkey_size.value])
    attestation_bytes = bytes(report_buffer.data)
    my_pubkey_hash = bytes(pubkey_hash_buffer)
    
    try:
        # Publish public key, attestation and hash to blockchain
        receipt = send_tx(game_manager.functions.postPublicKeyAndAttestation(pubkey_bytes, attestation_bytes, my_pubkey_hash))
        if receipt is None or receipt.status != 1:
            print("❌ Unable to publish public key, attestation and hash")
            return False
        print("✅ Public key, attestation and hash published to blockchain")
        return True
    except Exception as e:
        print(f"❌ Error during publication: {e}")
        return False

def sgx_phase_2_verify_and_encrypt():
    """
    SGX Phase 2: Verify other players' keys and encrypt card data.
    
    This phase collects public keys from all other players, verifies their
    attestation reports, and encrypts card data for secure distribution.
    
    Returns:
        bool: True if successful, False otherwise
    """
    global players_list, my_index
    
    print("🔒 SGX Phase 2: Verification and encryption...")
    print("⏳ Waiting for all public keys...")
    
    # Wait for all players to complete key generation
    while not game_manager.functions.areAllKeysGenerated().call():
        time.sleep(wait_time)
    
    # Collect other players' cryptographic data
    other_players_count = game_manager.functions.getOtherPlayersCount(address).call()
    pubkey_size, report_size = 388, 432
    
    # Prepare buffers for other players' data
    other_pubkeys = (ctypes.c_uint8 * (other_players_count * pubkey_size))()
    other_reports = (ctypes.c_uint8 * (other_players_count * report_size))()
    expected_hashes = (ctypes.c_uint8 * (other_players_count * 32))()
    other_indices = (ctypes.c_size_t * other_players_count)()
    
    # Populate buffers with other players' data
    for i in range(other_players_count):
        pubkey, attestation, player_index = game_manager.functions.getOtherPlayerKeyAt(address, i).call()
        other_addr = players_list[player_index]
        expected_hash = game_manager.functions.getPlayerPubkeyHash(other_addr).call()
        
        # Copy data into C buffers
        ctypes.memmove(ctypes.byref(other_pubkeys, i * pubkey_size), pubkey, len(pubkey))
        ctypes.memmove(ctypes.byref(other_reports, i * report_size), attestation, min(len(attestation), report_size))
        ctypes.memmove(ctypes.byref(expected_hashes, i * 32), expected_hash, 32)
        other_indices[i] = player_index
    
    # Prepare output buffers
    ciphertext_size = 384
    total_ciphertexts_size = len(players_list) * ciphertext_size
    ciphertexts_buffer = (ctypes.c_uint8 * total_ciphertexts_size)()
    signature_size = 384
    validation_signature = (ctypes.c_uint8 * signature_size)()
    actual_signature_size = ctypes.c_size_t()
    
    # Call SGX enclave for verification and encryption
    result = lib.ew_verify_and_encrypt_for_all_players(
        other_pubkeys, other_players_count * pubkey_size, pubkey_size,
        other_reports, other_players_count * report_size, report_size,
        expected_hashes, other_players_count * 32,
        other_indices, other_players_count * ctypes.sizeof(ctypes.c_size_t),
        ciphertexts_buffer, ciphertext_size, total_ciphertexts_size,
        validation_signature, signature_size, ctypes.byref(actual_signature_size)
    )
    
    if result != 0:
        print("❌ Error during verification and encryption")
        return False
    
    print("✅ Key verification and encryption successful")
    
    # Extract encrypted data
    ciphertexts_bytes = bytes(ciphertexts_buffer)
    signature_bytes = bytes(validation_signature[:actual_signature_size.value])
    
    try:
        # Publish encrypted data to blockchain
        receipt = send_tx(game_manager.functions.postCiphertextsAndValidation(ciphertexts_bytes, signature_bytes))
        if receipt is None or receipt.status != 1:
            print("❌ Unable to publish ciphertexts")
            return False
        print("✅ Ciphertexts and validation signature published")
        return True
    except Exception as e:
        print(f"❌ Error during publication: {e}")
        return False

def sgx_phase_3_decrypt_and_shuffle():
    """
    SGX Phase 3: Decrypt ciphertexts and shuffle the deck.
    
    This phase decrypts the encrypted card data from all players and
    performs a secure shuffle to distribute cards fairly.
    
    Returns:
        bool: True if successful, False otherwise
    """
    global my_cards, my_hand_hashes
    
    print("🎲 SGX Phase 3: Decryption and deck shuffling...")
    print("⏳ Waiting for all encryptions...")
    
    # Wait for all players to complete encryption
    while not game_manager.functions.areAllEncryptionsDone().call():
        time.sleep(wait_time)
    
    # Collect encrypted data from all players
    all_ciphertexts_data = game_manager.functions.getAllCiphertextsForPlayer(address).call()
    validation_signatures_data = game_manager.functions.getAllValidationSignatures().call()
    
    # Extract player-specific ciphertexts
    ciphertext_size, nb_ciphertexts = 384, len(players_list)
    my_ciphertexts = []
    for i, full_ciphertext in enumerate(all_ciphertexts_data):
        start_pos = my_index * ciphertext_size
        end_pos = start_pos + ciphertext_size
        my_ciphertexts.append(full_ciphertext[start_pos:end_pos])
    
    # Prepare buffers for SGX enclave call
    total_ciphertexts_size = nb_ciphertexts * ciphertext_size
    ciphertexts_buffer = (ctypes.c_uint8 * total_ciphertexts_size)()
    
    # Copy ciphertexts to buffer
    for i, my_ciphertext in enumerate(my_ciphertexts):
        start_pos = i * ciphertext_size
        ctypes.memmove(ctypes.byref(ciphertexts_buffer, start_pos), my_ciphertext, len(my_ciphertext))
    
    # Prepare validation signatures buffer
    signature_size = 384
    total_signatures_size = len(validation_signatures_data) * signature_size
    validation_signatures_buffer = (ctypes.c_uint8 * total_signatures_size)()
    
    for i, signature in enumerate(validation_signatures_data):
        start_pos = i * signature_size
        ctypes.memmove(ctypes.byref(validation_signatures_buffer, start_pos), signature, min(len(signature), signature_size))
    
    # Prepare output buffers
    out_cards_buffer = (ctypes.c_uint8 * 2)()
    total_cards = len(players_list) * 2 + 5
    second_hashes_size = total_cards * 32
    second_hashes_buffer = (ctypes.c_uint8 * second_hashes_size)()
    player_hand_hashes_buffer = (ctypes.c_uint8 * 64)()
    
    # Call SGX enclave for decryption and shuffling
    result = lib.ew_decrypt_and_shuffle(
        ciphertexts_buffer, ciphertext_size, nb_ciphertexts, total_ciphertexts_size,
        out_cards_buffer, 2, 2,
        second_hashes_buffer, second_hashes_size,
        player_hand_hashes_buffer, 64,
        validation_signatures_buffer, total_signatures_size, signature_size
    )
    
    if result != 0:
        print("❌ Error during decryption and shuffling")
        return False
    
    # Extract results
    my_cards = [int(out_cards_buffer[0]), int(out_cards_buffer[1])]
    my_hand_hashes = bytes(player_hand_hashes_buffer)
    second_hashes_list = [bytes(second_hashes_buffer[i*32:(i+1)*32]) for i in range(total_cards)]
    
    # Publish hash list to blockchain
    receipt = send_tx(game_manager.functions.postHash2List(second_hashes_list))
    if receipt and receipt.status == 1:
        print("✅ Hash2 list published")
        print(f"🃏 Your cards: {card_to_string(my_cards[0])} {card_to_string(my_cards[1])}")
        return True
    
    print("❌ Unable to publish hash2 list")
    return False

def setup_game():
    """
    Orchestrate the complete SGX-based game setup process.
    
    This function coordinates all three SGX phases:
    1. Key generation and attestation
    2. Verification and encryption 
    3. Decryption and deck shuffling
    
    Returns:
        bool: True if setup is successful, False otherwise
    """
    global game_started
    
    # Start timing the setup_game function
    setup_start_time = time.time()
    
    print("🚀 Setting up game with SGX...")
    
    # Reinitialize SGX enclave for fresh setup
    lib.ew_destroy_enclave()
    assert lib.ew_init_enclave(b"enclave/enclave.signed.so") == 0
    print("🔄 Enclave reinitialized")
    
    # Wait for all players to confirm game start
    print("⏳ Waiting for all players to confirm game start...")
    while get_current_phase() != 1: 
        time.sleep(wait_time)
    print("✅ All players confirmed, game starting! KeyGeneration phase activated")
    
    # Execute SGX Phase 1: Key Generation
    if not sgx_phase_1_generate_key_and_attestation(): 
        return False
    
    # Wait for Phase 2: Encryption
    print("⏳ Waiting for Encryption phase...")
    while get_current_phase() != 2: 
        time.sleep(wait_time)
    
    # Execute SGX Phase 2: Verification and Encryption
    if not sgx_phase_2_verify_and_encrypt(): 
        return False
    
    # Wait for Phase 3: Deck Shuffle
    print("⏳ Waiting for DeckShuffle phase...")
    while get_current_phase() != 3: 
        time.sleep(wait_time)
    
    # Execute SGX Phase 3: Decryption and Shuffling
    if not sgx_phase_3_decrypt_and_shuffle(): 
        return False
    
    # Wait for all players to complete shuffling
    print("⏳ Waiting for hash2Lists verification...")
    while not game_manager.functions.areAllShufflesDone().call(): 
        time.sleep(wait_time)
    
    # Verify consistency of all hash lists
    try:
        consistent = game_manager.functions.checkHash2ListsConsistency().call()
        if not consistent:
            print("❌ Hash2Lists are not consistent")
            return False
        print("✅ All hash2Lists are consistent")
    except Exception as e:
        print(f"❌ Error during hash2Lists verification: {e}")
        return False
    
    # Wait for Preflop phase to begin
    print("⏳ Waiting for Preflop phase...")
    while get_current_phase() != 4: 
        time.sleep(wait_time)
    
    game_started = True
    
    # Calculate and display setup_game execution time
    setup_end_time = time.time()
    setup_execution_time = setup_end_time - setup_start_time
    print(f"⏱️  setup_game() execution time: {setup_execution_time:.2f} seconds")
    
    print("🎉 SGX setup complete! Game can begin.")
    return True

# =============================================================================
# GAME STATE QUERY FUNCTIONS
# =============================================================================

def get_players():
    """Get list of all players in the current game."""
    try: 
        return game_manager.functions.getPlayers().call()
    except: 
        return []

def get_current_phase():
    """Get the current game phase (0=Waiting, 1=KeyGeneration, etc.)."""
    try: 
        return game_manager.functions.currentPhase().call()
    except: 
        return 0

def get_current_player():
    """Get the address of the player whose turn it is."""
    try:
        current_idx = game_manager.functions.currentPlayerIndex().call()
        players = get_players()
        return players[current_idx] if current_idx < len(players) else None
    except: 
        return None

def get_pot():
    """Get the current pot size in tokens."""
    try: 
        return game_manager.functions.pot().call()
    except: 
        return 0

def get_current_bet():
    """Get the current highest bet amount."""
    try: 
        return game_manager.functions.currentBet().call()
    except: 
        return 0

def get_my_chips():
    """Get this player's available chip count."""
    try: 
        return game_manager.functions.getPlayerChips(address).call()
    except: 
        return 0

# =============================================================================
# UTILITY FUNCTIONS
# =============================================================================

def card_to_string(card_num):
    """
    Convert a card number (1-52) to human-readable string format.
    
    Args:
        card_num: Integer card number (1-52)
        
    Returns:
        str: Card representation (e.g., "A♠", "K♥", "10♦")
    """
    if card_num < 1 or card_num > 52: 
        return "??"
    
    # Calculate card value and suit
    value = ((card_num - 1) % 13) + 1
    suit = (card_num - 1) // 13
    
    # Define card names and suit symbols
    card_names = {1: "A", 2: "2", 3: "3", 4: "4", 5: "5", 6: "6", 7: "7", 
                  8: "8", 9: "9", 10: "10", 11: "J", 12: "Q", 13: "K"}
    suit_symbols = ["♠", "♥", "♦", "♣"]
    
    value_name = "A" if value == 1 else card_names.get(value, str(value))
    return f"{value_name}{suit_symbols[suit]}"

def am_i_folded():
    """Check if this player has folded in the current hand."""
    try: 
        return game_manager.functions.playerData(address).call()[1]
    except: 
        return False

def display_game_state():
    """Display current game state information to the player."""
    phase_names = ["Waiting", "KeyGeneration", "Encryption", "DeckShuffle", 
                   "Preflop", "Flop", "Turn", "River", "Showdown"]
    
    # Get current game information
    phase = get_current_phase()
    current_player = get_current_player()
    pot = get_pot()
    current_bet = get_current_bet()
    my_chips = get_my_chips()
    
    # Display formatted game state
    print("\n" + "="*50)
    print(f"🎮 GAME STATE\n{'='*50}")
    print(f"📍 Phase: {phase_names[phase] if phase < len(phase_names) else 'Unknown'}")
    print(f"💰 Pot: {pot} tokens\n🎯 Current bet: {current_bet} tokens\n💎 Your tokens: {my_chips}")
    
    if my_cards: 
        print(f"🃏 Your cards: {card_to_string(my_cards[0])} {card_to_string(my_cards[1])}")
    
    if community_cards: 
        print(f"🃏 Community cards: {' '.join([card_to_string(c) for c in community_cards])}")
    
    if current_player: 
        print(f"🎲 Turn: {current_player[:8]}{'... (YOU)' if current_player == address else '...'}")
    
    print("="*50)

def reset_game():
    """Reset all game state variables and reinitialize the SGX enclave."""
    global my_cards, game_started, my_index, players_list, my_pubkey_hash, my_hand_hashes
    
    # Reset all global variables
    my_cards = None
    game_started = False
    my_index = 0
    players_list = []
    my_pubkey_hash = None
    my_hand_hashes = None
    
    # Reinitialize SGX enclave
    try:
        lib.ew_destroy_enclave()
        assert lib.ew_init_enclave(b"enclave/enclave.signed.so") == 0
        print("🔄 Enclave and state reset")
    except: 
        print("⚠️ Error during enclave reinitialization")

# =============================================================================
# BETTING ROUND MANAGEMENT
# =============================================================================

def play_betting_round():
    """
    Execute a complete betting round for the current game phase.
    
    This function handles community card revelation (if applicable) and
    manages the betting actions for all players in the current phase.
    
    Returns:
        bool: True if betting round completed successfully, False if error or fold
    """
    print(f"\n💰 Betting round started!")
    initial_phase = get_current_phase()
    
    # Handle community card revelation for Flop, Turn, River phases
    if initial_phase in [5, 6, 7]:
        phase_names = {5: "Flop", 6: "Turn", 7: "River"}
        print(f"🎴 {phase_names[initial_phase]} Phase - Revelation with consensus signatures")
        
        if not reveal_community_cards():
            print(f"❌ {phase_names[initial_phase]} revelation failed")
            return False
        
        print("⏳ Waiting for all players to validate cards...")
        max_wait, wait_count = 60, 0
        while wait_count < max_wait:
            try:
                if game_manager.functions.canContinueAfterReveal().call():
                    print("✅ All cards validated! Betting begins.")
                    break
            except: 
                pass
            time.sleep(wait_time)
            wait_count += wait_time
            if wait_count % 10 == 0:
                print(f"⏳ Still waiting for card validation... ({wait_count}s)")
        
        if wait_count >= max_wait:
            print("❌ Timeout: cards not validated")
            return False
    
    # Main betting loop
    while get_current_phase() == initial_phase:
        display_game_state()
        current_player = get_current_player()
        
        # Handle folded players (spectator mode)
        if am_i_folded():
            print("🚫 You have folded. Following the game as spectator.")
            phase_before = get_current_phase()
            player_before = current_player
            while get_current_phase() == phase_before and get_current_player() == player_before:
                time.sleep(wait_time)
            continue
        
        if not current_player:
            print("❌ Error: no current player")
            break
        
        # Wait for other players' turns
        if current_player != address:
            print(f"⏳ Waiting for player {current_player[:8]}...")
            initial_phase = get_current_phase()
            wait_time_total, max_wait = 0, 60
            
            while wait_time_total < max_wait:
                time.sleep(wait_time)
                wait_time_total += wait_time
                current_phase = get_current_phase()
                
                if current_phase != initial_phase:
                    print(f"🔄 Phase changed from {initial_phase} to {current_phase}!")
                    break
                
                new_current_player = get_current_player()
                if new_current_player != current_player or new_current_player == address:
                    break
                
                if wait_time_total % 10 == 0:
                    print(f"⏳ Still waiting for player {current_player[:8]}... ({wait_time_total}s)")
            
            if wait_time_total >= max_wait:
                print("⚠️ Wait timeout reached, resuming game...")
            continue
        # Handle player's turn - action selection
        action_successful = False
        while not action_successful:
            print("\n🎯 It's your turn!")
            current_bet = get_current_bet()
            my_chips = get_my_chips()
            
            try: 
                my_current_bet = game_manager.functions.getPlayerCurrentBet(address).call()
            except: 
                pass
            
            to_call = current_bet - my_current_bet
            
            # Display available actions
            print("\n🎲 Available actions:")
            print("1. ✅ Check" if current_bet == my_current_bet else "1. ❌ Check (impossible - there's a bet)")
            print("2. 💰 Bet/Raise")
            print(f"3. 📞 Call ({to_call} tokens)" if to_call > 0 else "3. ❌ Call (impossible - nothing to call)")
            print("4. 🚫 Fold")
            
            try:
                choice = input("👉 Your choice (1-4): ").strip()
                
                if choice == "1":
                    if current_bet != my_current_bet:
                        print("❌ You cannot check! There's a bet in progress, you must call, raise or fold.")
                        continue
                    try:
                        send_tx(game_manager.functions.check())
                        print("✅ You checked")
                        action_successful = True
                    except PokerActionError as e:
                        print(e)
                        continue
                
                elif choice == "2":
                    while True:
                        try:
                            min_bet = max(current_bet + 1, 1) if current_bet > 0 else 1
                            amount = int(input(f"💰 Bet amount (min {min_bet}): "))
                            if current_bet > 0 and amount <= current_bet:
                                print(f"❌ To raise, you must bet more than {current_bet} tokens")
                                break
                            elif amount <= 0:
                                print("❌ Amount must be positive")
                                break
                            elif amount > my_chips + my_current_bet:
                                print(f"❌ You only have {my_chips} tokens available")
                                break
                            try:
                                send_tx(game_manager.functions.bet(amount))
                                print(f"✅ You bet {amount} tokens" if current_bet == 0 else f"✅ You raised to {amount} tokens")
                                action_successful = True
                                break
                            except PokerActionError as e:
                                print(e)
                                break
                        except ValueError:
                            print("❌ Please enter a valid number")
                    if action_successful: 
                        break
                
                elif choice == "3":
                    if to_call <= 0:
                        print("❌ Nothing to call. You can check.")
                        continue
                    if to_call > my_chips:
                        print(f"❌ You only have {my_chips} tokens, cannot call {to_call} tokens")
                        continue
                    try:
                        send_tx(game_manager.functions.call())
                        print(f"✅ You called ({to_call} tokens)")
                        action_successful = True
                    except PokerActionError as e:
                        print(e)
                        continue
                
                elif choice == "4":
                    try:
                        send_tx(game_manager.functions.fold())
                        print("🚫 You folded")
                        return True
                    except PokerActionError as e:
                        print(e)
                        continue
                
                else:
                    print("❌ Invalid choice. Please choose 1, 2, 3 or 4.")
                    
            except KeyboardInterrupt:
                print("\n👋 Abandoning game")
                return False
        
        time.sleep(2)
        
        # Check if phase changed (end of betting round)
        if get_current_phase() != initial_phase:
            print(f"🔄 Phase changed! End of betting round.")
            break
        
        new_current_player = get_current_player()
        if new_current_player == address:
            print("🔄 It's your turn again! (due to a raise)")
            continue
        elif new_current_player is None:
            print("🔄 Betting round complete")
            break
    
    return True

# =============================================================================
# GAME RESULT ANALYSIS FUNCTIONS
# =============================================================================

def get_rank_name(rank):
    """
    Convert numeric hand rank to human-readable name.
    
    Args:
        rank: Numeric rank (0-8)
        
    Returns:
        str: Hand rank name
    """
    names = [
        "High Card", "One Pair", "Two Pair", "Three of a Kind",
        "Straight", "Flush", "Full House", "Four of a Kind", "Straight Flush"
    ]
    return names[rank] if rank < len(names) else "Unknown"

def format_cards(cards):
    """
    Format a list of cards as a readable string.
    
    Args:
        cards: List of card numbers
        
    Returns:
        str: Formatted card string
    """
    return "-".join([card_to_string(card) for card in cards if card > 0])

def get_player_name(player_address):
    """
    Get a friendly display name for a player address.
    
    Args:
        player_address: Ethereum address of the player
        
    Returns:
        str: Player display name
    """
    player_address = Web3.to_checksum_address(player_address)
    if player_address.lower() == address.lower(): 
        return "YOU"
    
    try:
        players = get_players()
        for i, player in enumerate(players):
            if Web3.to_checksum_address(player) == player_address:
                return f"Player {i+1}"
    except: 
        pass
    
    return f"Player {player_address[:8]}..."

def analyze_game_results(receipt):
    """
    Analyze and display detailed game results from transaction receipt.
    
    Args:
        receipt: Transaction receipt containing game result events
        
    Returns:
        bool: True if analysis successful, False otherwise
    """
    print("\n=== HAND ANALYSIS ===")
    debug_hand_events, debug_comparison_events, winner_events, hand_revealed_events = [], [], [], []
    
    # Parse events from transaction logs
    for log in receipt.logs:
        try:
            if log.topics[0] == Web3.keccak(text="HandRevealedWithHashes(address,uint8[2],bytes32[2])"):
                decoded = w3.codec.decode(['address', 'uint8[2]', 'bytes32[2]'], log.data)
                hand_revealed_events.append({
                    'player': decoded[0], 
                    'cards': [int(c) for c in decoded[1]], 
                    'handHashes': [h.hex() for h in decoded[2]]
                })
            elif log.topics[0] == Web3.keccak(text="DebugHand(address,uint8[7],uint8,uint8[5])"):
                decoded = w3.codec.decode(['address', 'uint8[7]', 'uint8', 'uint8[5]'], log.data)
                debug_hand_events.append({
                    'player': decoded[0], 
                    'allCards': [int(c) for c in decoded[1]], 
                    'rank': int(decoded[2]), 
                    'bestCards': [int(c) for c in decoded[3]]
                })
            elif log.topics[0] == Web3.keccak(text="DebugComparison(address,address,uint8,uint8,uint8[5],uint8[5],int8)"):
                decoded = w3.codec.decode(['address', 'address', 'uint8', 'uint8', 'uint8[5]', 'uint8[5]', 'int8'], log.data)
                debug_comparison_events.append({
                    'player1': decoded[0], 'player2': decoded[1], 
                    'rank1': int(decoded[2]), 'rank2': int(decoded[3]), 
                    'cards1': [int(c) for c in decoded[4]], 
                    'cards2': [int(c) for c in decoded[5]], 
                    'result': int(decoded[6])
                })
            elif log.topics[0] == Web3.keccak(text="WinnerDeclared(address,uint256)"):
                decoded = w3.codec.decode(['address', 'uint256'], log.data)
                winner_events.append({'winner': decoded[0], 'amount': int(decoded[1])})
        except: 
            continue
    
    # Display hand revelations with cryptographic hashes
    if hand_revealed_events:
        print("\n=== REVELATIONS WITH HASHES ===")
        for hand in hand_revealed_events:
            player_name = get_player_name(hand['player'])
            cards_str = f"{card_to_string(hand['cards'][0])} {card_to_string(hand['cards'][1])}"
            print(f"{player_name}: {cards_str}")
            print(f"  - Card 1 hash: {hand['handHashes'][0][:16]}...")
            print(f"  - Card 2 hash: {hand['handHashes'][1][:16]}...")
    
    # Display hand evaluations
    evaluated_hands = [h for h in debug_hand_events if h['rank'] != 99 and any(card != 0 for card in h['bestCards'])]
    if evaluated_hands:
        print("\n=== HAND EVALUATION ===")
        for hand in evaluated_hands:
            player_name = get_player_name(hand['player'])
            rank_name = get_rank_name(hand['rank'])
            best_cards_formatted = format_cards(hand['bestCards'])
            all_cards_formatted = format_cards(hand['allCards'])
            print(f"{player_name}: {rank_name} ({best_cards_formatted})")
            print(f"  - All cards: {all_cards_formatted}")
    
    # Display hand comparisons
    if debug_comparison_events:
        print("\n=== COMPARISONS ===")
        for comp in debug_comparison_events:
            player1_name = get_player_name(comp['player1'])
            player2_name = get_player_name(comp['player2'])
            rank1_name = get_rank_name(comp['rank1'])
            rank2_name = get_rank_name(comp['rank2'])
            cards1 = format_cards(comp['cards1'])
            cards2 = format_cards(comp['cards2'])
            
            if comp['result'] > 0:
                print(f"{player1_name} ({rank1_name}: {cards1}) BEATS {player2_name} ({rank2_name}: {cards2})")
            elif comp['result'] < 0:
                print(f"{player1_name} ({rank1_name}: {cards1}) LOSES TO {player2_name} ({rank2_name}: {cards2})")
            else:
                print(f"{player1_name} ({rank1_name}: {cards1}) TIES WITH {player2_name} ({rank2_name}: {cards2})")
    
    # Display final results
    print("\n=== RESULTS ===")
    if not winner_events:
        print("❌ No winner declared!")
        return False
    elif len(winner_events) == 1:
        winner_address = Web3.to_checksum_address(winner_events[0]['winner'])
        winner_name = get_player_name(winner_address)
        winner_hand = next((h for h in evaluated_hands if Web3.to_checksum_address(h['player']) == winner_address), None)
        winner_rank_name = get_rank_name(winner_hand['rank']) if winner_hand else "Unknown"
        winner_cards = format_cards(winner_hand['bestCards']) if winner_hand else "Unknown"
        print(f"🏆 WINNER: {winner_name}\n   Winning hand: {winner_rank_name} ({winner_cards})\n   Pot won: {winner_events[0]['amount']} tokens")
        
        if winner_address.lower() == address.lower():
            print("🎊 Congratulations! You won!")
        else:
            print("😔 You lost this round.")
        return True
    else:
        print(f"🤝 SPLIT POT between {len(winner_events)} players:")
        for winner in winner_events:
            winner_address = Web3.to_checksum_address(winner['winner'])
            winner_name = get_player_name(winner_address)
            winner_hand = next((h for h in evaluated_hands if Web3.to_checksum_address(h['player']) == winner_address), None)
            winner_rank_name = get_rank_name(winner_hand['rank']) if winner_hand else "Unknown"
            winner_cards = format_cards(winner_hand['bestCards']) if winner_hand else "Unknown"
            print(f"   {winner_name}: {winner_rank_name} ({winner_cards}) - {winner['amount']} tokens")
        return True

def play_full_game():
    """
    Execute the complete poker game from setup to conclusion.
    
    This function manages the entire game flow including SGX setup,
    betting rounds for each phase, and final showdown with result analysis.
    
    Returns:
        bool: True if game completed successfully, False otherwise
    """
    global game_started
    
    if not game_started:
        if not setup_game(): 
            return False
        game_started = True
    
    print("\n🎮 POKER GAME BEGINS!")
    
    while True:
        phase = get_current_phase()
        phase_names = ["Waiting", "KeyGeneration", "Encryption", "DeckShuffle", 
                      "Preflop", "Flop", "Turn", "River", "Showdown"]
        
        if phase <= 3:
            print(f"⏳ SGX Phase {phase_names[phase]} in progress...")
            time.sleep(3)
            continue
        
        elif phase == 8:  # Showdown
            print("\n🏆 SHOWDOWN! Hand revelation with cryptographic verification...")
            
            # Start timing the showdown process
            showdown_start_time = time.time()
            
            if am_i_folded():
                print("🚫 You folded. Following the game as spectator.")
            else:
                try:
                    cards_array = [int(my_cards[0]), int(my_cards[1])]
                    hand_hash_1 = my_hand_hashes[0:32]
                    hand_hash_2 = my_hand_hashes[32:64]
                    
                    print(f"🔍 Debug cryptographic revelation:")
                    print(f"  Cards: {cards_array}")
                    print(f"  Card 1 hash: {hand_hash_1.hex()}")
                    print(f"  Card 2 hash: {hand_hash_2.hex()}")
                    
                    send_tx(game_manager.functions.revealHandWithHashes(
                        cards_array, [hand_hash_1, hand_hash_2]
                    ))
                    print(f"✅ Hand revealed with hashes: {card_to_string(my_cards[0])} {card_to_string(my_cards[1])}")
                    
                except Exception as e:
                    print(f"❌ Error during revelation: {e}")
                    print(f"Debug - My cards: {my_cards}")
                    print(f"Debug - My hand hashes: {my_hand_hashes.hex() if my_hand_hashes else 'None'}")
            
            print("⏳ Waiting for other players' revelations...")
            time.sleep(5)
            
            # Mark the end of revelation phase and start of result calculation
            revelation_end_time = time.time()
            revelation_duration = revelation_end_time - showdown_start_time
            print(f"⏱️  Hand revelation phase completed in: {revelation_duration:.2f} seconds")
            
            print("⏳ Waiting for game results...")
            receipt = None
            for _ in range(30):
                receipt = find_determine_winner_receipt()
                if receipt:
                    # Calculate total time from end of revelation to result announcement
                    results_announcement_time = time.time()
                    results_delay = results_announcement_time - revelation_end_time
                    total_showdown_time = results_announcement_time - showdown_start_time
                    
                    print(f"⏱️  Time from revelation end to results: {results_delay:.2f} seconds")
                    print(f"⏱️  Total showdown duration: {total_showdown_time:.2f} seconds")
                    
                    print("✅ Results found via transaction! Analyzing...")
                    analyze_game_results(receipt)
                    break
                time.sleep(wait_time)
            else:
                print("❌ Unable to find game results.")
            
            print("🎉 Game completed!")
            reset_game()
            break
        
        else:  # Betting phases (Preflop, Flop, Turn, River)
            print(f"\n🎴 Phase: {phase_names[phase]}")
            print(f"💰 Starting betting round for {phase_names[phase]} phase...")
            
            if not play_betting_round():
                print("❌ Error during betting round or game abandoned")
                break
            
            print("⏳ Waiting for phase change...")
            current_phase = phase
            retry_count = 0
            while get_current_phase() == current_phase and retry_count < 30:
                time.sleep(wait_time)
                retry_count += wait_time
            
            if retry_count >= 30:
                print("⚠️ Timeout waiting for phase change")
                break
    
    return True

def find_determine_winner_receipt():
    """
    Search for transaction receipts containing winner determination events.
    
    This function scans recent blocks to find the transaction that determined
    the game winner and contains all the necessary debugging information.
    
    Returns:
        Transaction receipt if found, None otherwise
    """
    try:
        latest_block = w3.eth.block_number
        print(f"🔍 Searching blocks {max(1, latest_block - 10)} to {latest_block}...")
        
        for block_num in range(max(1, latest_block - 10), latest_block + 1):
            try:
                block = w3.eth.get_block(block_num, full_transactions=True)
                for tx in block.transactions:
                    if tx.to and tx.to.lower() == game_manager.address.lower():
                        try:
                            receipt = w3.eth.get_transaction_receipt(tx.hash)
                            if receipt.status == 1 and receipt.logs:
                                # Check for winner events
                                has_winner_events = any(
                                    log.topics[0] == Web3.keccak(text="WinnerDeclared(address,uint256)") 
                                    for log in receipt.logs
                                )
                                # Check for debug events
                                has_debug_events = any(
                                    log.topics[0] == Web3.keccak(text="DebugHand(address,uint8[7],uint8,uint8[5])") 
                                    for log in receipt.logs
                                )
                                
                                if has_winner_events and has_debug_events:
                                    print(f"✅ Winner determination transaction found in block {block_num}")
                                    return receipt
                        except: 
                            continue
            except: 
                continue
        
        print("❌ No winner determination transaction found")
        return None
        
    except Exception as e:
        print(f"❌ Error during search: {e}")
        return None

def sign_phase_ready(phase):
    """
    Generate SGX signature to confirm readiness for a specific game phase.
    
    Args:
        phase: Game phase number (5=Flop, 6=Turn, 7=River)
        
    Returns:
        bytes: Signature if successful, None otherwise
    """
    phase_names = {5: "flop", 6: "turn", 7: "river"}
    if phase not in phase_names: 
        return None
    
    phase_name = phase_names[phase]
    print(f"🔏 Generating consensus signature for {phase_name}...")
    
    signature_buffer = (ctypes.c_uint8 * 384)()
    actual_size = ctypes.c_size_t()
    
    # Call appropriate SGX function based on phase
    if phase == 5:
        result = lib.ew_sign_flop_ready(signature_buffer, 384, ctypes.byref(actual_size))
    elif phase == 6:
        result = lib.ew_sign_turn_ready(signature_buffer, 384, ctypes.byref(actual_size))
    elif phase == 7:
        result = lib.ew_sign_river_ready(signature_buffer, 384, ctypes.byref(actual_size))
    else: 
        return None
    
    if result != 0:
        print(f"❌ Error during {phase_name} signature generation")
        return None
    
    signature_bytes = bytes(signature_buffer[:actual_size.value])
    print(f"✅ {phase_name.capitalize()} signature generated")
    return signature_bytes

def get_cards_if_authorized(phase):
    """
    Retrieve community cards from SGX enclave if properly authorized.
    
    This function collects signatures from all players and uses them to
    authorize the release of community cards from the SGX enclave.
    
    Args:
        phase: Game phase number (5=Flop, 6=Turn, 7=River)
        
    Returns:
        list: List of card numbers if authorized, None otherwise
    """
    phase_names = {5: "flop", 6: "turn", 7: "river"}
    if phase not in phase_names: 
        return None
    
    phase_name = phase_names[phase]
    
    # Collect all player signatures for this phase
    try:
        all_signatures = game_manager.functions.getAllReadySignatures(phase).call()
    except Exception as e:
        print(f"❌ Error retrieving {phase_name} signatures: {e}")
        return None
    
    # Verify all signatures are collected
    if len(all_signatures) != len(players_list):
        print(f"⏳ {phase_name.capitalize()} signatures incomplete ({len(all_signatures)}/{len(players_list)})")
        return None
    
    for i, sig in enumerate(all_signatures):
        if len(sig) == 0:
            print(f"⏳ Missing {phase_name} signature for player {i}")
            return None
    
    print(f"✅ All {phase_name} signatures collected")
    
    # Prepare signature buffer for SGX enclave
    signature_size = 384
    total_signatures_size = len(all_signatures) * signature_size
    signatures_buffer = (ctypes.c_uint8 * total_signatures_size)()
    
    for i, sig in enumerate(all_signatures):
        start_pos = i * signature_size
        ctypes.memmove(ctypes.byref(signatures_buffer, start_pos), sig, min(len(sig), signature_size))
    
    # Call SGX enclave to get authorized cards
    if phase == 5:  # Flop - 3 cards
        cards_buffer = (ctypes.c_uint8 * 3)()
        buffer_size = 3
        result = lib.ew_get_flop_if_authorized(
            cards_buffer, buffer_size, signatures_buffer, total_signatures_size, signature_size
        )
    elif phase == 6:  # Turn - 1 card
        cards_buffer = (ctypes.c_uint8 * 1)()
        buffer_size = 1
        result = lib.ew_get_turn_if_authorized(
            cards_buffer, buffer_size, signatures_buffer, total_signatures_size, signature_size
        )
    elif phase == 7:  # River - 1 card
        cards_buffer = (ctypes.c_uint8 * 1)()
        buffer_size = 1
        result = lib.ew_get_river_if_authorized(
            cards_buffer, buffer_size, signatures_buffer, total_signatures_size, signature_size
        )
    else: 
        return None
    
    if result != 0:
        print(f"❌ {phase_name.capitalize()} authorization failed")
        return None
    
    cards = [int(cards_buffer[i]) for i in range(buffer_size)]
    print(f"✅ {phase_name.capitalize()} cards authorized: {cards}")
    return cards

def reveal_community_cards():
    """
    Reveal community cards for the current game phase.
    
    Uses signatures from all players to collectively agree on revealing
    community cards for the current phase (Flop, Turn, or River).
    
    Returns:
        bool: True if cards were successfully revealed, False otherwise
    """
    phase = get_current_phase()
    phase_names = {5: "Flop", 6: "Turn", 7: "River"}
    
    if phase not in phase_names:
        print("⚠️ No cards to reveal for this phase")
        return False
    
    phase_name = phase_names[phase]
    
    # Start timing the phase transition
    phase_start_time = time.time()
    print(f"\n🎴 Revealing {phase_name} with consensus signatures...")
    
    # Sign readiness for this phase
    signature = sign_phase_ready(phase)
    if not signature: 
        return False
    
    print(f"📤 Publishing {phase_name} signature...")
    try:
        receipt = send_tx(game_manager.functions.postReadySignature(phase, signature))
        if not receipt or receipt.status != 1:
            print(f"❌ Failed to publish {phase_name} signature")
            return False
        print(f"✅ {phase_name} signature published")
    except Exception as e:
        print(f"❌ Error publishing {phase_name} signature: {e}")
        return False
    
    # Wait for all players to sign
    print(f"⏳ Waiting for other players' signatures...")
    max_wait, wait_count = 30, 0
    while wait_count < max_wait:
        try:
            if game_manager.functions.areAllReadySignaturesCollected(phase).call():
                break
        except: 
            pass
        time.sleep(wait_time)
        wait_count += wait_time
        if wait_count % 5 == 0:
            print(f"⏳ Still waiting for {phase_name} signatures... ({wait_count}s)")
    
    if wait_count >= max_wait:
        print(f"❌ Timeout: {phase_name} signatures incomplete")
        return False
    
    print(f"✅ All {phase_name} signatures collected!")
    
    # Get authorized cards for this phase
    cards = get_cards_if_authorized(phase)
    if not cards: 
        return False
    
    print(f"📤 Publishing {phase_name} cards...")
    try:
        if phase == 5:  # Flop - 3 cards
            cards_str = f"{cards[0]},{cards[1]},{cards[2]}"
            community_cards.extend(cards)
        else:  # Turn or River - 1 card
            cards_str = str(cards[0])
            community_cards.append(cards[0])
        
        receipt = send_tx(game_manager.functions.postRevealedCard(cards_str.encode()))
        if not receipt or receipt.status != 1:
            print(f"❌ Failed to publish {phase_name} cards")
            return False
        
        print(f"✅ {phase_name} cards published: {cards_str}")
        
        # Calculate and display phase transition time
        phase_end_time = time.time()
        phase_transition_time = phase_end_time - phase_start_time
        print(f"⏱️  {phase_name} phase transition time: {phase_transition_time:.2f} seconds")
        
        if phase == 5:
            print(f"🃏 {phase_name}: {card_to_string(cards[0])} {card_to_string(cards[1])} {card_to_string(cards[2])}")
        else:
            print(f"🃏 {phase_name}: {card_to_string(cards[0])}")
        return True
    except Exception as e:
        print(f"❌ Error publishing {phase_name} cards: {e}")
        return False

# =============================================================================
# MAIN GAME INTERFACE
# =============================================================================

print("📡 Connection ready. Available commands: balance, join, start, status, reset, exit")

while True:
    print("\n📜 Commands: [balance, join, start, status, reset, exit]")
    cmd = input("⏳ > ").strip().lower()
    
    if cmd == "exit": 
        break
    
    elif cmd == "balance":
        balance = token.functions.balanceOf(address).call()
        print(f"💰 Current balance: {balance} tokens")
    
    elif cmd == "join":
        players = get_players()
        if address in players:
            print("✅ You are already registered in the game.")
        elif len(players) == 0:
            try:
                send_tx(game_manager.functions.createGame())
                print("🎲 Game created and you are registered.")
            except Exception as e:
                print(f"❌ Error creating game: {e}")
        elif len(players) < 10:
            try:
                send_tx(game_manager.functions.joinGame())
                print("🎲 You joined the game.")
            except Exception as e:
                print(f"❌ Error joining game: {e}")
        else:
            print("❌ Game is already full (10 players maximum).")
        
        players = get_players()
        print(f"👥 Registered players: {len(players)}")
    
    elif cmd == "start":
        players = get_players()
        if address not in players:
            print("❌ You must first join the game.")
        elif len(players) < 2:
            print(f"⏳ At least 2 players needed to start ({len(players)}/2 minimum).")
        elif len(players) > 10:
            print("❌ Too many registered players (max 10).")
        else:
            has_started = game_manager.functions.hasStarted(address).call()
            if has_started:
                print("✅ You have already confirmed your start.")
            else:
                try:
                    send_tx(game_manager.functions.startGame())
                    print("✅ You have confirmed your start.")
                except Exception as e:
                    print(f"❌ Error during start: {e}")
            
            print("⏳ Waiting for all players to confirm start...")
            wait_count = 0
            while True:
                all_started = True
                players = get_players()
                for p in players:
                    if not game_manager.functions.hasStarted(p).call():
                        all_started = False
                        break
                if all_started:
                    print("✅ All players confirmed, game will begin!")
                    break
                time.sleep(wait_time)
                wait_count += wait_time
                if wait_count % 10 == 0:
                    print(f"⏳ Still waiting... ({wait_count}s)")
            
            tokenbet = False
            while not tokenbet:
                balance = token.functions.balanceOf(address).call()
                print(f"💰 Your current balance: {balance} tokens\nHow many tokens do you want to bet?")
                try:
                    bet_amount = int(input("💰 Bet amount: "))
                    if bet_amount > balance:
                        print(f"❌ Insufficient balance! You have {balance} tokens, trying to bet {bet_amount}")
                        continue
                    if bet_amount <= 0:
                        print("❌ Amount must be positive")
                        continue
                    print(f"🔐 Approving {bet_amount} tokens...")
                    send_tx(token.functions.approve(gm_address, int(bet_amount)))
                    print("✅ Approval successful")
                    send_tx(game_manager.functions.addChips(bet_amount))
                    tokenbet = True
                    print(f"✅ Starting bet of {bet_amount} tokens set.")
                except ValueError:
                    print("❌ Please enter a valid number")
                except Exception as e:
                    print(f"❌ Error placing bet: {e}")
            
            if setup_game():
                print("✅ Setup complete! Automatically launching game...")
                play_full_game()
            else:
                print("❌ Error during game setup.")
    
    elif cmd == "status":
        display_game_state()
    elif cmd == "reset":
        reset_game()
        print("🔄 Game state reset.")
    
    else:
        print("❓ Unknown command.")

print("👋 Session ended.")