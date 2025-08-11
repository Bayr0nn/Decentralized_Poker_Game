"""
Poker Clique Validator Management & Ether Distribution Script

This module provides functionality for managing validators in a Clique Proof-of-Authority (PoA) 
blockchain network and distributing Ether to ensure proper account balances for poker game operations.

Key Features:
- Proposes new validators to the Clique consensus network
- Distributes Ether from a genesis account to validator accounts
- Monitors and verifies account balances across multiple nodes
- Handles gas calculations and transaction management

Author: Loïc Barbier
Description: Proposes validators for Clique PoA, distributes Ether, and verifies balances.
"""
import time
from web3 import Web3
from web3.middleware import ExtraDataToPOAMiddleware

# Network Configuration Constants
NODE1_RPC_URL = "http://127.0.0.1:8545"
NODE2_RPC_URL = "http://127.0.0.1:8546"
CHAIN_ID = 1234
TARGET_BALANCE_ETH = 100
GAS_LIMIT = 21000
GAS_PRICE_GWEI = 1

# File Path Constants
NODE1_ADDR_PATH = "blockchain/besu-network/keys/node1.addr"
NODE2_ADDR_PATH = "blockchain/besu-network/keys/node2.addr"  
NODE3_ADDR_PATH = "blockchain/besu-network/keys/node3.addr"
NODE1_KEY_PATH = "blockchain/besu-network/node1/key"

def read_address(path):
    """
    Read and return a checksum address from a file.
    
    Args:
        path (str): File path containing the Ethereum address
        
    Returns:
        str: Checksummed Ethereum address
        
    Raises:
        FileNotFoundError: If the address file doesn't exist
        ValueError: If the address format is invalid
    """
    with open(path) as f:
        addr = f.read().strip()
        return Web3.to_checksum_address(addr)

def propose_validator(w3, validator_address):
    """
    Propose a validator to the Clique network using RPC clique_propose.
    
    In Clique PoA consensus, existing validators must propose new validators
    for them to be added to the network. This function submits a proposal
    to add a new validator with voting authority.
    
    Args:
        w3 (Web3): Web3 instance connected to a Clique node
        validator_address (str): Checksummed address of the proposed validator
        
    Returns:
        dict: Result of the clique_propose RPC call
    """
    result = w3.manager.request_blocking("clique_propose", [validator_address, True])
    print(f"Proposed {validator_address} as validator. Result: {result}")

def show_validators(w3):
    """
    Display the list of active validators in the Clique network.
    
    Queries the network for the current list of authorized validators
    and displays them in a formatted output.
    
    Args:
        w3 (Web3): Web3 instance connected to a Clique node
    """
    block = "latest"
    validators = w3.manager.request_blocking("clique_getSigners", [block])
    print("\n✅ Active validators:")
    for v in validators:
        print(f" - {v}")

def send_ether(w3, from_addr, to_addr, amount_wei, private_key):
    """
    Send Ether from one account to another, adjusting for gas if needed.
    
    This function handles the complete transaction flow including:
    - Calculating gas costs and checking account balance sufficiency
    - Automatically adjusting transfer amount if insufficient funds for gas
    - Creating, signing, and broadcasting the transaction
    - Waiting for transaction confirmation
    
    Args:
        w3 (Web3): Web3 instance for transaction management
        from_addr (str): Sender's Ethereum address
        to_addr (str): Recipient's Ethereum address  
        amount_wei (int): Amount to transfer in Wei
        private_key (str): Private key of the sender account
        
    Note:
        If the sender doesn't have enough balance for both the transfer amount
        and gas fees, the function automatically reduces the transfer amount.
    """
    nonce = w3.eth.get_transaction_count(from_addr)
    gas = GAS_LIMIT
    gas_price = w3.to_wei(GAS_PRICE_GWEI, 'gwei')
    upfront_cost = amount_wei + gas * gas_price
    balance = w3.eth.get_balance(from_addr)
    if upfront_cost > balance:
        amount_wei = balance - gas * gas_price
        print(f"⚠️ Amount adjusted to {amount_wei} wei to leave enough for gas.")
        if amount_wei <= 0:
            print("❌ Insufficient balance for transfer.")
            return
    tx = {
        'nonce': nonce,
        'to': to_addr,
        'value': amount_wei,
        'gas': gas,
        'gasPrice': gas_price,
        'chainId': CHAIN_ID
    }
    signed_tx = w3.eth.account.sign_transaction(tx, private_key)
    tx_hash = w3.eth.send_raw_transaction(signed_tx.raw_transaction)
    print(f"Transferred {amount_wei} wei from {from_addr} to {to_addr}. Tx hash: {tx_hash.hex()}")
    w3.eth.wait_for_transaction_receipt(tx_hash)

def main():
    """
    Main entry point: propose validators, distribute Ether, and show balances.
    
    This function orchestrates the complete validator setup and account funding process:
    
    1. **Network Connection**: Establishes connections to multiple Clique nodes
    2. **Validator Proposal**: Proposes additional validators to expand network authority  
    3. **Network Convergence**: Waits for validator proposals to be accepted
    4. **Balance Management**: Ensures all validator accounts have sufficient Ether
    5. **Verification**: Displays final account balances for confirmation
    
    Network Configuration:
    - Node 1: http://127.0.0.1:8545 (Primary validator with genesis funds)
    - Node 2: http://127.0.0.1:8546 (Secondary validator)
    - Node 3: Will be added as third validator
    
    Target Balance: 100 ETH per validator account
    
    Raises:
        ConnectionError: If unable to connect to blockchain nodes
        FileNotFoundError: If required key/address files are missing
        ValueError: If invalid addresses or keys are provided
    """
    # Establish connections to Clique PoA nodes with appropriate middleware
    w3_1 = Web3(Web3.HTTPProvider(NODE1_RPC_URL))
    w3_1.middleware_onion.inject(ExtraDataToPOAMiddleware, layer=0)
    w3_2 = Web3(Web3.HTTPProvider(NODE2_RPC_URL))
    w3_2.middleware_onion.inject(ExtraDataToPOAMiddleware, layer=0)

    # Load validator addresses from key files
    addr2 = read_address(NODE2_ADDR_PATH)
    addr3 = read_address(NODE3_ADDR_PATH)

    # Phase 1: Propose new validators to expand network authority
    # Propose addr2 as validator from node1
    propose_validator(w3_1, addr2)
    print("Waiting 2 seconds before adding the third validator...")
    time.sleep(2)

    # Propose addr3 as validator from both node1 and node2 (requires majority)
    propose_validator(w3_1, addr3)
    propose_validator(w3_2, addr3)

    print("Validator addition complete.")
    print("Waiting 4 seconds for validators to be accepted...")
    time.sleep(4)
    show_validators(w3_1)

    print("Transferring Ether to balance accounts...")

    # Load primary account (node1) with genesis funds for distribution
    addr1 = read_address(NODE1_ADDR_PATH)
    with open(NODE1_KEY_PATH) as f:
        priv1 = f.read().strip()

    # Phase 2: Ensure all validator accounts have sufficient Ether balance
    # Target balance: 100 ETH in wei for poker game operations
    target_balance = TARGET_BALANCE_ETH * 10**18

    # Fund addr2 if balance is insufficient
    balance2 = w3_1.eth.get_balance(addr2)
    if balance2 < target_balance:
        send_ether(w3_1, addr1, addr2, target_balance - balance2, priv1)

    # Fund addr3 if balance is insufficient  
    balance3 = w3_1.eth.get_balance(addr3)
    if balance3 < target_balance:
        send_ether(w3_1, addr1, addr3, target_balance - balance3, priv1)

    # Phase 3: Display final account balances for verification
    print("Checking balances:")
    print(f"Balance addr1: {w3_1.from_wei(w3_1.eth.get_balance(addr1), 'ether')} ETH")
    print(f"Balance addr2: {w3_1.from_wei(w3_1.eth.get_balance(addr2), 'ether')} ETH")
    print(f"Balance addr3: {w3_1.from_wei(w3_1.eth.get_balance(addr3), 'ether')} ETH")


if __name__ == "__main__":
    """
    Script entry point with error handling and user feedback.
    
    Executes the main validator setup process with comprehensive error handling
    to provide clear feedback on any issues encountered during execution.
    """
    try:
        main()
        print("\n✅ Validator setup and balance distribution completed successfully!")
    except FileNotFoundError as e:
        print(f"❌ Error: Required file not found - {e}")
        print("Please ensure all key and address files are present in the expected locations.")
    except ConnectionError as e:
        print(f"❌ Error: Could not connect to blockchain nodes - {e}")
        print("Please ensure the Clique network is running on the expected ports.")
    except ValueError as e:
        print(f"❌ Error: Invalid data format - {e}")
        print("Please check that all address and key files contain valid data.")
    except Exception as e:
        print(f"❌ Unexpected error occurred: {e}")
        print("Please check the logs and network configuration.")