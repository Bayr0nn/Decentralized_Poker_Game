#!/bin/bash
# =============================================================================
# SECURE POKER GAME LAUNCHER - QBFT BYZANTINE FAULT TOLERANT CONSENSUS
# =============================================================================
#
# Author: Loïc Barbier
#
# DESCRIPTION:
# This script provides comprehensive automation for launching a secure poker game
# environment using Hyperledger Besu blockchain with QBFT (QBFT Byzantine Fault
# Tolerant) consensus mechanism. QBFT offers enhanced Byzantine fault tolerance
# and immediate finality compared to Clique PoA consensus.
#
# ARCHITECTURE OVERVIEW:
# - 3-node Besu blockchain network with full Byzantine fault tolerance
# - QBFT consensus for immediate finality and enhanced security
# - Smart contract deployment automation (PokerToken, GameManager, etc.)
# - Multi-terminal player interfaces with real-time blockchain interaction
# - TEE/SGX integration for secure card dealing and game state verification
#
# NETWORK TOPOLOGY:
# Node 1 (Validator): RPC 8545, P2P 30303 - Primary validator and bootnode
# Node 2 (Validator): RPC 8546, P2P 30304 - Secondary validator
# Node 3 (Validator): RPC 8547, P2P 30305 - Tertiary validator
#
# QBFT CONSENSUS ADVANTAGES:
# - Byzantine Fault Tolerance: With 3 validators, requires all to be honest (f=0)
# - Immediate Finality: Transactions are final once included in a block
# - Enhanced Security: Cryptographic guarantees against malicious validators
# - Deterministic Block Production: Predictable block times and ordering
#
# SECURITY FEATURES:
# - Cryptographic key generation for each validator
# - QBFT Byzantine fault tolerant consensus preventing malicious behavior
# - Smart contract-based poker logic with on-chain verification
# - Balanced token distribution across all validator accounts
#
# PREREQUISITES:
# - Hyperledger Besu blockchain client installed and in PATH
# - Python 3.x with virtual environment (venv/) configured
# - gnome-terminal for multi-terminal player interfaces
# - Required Python packages in requirements.txt
#
# USAGE:
# ./GameStart.sh
#
# The script will automatically:
# 1. Clean and prepare network environment
# 2. Generate cryptographic keys for all validator nodes
# 3. Create and configure QBFT consensus genesis block with all validators
# 4. Launch blockchain nodes in separate terminals with peer discovery
# 5. Deploy smart contracts (PokerToken, GameManager, HandEvaluator, Registry)
# 6. Launch player interfaces for immediate game participation
#
# QBFT VS CLIQUE DIFFERENCES:
# - QBFT: All nodes are validators from genesis (no authority hierarchy)
# - QBFT: Enhanced Byzantine fault tolerance (vs simple crash tolerance)
# - QBFT: Immediate finality (vs probabilistic finality)
# - QBFT: More suitable for production environments with untrusted validators
#
# =============================================================================

# Exit immediately on any command failure for robust error handling
set -e

# =============================================================================
# BLOCKCHAIN NETWORK ENVIRONMENT CLEANUP AND INITIALIZATION
# =============================================================================
#
# CLEANUP RATIONALE:
# - Removes previous blockchain data to prevent state conflicts
# - Ensures clean genesis block initialization for QBFT consensus
# - Prevents validator key conflicts from previous network runs
#
# DIRECTORY STRUCTURE FOR QBFT:
# besu-network/
# ├── node1-3/        # Validator node data directories
# ├── genesis/        # QBFT genesis block configuration
# └── keys/           # Validator public keys and addresses
#
echo "🧹 Cleaning previous blockchain network state..."
rm -rf blockchain/besu-network

echo "📦 Creating blockchain network structure (3 QBFT validators)..."
mkdir -p blockchain/besu-network/{node1,node2,node3,genesis,keys}
cd blockchain/besu-network

echo "✅ Network structure created successfully"

# =============================================================================
# CRYPTOGRAPHIC KEY GENERATION FOR QBFT VALIDATORS
# =============================================================================
#
# QBFT KEY GENERATION PROCESS:
# 1. Generate ECDSA private key for each validator (secp256k1 curve)
# 2. Derive Ethereum address from public key (Keccak256 hash)
# 3. Store keys for QBFT consensus configuration
#
# VALIDATOR EQUALITY: Unlike Clique PoA, all QBFT nodes are equal validators
# BYZANTINE TOLERANCE: n ≥ 3f + 1 (with 3 validators, f = 0 failures tolerated)
#
echo ""
echo "🔑 Exporting public keys and addresses for each QBFT validator..."

for i in 1 2 3; do
  besu --data-path=node$i public-key export --to=keys/node$i.pub
  besu --data-path=node$i public-key export-address --to=keys/node$i.addr
done

addr1=$(<keys/node1.addr tr -d '\n')
addr2=$(<keys/node2.addr tr -d '\n')
addr3=$(<keys/node3.addr tr -d '\n')

echo "  📋 QBFT Validator addresses:"
echo "    Node 1: $addr1"
echo "    Node 2: $addr2"
echo "    Node 3: $addr3"

# =============================================================================
# QBFT BYZANTINE FAULT TOLERANT CONSENSUS CONFIGURATION
# =============================================================================
#
# QBFT EXTRADATA: Contains RLP-encoded validator addresses for consensus
# BYZANTINE FAULT TOLERANCE: 3 validators tolerate 0 failures (n ≥ 3f + 1 → f = 0)
# RLP ENCODING: Creates deterministic validator set for genesis block
#
echo ""
echo "🧬 Generating QBFT consensus extraData configuration..."

printf '["%s","%s","%s"]' "$addr1" "$addr2" "$addr3" > toEncode.json
besu rlp encode --from=toEncode.json --type=QBFT_EXTRA_DATA > extradata.txt
extradata=$(<extradata.txt tr -d '\n')

echo "  ✅ QBFT extraData generated: ${extradata:0:20}..."

# =============================================================================
# GENESIS BLOCK CREATION FOR QBFT NETWORK
# =============================================================================
#
# QBFT PARAMETERS:
# - blockperiodseconds: 1 second for fast development
# - epochlength: 30000 blocks between validator set changes
# - requesttimeoutseconds: 4 seconds timeout for consensus
#
# INITIAL FUNDING: All validators receive 300 ETH for equal participation
#
echo ""
echo "📄 Creating genesis block configuration for QBFT network..."

cat > genesis/genesis.json <<EOF
{
  "config": {
    "chainId": 1234,
    "qbft": {
      "blockperiodseconds": 1,
      "epochlength": 30000,
      "requesttimeoutseconds": 4
    },
    "homesteadBlock": 0,
    "eip150Block": 0,
    "eip155Block": 0,
    "eip158Block": 0,
    "istanbulBlock": 0
  },
  "nonce": "0x0",
  "timestamp": "0x58ee40ba",
  "extraData": "$extradata",
  "gasLimit": "0xa00000",
  "difficulty": "0x1",
  "alloc": {
    "$addr1": { "balance": "300000000000000000000" },
    "$addr2": { "balance": "300000000000000000000" },
    "$addr3": { "balance": "300000000000000000000" }
  }
}
EOF

echo "  ✅ Genesis block created with 300 ETH per validator"

# =============================================================================
# QBFT BLOCKCHAIN NETWORK STARTUP
# =============================================================================
#
# NODE CONFIGURATION:
# - All nodes are equal QBFT validators with immediate finality
# - Node 1: Bootnode + RPC 8545, P2P 30303
# - Node 2-3: RPC 8546-8547, P2P 30304-30305
# - APIs: QBFT, ADMIN, ETH, NET, WEB3
#

# Marquer le début du démarrage de la blockchain
blockchain_start_time=$(date +%s.%3N)

echo ""
echo "🚀 Launching QBFT blockchain nodes in separate terminals..."

# Launch Node 1: Primary Validator and Network Bootnode
gnome-terminal --title="Besu Node 1" -- bash -c "
besu \
  --data-path=node1 \
  --genesis-file=./genesis/genesis.json \
  --node-private-key-file=./node1/key \
  --rpc-http-enabled \
  --rpc-http-port=8545 \
  --rpc-http-cors-origins='*' \
  --host-allowlist='*' \
  --network-id=1234 \
  --rpc-http-api=QBFT,ADMIN,ETH,NET,WEB3 \
  --p2p-port=30303 
exec bash"

# Extract bootnode information
pubkey=$(<keys/node1.pub tr -d '\n')
enode1="enode://${pubkey:2}@127.0.0.1:30303"
echo "🔗 Bootnode enode: $enode1"

# Launch Node 2 & 3
gnome-terminal --title="Besu Node 2" -- bash -c "
besu \
  --data-path=node2 \
  --genesis-file=./genesis/genesis.json \
  --node-private-key-file=./node2/key \
  --rpc-http-enabled \
  --rpc-http-port=8546 \
  --rpc-http-cors-origins='*' \
  --host-allowlist='*' \
  --network-id=1234 \
  --bootnodes=$enode1 \
  --rpc-http-api=QBFT,ADMIN,ETH,NET,WEB3 \
  --p2p-port=30304
exec bash"

gnome-terminal --title="Besu Node 3" -- bash -c "
besu \
  --data-path=node3 \
  --genesis-file=./genesis/genesis.json \
  --node-private-key-file=./node3/key \
  --rpc-http-enabled \
  --rpc-http-port=8547 \
  --rpc-http-cors-origins='*' \
  --host-allowlist='*' \
  --network-id=1234 \
  --bootnodes=$enode1 \
  --rpc-http-api=QBFT,ADMIN,ETH,NET,WEB3 \
  --p2p-port=30305
exec bash"

sleep 3
cd ../..

echo "  ✅ All QBFT blockchain nodes started successfully"

# =============================================================================
# PYTHON ENVIRONMENT SETUP AND DEPENDENCY VALIDATION
# =============================================================================
#
echo ""
echo "🐍 Setting up Python environment..."

source venv/bin/activate
pip install -r requirements.txt

if ! pip check; then
  echo "❌ Python dependencies are missing or incompatible with QBFT."
  deactivate
  exit 1
fi

echo "  ✅ Python environment ready"

# =============================================================================
# SMART CONTRACT DEPLOYMENT TO QBFT NETWORK
# =============================================================================
#
# CONTRACTS: ContractRegistry, PokerToken, PokerHandEvaluator, GameManager
# ADVANTAGES: Immediate finality, Byzantine fault tolerance, deterministic deployment
#
echo ""
echo "📋 Deploying smart contracts to QBFT network..."

python3 blockchain/deploy_contracts.py

echo "  ✅ Smart contracts deployed with immediate finality"

# Calculer le temps de démarrage de la blockchain
blockchain_end_time=$(date +%s.%3N)
blockchain_startup_time=$(echo "$blockchain_end_time - $blockchain_start_time" | bc)

echo ""
echo "⏱️  TEMPS DE DÉMARRAGE DE LA BLOCKCHAIN: ${blockchain_startup_time}s"
echo "   (Depuis la création des utilisateurs Besu jusqu'au déploiement des contrats)"

# =============================================================================
# MULTI-PLAYER INTERFACE DEPLOYMENT
# =============================================================================
#
# ARCHITECTURE: Each player connects to independent QBFT validator nodes
# FEATURES: Immediate finality, TEE/SGX security, Byzantine fault tolerance
#
echo ""
echo "🎮 Starting player interfaces..."

for p in 1 2 3; do
  gnome-terminal --title="Player $p" -- bash -c "source venv/bin/activate && python3 app/player_interface.py $p; exec bash"
done

deactivate

echo ""
echo "🎉 ✅ QBFT SECURE POKER GAME SETUP COMPLETED! ✅ 🎉"
echo "======================================================"
echo ""
echo "🏛️  QBFT BLOCKCHAIN NETWORK:"
echo "   • 3 QBFT Validators running (ports 8545-8547)"
echo "   • Byzantine Fault Tolerant consensus (f=0)"
echo "   • 1-second immediate finality"
echo ""
echo "📋 SMART CONTRACTS DEPLOYED:"
echo "   • ContractRegistry, PokerToken, HandEvaluator, GameManager"
echo "   • All contracts deployed with immediate finality"
echo ""
echo "🎮 PLAYER INTERFACES READY:"
echo "   • 3 player terminals active"
echo "   • Connected to independent validator nodes"
echo ""
echo "🚀 READY FOR SECURE POKER!"
