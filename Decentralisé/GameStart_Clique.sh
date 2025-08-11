#!/bin/bash
# =============================================================================
# SECURE POKER GAME LAUNCHER - CLIQUE CONSENSUS NETWORK
# =============================================================================
# 
# Author: Loïc Barbier
# 
# DESCRIPTION:
# This script provides complete automation for launching a secure poker game
# environment using Hyperledger Besu blockchain with Clique Proof-of-Authority
# consensus mechanism. It orchestrates the entire setup process from network
# creation to player interface deployment.
#
# ARCHITECTURE OVERVIEW:
# - 3-node Besu blockchain network (1 authority, 2 validators)
# - Clique PoA consensus for fast finality and controlled access
# - Smart contract deployment automation (PokerToken, GameManager, etc.)
# - Multi-terminal player interfaces with real-time blockchain interaction
# - TEE/SGX integration for secure card dealing and game state verification
#
# NETWORK TOPOLOGY:
# Node 1 (Authority): RPC 8545, P2P 30303 - Mining & initial authority
# Node 2 (Validator): RPC 8546, P2P 30304 - Participant node
# Node 3 (Validator): RPC 8547, P2P 30305 - Participant node
#
# SECURITY FEATURES:
# - Cryptographic key generation for each validator
# - Proof-of-Authority consensus preventing unauthorized mining
# - Smart contract-based poker logic with on-chain verification
# - Secure token distribution and balance management
#
# PREREQUISITES:
# - Hyperledger Besu blockchain client installed and in PATH
# - Python 3.x with virtual environment (venv/) configured
# - gnome-terminal for multi-terminal player interfaces
# - Required Python packages in requirements.txt
#
# USAGE:
# ./GameStart_Clique.sh
#
# The script will automatically:
# 1. Clean and prepare network environment
# 2. Generate cryptographic keys for all nodes
# 3. Create and configure Clique consensus genesis block
# 4. Launch blockchain nodes in separate terminals
# 5. Deploy smart contracts (PokerToken, GameManager, etc.)
# 6. Configure validators and distribute initial Ether
# 7. Launch player interfaces for game participation
#
# =============================================================================

# Exit immediately on any command failure for robust error handling
set -e

# =============================================================================
# NETWORK CLEANUP AND INITIALIZATION
# =============================================================================
echo "🧹 Cleaning previous Besu network state..."
rm -rf blockchain/besu-network

echo "📦 Creating blockchain network structure (3 nodes)..."
mkdir -p blockchain/besu-network/{node1,node2,node3,genesis,keys}
cd blockchain/besu-network

echo "✅ Network structure created successfully"

# =============================================================================
# CRYPTOGRAPHIC KEY GENERATION
# =============================================================================
# Generate ECDSA key pairs and derive Ethereum addresses for all nodes
echo ""
echo "🔑 Generating cryptographic keys and addresses..."

# Generate keys for all nodes
besu --data-path=node1 public-key export --to=keys/node1.pub
besu --data-path=node1 public-key export-address --to=keys/node1.addr
addr1=$(cat keys/node1.addr | tr -d '\n')

besu --data-path=node2 public-key export --to=keys/node2.pub
besu --data-path=node2 public-key export-address --to=keys/node2.addr
addr2=$(cat keys/node2.addr | tr -d '\n')

besu --data-path=node3 public-key export --to=keys/node3.pub
besu --data-path=node3 public-key export-address --to=keys/node3.addr
addr3=$(cat keys/node3.addr | tr -d '\n')

echo "  Node 1 (Authority): $addr1"
echo "  Node 2 (Validator): $addr2"  
echo "  Node 3 (Validator): $addr3"

# =============================================================================
# CLIQUE CONSENSUS CONFIGURATION
# =============================================================================
# Generate extraData for Clique PoA consensus
# Format: 32 zero bytes + authority addresses + 65 zero bytes for signature
echo ""
echo "🧬 Generating Clique PoA extraData configuration..."
extradata="0x"$(printf '0%.0s' {1..64})${addr1:2}$(printf '0%.0s' {1..130})
echo "  Initial authority: $addr1"

# =============================================================================
# GENESIS BLOCK CREATION
# =============================================================================
echo ""
echo "📄 Creating genesis block configuration..."
cat > genesis/genesis.json <<EOF
{
  "config": {
    "chainId": 1234,
    "clique": {
      "blockperiodseconds": 1,
      "epochlength": 30000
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
    "$addr2": { "balance": "0" }
  }
}
EOF

echo "  Node 1 funded with 300 ETH"

# =============================================================================
# BLOCKCHAIN NETWORK STARTUP  
# =============================================================================
echo ""
echo "🚀 Launching blockchain nodes..."

# Launch Node 1: Authority & Miner (RPC 8545)
gnome-terminal --title="Besu Node 1" -- bash -c "
besu \
  --data-path=node1 \
  --genesis-file=genesis/genesis.json \
  --node-private-key-file=node1/key \
  --rpc-http-enabled \
  --rpc-http-port=8545 \
  --rpc-http-cors-origins='all' \
  --host-allowlist='*' \
  --miner-enabled \
  --miner-coinbase=$addr1 \
  --network-id=1234 \
  --rpc-http-api=CLIQUE,ADMIN,ETH,NET,WEB3 \
  --rpc-http-max-request-content-length=10485760
exec bash"

sleep 6

# Extract bootnode for peer discovery
pubkey=$(cat keys/node1.pub | tr -d '\n')
enode1="${pubkey:2}@127.0.0.1:30303"

# Launch Node 2: Validator (RPC 8546)
gnome-terminal --title="Besu Node 2" -- bash -c "
besu \
  --data-path=node2 \
  --genesis-file=genesis/genesis.json \
  --node-private-key-file=node2/key \
  --rpc-http-enabled \
  --p2p-port=30304 \
  --rpc-http-port=8546 \
  --rpc-http-cors-origins='all' \
  --host-allowlist='*' \
  --network-id=1234 \
  --bootnodes=enode://$enode1 \
  --rpc-http-api=CLIQUE,ADMIN,ETH,NET,WEB3 \
  --rpc-http-max-request-content-length=10485760
exec bash"

# Launch Node 3: Validator (RPC 8547)
gnome-terminal --title="Besu Node 3" -- bash -c "
besu \
  --data-path=node3 \
  --genesis-file=genesis/genesis.json \
  --node-private-key-file=node3/key \
  --rpc-http-enabled \
  --p2p-port=30305 \
  --rpc-http-port=8547 \
  --rpc-http-cors-origins='all' \
  --host-allowlist='*' \
  --network-id=1234 \
  --bootnodes=enode://$enode1 \
  --rpc-http-api=CLIQUE,ADMIN,ETH,NET,WEB3 \
  --rpc-http-max-request-content-length=10485760
exec bash"

sleep 6
cd ../..

# =============================================================================
# PYTHON ENVIRONMENT SETUP
# =============================================================================
echo ""
echo "🐍 Setting up Python environment..."
source venv/bin/activate
pip install -r requirements.txt

if ! pip check; then
  echo "❌ Python dependencies are missing or incompatible."
  deactivate
  exit 1
fi

# =============================================================================
# SMART CONTRACT DEPLOYMENT
# =============================================================================
echo ""
echo "📋 Deploying smart contracts..."
python3 blockchain/deploy_contracts.py

# =============================================================================
# VALIDATOR MANAGEMENT AND ETHER DISTRIBUTION
# =============================================================================
echo ""
echo "➕ Managing validators and distributing Ether..."
python3 blockchain/add_players.py

# =============================================================================
# PLAYER INTERFACE DEPLOYMENT
# =============================================================================
echo ""
echo "🎮 Starting player interfaces..."
for p in 1 2 3; do
  gnome-terminal --title="Player $p" -- bash -c "source venv/bin/activate && python3 app/player_interface.py $p; exec bash"
done

deactivate

echo ""
echo "🎉 ✅ SECURE POKER GAME SETUP COMPLETED! ✅ 🎉"
echo "================================================="
echo ""
echo "🏛️  NETWORK: 3 Besu nodes with Clique PoA consensus"
echo "📋 CONTRACTS: PokerToken, GameManager, and registry deployed"  
echo "🎮 INTERFACES: Player terminals active and ready"
echo "🔒 SECURITY: TEE/SGX integration and cryptographic verification"
echo ""
echo "🚀 Ready to play secure poker with blockchain verification!"