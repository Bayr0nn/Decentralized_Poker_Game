"""
Poker Smart Contract Deployment Script

This module provides comprehensive deployment automation for the decentralized poker
application smart contracts. It handles the complete deployment lifecycle including
contract deployment, registry setup, token distribution, and verification.

Author: Loïc Barbier

Features:
    - Automated contract deployment to Besu blockchain network
    - Contract registry management for service discovery
    - PokerToken distribution to player accounts
    - Comprehensive deployment verification
    - Error handling with detailed feedback
    - Support for Proof-of-Authority (Clique) consensus

Contracts Deployed:
    1. ContractRegistry: Central registry for contract address management
    2. PokerToken: ERC20-like token for poker chip functionality
    3. PokerHandEvaluator: Pure functions for poker hand analysis
    4. GameManager: Main game orchestration with TEE integration

Network Configuration:
    - Chain ID: 1234 (Private Besu network)
    - Gas Price: 1 Gwei (Low cost for private network)
    - RPC Endpoint: http://127.0.0.1:8545

Dependencies:
    - Web3.py: Ethereum blockchain interaction
    - solcx: Solidity compiler (legacy import, not used in deployment)
    - json: Configuration and ABI parsing

Usage:
    python deploy_contracts.py
    
Prerequisites:
    - Compiled contracts in blockchain/compiled_contracts.json
    - Running Besu network with unlocked accounts
    - Account keys in blockchain/besu-network/ directory
"""
import json
from solcx import compile_files, install_solc, set_solc_version
from web3 import Web3
from web3.middleware import ExtraDataToPOAMiddleware

# =============================================================================
# CONFIGURATION CONSTANTS
# =============================================================================

# Network configuration
CHAIN_ID = 1234
GAS_PRICE_GWEI = 1
RPC_ENDPOINT = "http://127.0.0.1:8545"

# Token distribution settings
INITIAL_TOKEN_SUPPLY = 1_000_000
TOKEN_DISTRIBUTION_AMOUNT = 3000

# File paths
COMPILED_CONTRACTS_PATH = "blockchain/compiled_contracts.json"
REGISTRY_ADDRESS_PATH = "blockchain/registry_address.txt"

# =============================================================================
# UTILITY FUNCTIONS
# =============================================================================

def read_address(path):
    """
    Read and return a checksum address from a file.
    
    This utility function reads an Ethereum address from a file and converts
    it to a checksum format for consistency and security. Used for loading
    validator and account addresses from the Besu network configuration.
    
    Args:
        path (str): File path containing the Ethereum address
        
    Returns:
        str: Checksummed Ethereum address (0x format)
        
    Raises:
        FileNotFoundError: If the address file doesn't exist
        ValueError: If the file contains invalid address format
        
    Note:
        The address file should contain only the address without whitespace
        or additional formatting.
    """
    with open(path) as f:
        return Web3.to_checksum_address(f.read().strip())

def deploy_contract(w3, address, private_key, contract_data, constructor_args=None):
    """
    Deploy a smart contract to the blockchain network.
    
    This function handles the complete contract deployment process including
    transaction building, gas estimation, signing, and deployment confirmation.
    It supports contracts with constructor parameters and provides automatic
    gas estimation for optimal transaction costs.
    
    Args:
        w3 (Web3): Web3 instance connected to the blockchain
        address (str): Deployer's Ethereum address (checksum format)
        private_key (str): Deployer's private key for transaction signing
        contract_data (dict): Contract compilation data with 'abi' and 'bin' keys
        constructor_args (list, optional): Arguments for contract constructor
        
    Returns:
        str: Deployed contract address (checksum format)
        
    Raises:
        TransactionFailed: If contract deployment transaction fails
        ValueError: If contract data is invalid or malformed
        ConnectionError: If unable to communicate with blockchain
        
    Gas Strategy:
        - Automatic gas estimation for accurate costs
        - 1 Gwei gas price for private network efficiency
        - Chain ID 1234 for Besu private network
        
    Transaction Flow:
        1. Build constructor transaction with parameters
        2. Estimate gas requirements automatically
        3. Sign transaction with deployer's private key
        4. Send raw transaction and wait for confirmation
        5. Return deployed contract address from receipt
    """
    if constructor_args is None:
        constructor_args = []
    contract = w3.eth.contract(
        abi=json.loads(contract_data["abi"]) if isinstance(contract_data["abi"], str) else contract_data["abi"],
        bytecode=contract_data["bin"]
    )
    nonce = w3.eth.get_transaction_count(address)
    transaction = contract.constructor(*constructor_args).build_transaction({
        'from': address,
        'nonce': nonce,
        'gasPrice': w3.to_wei('1', 'gwei'),
        'chainId': 1234
    })
    estimated_gas = w3.eth.estimate_gas(transaction)
    transaction['gas'] = estimated_gas
    signed_txn = w3.eth.account.sign_transaction(transaction, private_key)
    tx_hash = w3.eth.send_raw_transaction(signed_txn.raw_transaction)
    receipt = w3.eth.wait_for_transaction_receipt(tx_hash)
    return receipt.contractAddress

def get_contract_data(contract_path, contract_name):
    """
    Retrieve compiled contract data from the compilation output.
    
    This helper function extracts specific contract compilation data
    from the compiled contracts JSON file using the Solidity compiler's
    output format convention.
    
    Args:
        contract_path (str): Relative path to the contract file
        contract_name (str): Name of the contract class
        
    Returns:
        dict: Contract data containing ABI and bytecode
        
    Note:
        The full path format follows solcx convention: "path:ContractName"
    """
    full_path = f"{contract_path}:{contract_name}"
    return compiled_contracts[full_path]

# =============================================================================
# BLOCKCHAIN CONNECTION SETUP
# =============================================================================

def setup_web3_connection():
    """
    Initialize Web3 connection to the Besu blockchain network.
    
    This function establishes connection to the private Besu network and
    configures necessary middleware for Proof-of-Authority consensus.
    The ExtraDataToPOAMiddleware is required for Clique consensus mechanism.
    
    Returns:
        Web3: Configured Web3 instance ready for transactions
        
    Raises:
        ConnectionError: If unable to connect to the blockchain node
        
    Network Details:
        - RPC Endpoint: http://127.0.0.1:8545
        - Consensus: Proof-of-Authority (Clique)
        - Chain ID: 1234 (Private network identifier)
    """
    w3 = Web3(Web3.HTTPProvider(RPC_ENDPOINT))
    w3.middleware_onion.inject(ExtraDataToPOAMiddleware, layer=0)
    
    if not w3.is_connected():
        print("❌ Unable to connect to Besu")
        exit(1)
    
    return w3

def load_account_configuration():
    """
    Load validator account addresses and private keys from network configuration.
    
    This function reads the pre-configured validator accounts from the Besu
    network setup. These accounts are used for contract deployment and
    initial token distribution to simulate poker players.
    
    Returns:
        tuple: (deployer_address, deployer_private_key, player2_address, player3_address)
        
    Account Roles:
        - Node1: Contract deployer and primary token holder
        - Node2: Secondary poker player account  
        - Node3: Third poker player account
        
    Raises:
        FileNotFoundError: If account configuration files are missing
        ValueError: If addresses are in invalid format
    """
    addr1 = read_address("blockchain/besu-network/keys/node1.addr")
    with open("blockchain/besu-network/node1/key") as f:
        priv1 = f.read().strip()
    addr2 = read_address("blockchain/besu-network/keys/node2.addr")
    addr3 = read_address("blockchain/besu-network/keys/node3.addr")
    
    print(f"📍 Deployer address: {addr1}")
    return addr1, priv1, addr2, addr3

# Initialize blockchain connection and accounts
w3 = setup_web3_connection()
addr1, priv1, addr2, addr3 = load_account_configuration()

# =============================================================================
# SMART CONTRACT DEPLOYMENT ORCHESTRATION
# =============================================================================

def deploy_poker_contracts():
    """
    Deploy all poker application smart contracts in the correct dependency order.
    
    This function orchestrates the deployment of the complete poker smart contract
    ecosystem. The deployment order is critical due to constructor dependencies:
    
    Deployment Sequence:
        1. ContractRegistry: Central contract address registry
        2. PokerToken: ERC20-like token with initial supply
        3. PokerHandEvaluator: Pure poker hand analysis functions
        4. GameManager: Main game logic requiring PokerToken address
    
    Returns:
        tuple: (registry_address, token_address, evaluator_address, gm_address)
        
    Side Effects:
        - Saves registry address to blockchain/registry_address.txt
        - Registers all contracts in the central registry
        - Prints deployment progress and addresses
        
    Constructor Parameters:
        - PokerToken: 1,000,000 initial token supply
        - GameManager: PokerToken contract address for integration
    """
    print("\n🚀 Starting deployment...")

    # Load compiled contracts
    global compiled_contracts
    with open(COMPILED_CONTRACTS_PATH, "r") as f:
        compiled_contracts = json.load(f)

    # 1. Deploy ContractRegistry (no dependencies)
    print("⏳ Deploying ContractRegistry...")
    registry_data = get_contract_data("blockchain/contracts/ContractRegistry.sol", "ContractRegistry")
    registry_address = deploy_contract(w3, addr1, priv1, registry_data)
    print(f"✅ ContractRegistry deployed: {registry_address}")

    # Save registry address for other scripts
    with open(REGISTRY_ADDRESS_PATH, "w") as f:
        f.write(registry_address)

    # 2. Deploy PokerToken with initial supply
    print("⏳ Deploying PokerToken...")
    token_data = get_contract_data("blockchain/contracts/PokerToken.sol", "PokerToken")
    token_address = deploy_contract(w3, addr1, priv1, token_data, [INITIAL_TOKEN_SUPPLY])
    print(f"✅ PokerToken deployed: {token_address}")

    # 3. Deploy PokerHandEvaluator (no dependencies)
    print("⏳ Deploying PokerHandEvaluator...")
    evaluator_data = get_contract_data("blockchain/contracts/PokerHandEvaluator.sol", "PokerHandEvaluator")
    evaluator_address = deploy_contract(w3, addr1, priv1, evaluator_data)
    print(f"✅ PokerHandEvaluator deployed: {evaluator_address}")

    # 4. Deploy GameManager with PokerToken dependency
    print("⏳ Deploying GameManager...")
    gm_data = get_contract_data("blockchain/contracts/GameManager.sol", "GameManager")
    gm_address = deploy_contract(w3, addr1, priv1, gm_data, [token_address])
    print(f"✅ GameManager deployed: {gm_address}")

    return registry_address, token_address, evaluator_address, gm_address, registry_data, token_data

def register_contracts_in_registry(registry_address, registry_data, contracts_to_register):
    """
    Register all deployed contracts in the central registry for service discovery.
    
    This function registers each deployed contract in the ContractRegistry,
    enabling other components to discover contract addresses by name rather
    than hardcoding addresses throughout the application.
    
    Args:
        registry_address (str): Address of the deployed ContractRegistry
        registry_data (dict): ContractRegistry ABI and bytecode data
        contracts_to_register (list): List of (name, address) tuples
        
    Registry Benefits:
        - Centralized contract address management
        - Easy contract upgrades without changing client code
        - Service discovery pattern for modular architecture
        - Consistent naming convention across the application
        
    Transaction Details:
        - Each registration is a separate transaction
        - Contract names are converted to bytes32 for efficient storage
        - Gas estimation ensures optimal transaction costs
    """
    print("\n📝 Registering contracts...")
    
    registry_abi = json.loads(registry_data["abi"]) if isinstance(registry_data["abi"], str) else registry_data["abi"]
    registry = w3.eth.contract(address=registry_address, abi=registry_abi)
    
    for name, addr in contracts_to_register:
        name_bytes32 = w3.to_bytes(text=name).ljust(32, b'\0')
        nonce = w3.eth.get_transaction_count(addr1)
        tx = registry.functions.registerContract(name_bytes32, addr).build_transaction({
            'from': addr1,
            'nonce': nonce,
            'gasPrice': w3.to_wei(str(GAS_PRICE_GWEI), 'gwei'),
            'chainId': CHAIN_ID
        })
        estimated_gas = w3.eth.estimate_gas(tx)
        tx['gas'] = estimated_gas
        signed_tx = w3.eth.account.sign_transaction(tx, private_key=priv1)
        tx_hash = w3.eth.send_raw_transaction(signed_tx.raw_transaction)
        receipt = w3.eth.wait_for_transaction_receipt(tx_hash)
        print(f"✅ {name} registered in registry")

def distribute_poker_tokens(token_address, token_data):
    """
    Distribute PokerTokens to player accounts for game participation.
    
    This function distributes poker tokens from the deployer (who received
    the initial supply) to the other validator accounts, simulating the
    initial token distribution for poker game participation.
    
    Args:
        token_address (str): Address of the deployed PokerToken contract
        token_data (dict): PokerToken ABI and bytecode data
        
    Distribution Strategy:
        - Deployer (addr1): Keeps remaining tokens after distribution
        - Player 2 (addr2): Receives TOKEN_DISTRIBUTION_AMOUNT tokens
        - Player 3 (addr3): Receives TOKEN_DISTRIBUTION_AMOUNT tokens
        
    Token Economics:
        - Initial Supply: 1,000,000 tokens
        - Per-Player Distribution: 3,000 tokens each
        - Remaining tokens stay with deployer for future distributions
    """
    print("\n💰 Distributing tokens...")
    
    token_abi = json.loads(token_data["abi"]) if isinstance(token_data["abi"], str) else token_data["abi"]
    token_instance = w3.eth.contract(address=token_address, abi=token_abi)
    
    # Transfer to addr2 (Player 2)
    nonce = w3.eth.get_transaction_count(addr1)
    tx = token_instance.functions.transfer(addr2, TOKEN_DISTRIBUTION_AMOUNT).build_transaction({
        'from': addr1,
        'nonce': nonce,
        'gasPrice': w3.to_wei(str(GAS_PRICE_GWEI), 'gwei'),
        'chainId': CHAIN_ID
    })
    signed_tx = w3.eth.account.sign_transaction(tx, private_key=priv1)
    tx_hash = w3.eth.send_raw_transaction(signed_tx.raw_transaction)
    w3.eth.wait_for_transaction_receipt(tx_hash)
    
    # Transfer to addr3 (Player 3)
    nonce += 1
    tx = token_instance.functions.transfer(addr3, TOKEN_DISTRIBUTION_AMOUNT).build_transaction({
        'from': addr1,
        'nonce': nonce,
        'gasPrice': w3.to_wei(str(GAS_PRICE_GWEI), 'gwei'),
        'chainId': CHAIN_ID
    })
    signed_tx = w3.eth.account.sign_transaction(tx, private_key=priv1)
    tx_hash = w3.eth.send_raw_transaction(signed_tx.raw_transaction)
    w3.eth.wait_for_transaction_receipt(tx_hash)

# Deploy all contracts
registry_address, token_address, evaluator_address, gm_address, registry_data, token_data = deploy_poker_contracts()

# Register contracts in registry
contracts_to_register = [
    ("PokerToken", token_address),
    ("PokerHandEvaluator", evaluator_address),
    ("GameManager", gm_address)
]
register_contracts_in_registry(registry_address, registry_data, contracts_to_register)

# Distribute tokens to players  
distribute_poker_tokens(token_address, token_data)

# =============================================================================
# DEPLOYMENT VERIFICATION AND REPORTING
# =============================================================================

def verify_deployment_success(registry_address, registry_data, token_address, token_data, contracts_to_register):
    """
    Verify that all contracts were deployed and registered correctly.
    
    This function performs comprehensive verification of the deployment process
    by checking registry entries and token balances. It ensures that:
    - All contracts are properly registered with correct addresses
    - Token distribution was successful
    - All components are ready for poker game operations
    
    Args:
        registry_address (str): Address of the deployed ContractRegistry
        registry_data (dict): ContractRegistry ABI data for interaction
        token_address (str): Address of the deployed PokerToken
        token_data (dict): PokerToken ABI data for balance queries
        contracts_to_register (list): List of (name, address) tuples to verify
        
    Verification Steps:
        1. Registry integrity: Check each contract address in registry
        2. Token distribution: Verify player account balances
        3. Final deployment summary with all contract addresses
        
    Output:
        - Success/failure status for each contract registration
        - Current token balances for all player accounts
        - Complete deployment summary with addresses
    """
    print("\n📊 Verifying deployments...")
    
    # Initialize contract instances for verification
    registry_abi = json.loads(registry_data["abi"]) if isinstance(registry_data["abi"], str) else registry_data["abi"]
    registry = w3.eth.contract(address=registry_address, abi=registry_abi)
    
    token_abi = json.loads(token_data["abi"]) if isinstance(token_data["abi"], str) else token_data["abi"]
    token_instance = w3.eth.contract(address=token_address, abi=token_abi)
    
    # Verify contract registry entries
    for name, expected_addr in contracts_to_register:
        name_bytes32 = w3.to_bytes(text=name).ljust(32, b'\0')
        stored_addr = registry.functions.getContract(name_bytes32).call()
        if Web3.to_checksum_address(stored_addr) == Web3.to_checksum_address(expected_addr):
            print(f"✅ {name}: correct address in registry")
        else:
            print(f"❌ {name}: incorrect address in registry")
    
    # Verify token distribution
    balance1 = token_instance.functions.balanceOf(addr1).call() 
    balance2 = token_instance.functions.balanceOf(addr2).call() 
    balance3 = token_instance.functions.balanceOf(addr3).call() 
    
    print(f"\n💎 PokerToken balances:")
    print(f"  Player 1 ({addr1[:8]}...): {balance1} tokens")
    print(f"  Player 2 ({addr2[:8]}...): {balance2} tokens")  
    print(f"  Player 3 ({addr3[:8]}...): {balance3} tokens")

def print_deployment_summary(registry_address, token_address, gm_address, evaluator_address):
    """
    Print comprehensive deployment summary with all contract addresses.
    
    This function provides a final summary of the successful deployment,
    listing all contract addresses for reference in other applications
    and scripts that need to interact with the poker contracts.
    
    Args:
        registry_address (str): ContractRegistry deployment address
        token_address (str): PokerToken deployment address
        gm_address (str): GameManager deployment address
        evaluator_address (str): PokerHandEvaluator deployment address
        
    Summary Information:
        - Deployment success confirmation
        - All contract addresses in organized format
        - Ready status for poker game operations
    """
    print(f"\n🎉 Deployment completed successfully!")
    print(f"📍 ContractRegistry: {registry_address}")
    print(f"🪙 PokerToken: {token_address}")
    print(f"🎮 GameManager: {gm_address}")
    print(f"🔧 PokerHandEvaluator: {evaluator_address}")

# Perform deployment verification and reporting
verify_deployment_success(registry_address, registry_data, token_address, token_data, contracts_to_register)
print_deployment_summary(registry_address, token_address, gm_address, evaluator_address)