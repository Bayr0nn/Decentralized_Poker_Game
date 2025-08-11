# Decentralized Poker Game with Intel SGX & Ethereum

A secure Texas Hold'em poker implementation combining Intel SGX trusted execution environment with Ethereum blockchain smart contracts for verifiable and fair gameplay without trusted third parties.

[Version française](#version-française) | [English Version](#english-version)

---

# English Version

## 🎯 Project Overview

This project implements a fully decentralized poker game that addresses the fundamental challenge of online poker: **how to ensure fair gameplay without trusting a central authority**. The solution combines:

- **Intel SGX (Software Guard Extensions)** for secure card dealing and shuffling within a trusted execution environment
- **Ethereum Smart Contracts** for transparent game state management, betting, and prize distribution
- **Multi-phase Cryptographic Protocol** ensuring no single player can cheat or predict outcomes
- **Private Blockchain Network** for fast, low-cost transactions during gameplay

## 🏗️ System Architecture

### Core Components

1. **SGX Enclave (`enclave/`)**
   - **Purpose**: Secure card generation, shuffling, and revelation
   - **Security**: Hardware-protected execution prevents tampering
   - **Protocol**: Multi-player cryptographic key exchange and attestation

2. **Smart Contracts (`blockchain/contracts/`)**
   - **PokerToken.sol**: ERC20-like token for betting and chip management
   - **GameManager.sol**: Game orchestration, betting rounds, winner determination
   - **PokerHandEvaluator.sol**: On-chain hand ranking and comparison
   - **ContractRegistry.sol**: Service discovery and contract management

3. **Player Interface (`app/`)**
   - **Purpose**: User interaction with blockchain and SGX enclave
   - **Features**: Join games, place bets, reveal cards, view game state
   - **Integration**: Direct communication with both smart contracts and SGX

4. **Blockchain Infrastructure(`blockchain/besu-network/`)**
   - **Network**: 3-node Hyperledger Besu private network
   - **Consensus**: QBFT (Byzantine Fault Tolerant) or Clique PoA
   - **Performance**: 1-second block time for high speed gaming

## 🔒 Security Model

### Multi-Phase Poker Protocol

**Phase 1: Key Generation & Attestation**
- Each player's SGX enclave generates an RSA-3072 keypair
- SGX creates attestation report proving enclave authenticity
- Public keys and attestations shared with all players

**Phase 2: Cross-Verification & Encryption**
- Each player verifies other players' SGX attestations
- Players encrypt entropy contributions using each other's public keys
- Distributed trust ensures no single point of failure

**Phase 3: Secure Shuffling**
- All encrypted entropy combined to seed deck shuffling
- Fisher-Yates shuffle performed within SGX enclave
- Cards dealt according to Texas Hold'em rules

**Phase 4: Authorized Revelation**
- Community cards revealed only with multi-signature authorization
- All players must sign before flop, turn, and river are revealed
- Smart contracts verify signatures before card disclosure

### Security Guarantees

- **Unpredictable Shuffling**: Hardware RNG + multi-player entropy
- **Tamper-Proof Execution**: Intel SGX hardware protection
- **Transparent Betting**: All transactions recorded on blockchain
- **Verifiable Fairness**: Cryptographic proofs for all game actions

## 🚀 Quick Start

### Prerequisites

```bash
# Intel SGX SDK (Linux)
# Hyperledger Besu
# Python 3.8+ with venv
```

### Installation

1. **Clone Repository**
   ```bash
   git clone <repository-url>
   cd Poker_Games/Decentralisé
   ```

2. **Setup Python Environment**
   ```bash
   python3 -m venv venv
   source venv/bin/activate
   pip install -r requirements.txt
   ```

3. **Compile SGX Enclave**
   ```bash
   cd enclave
   make
   cd ..
   ```

4. **Compile Smart Contracts**
   ```bash
   python3 blockchain/compile_contract.py
   ```

### Launch Game

**For QBFT Network (Byzantine Fault Tolerant):**
```bash
./GameStart.sh
```

**For Clique Network (Proof of Authority):**
```bash
./GameStart_Clique.sh
```

Both scripts will:
1. Initialize a 3-node blockchain network
2. Deploy all smart contracts
3. Launch player interfaces in separate terminals
4. Ready the system for poker gameplay

## 🎮 Gameplay Flow

### Game Initialization
1. **Network Setup**: 3 blockchain nodes start with consensus mechanism
2. **Contract Deployment**: All poker contracts deployed and registered
3. **Player Interfaces**: Each player gets a dedicated terminal interface

### Poker Round Execution
1. **Join Game**: Players call `joinGame()` smart contract function
2. **SGX Phase 1**: Generate keys and attestations within each player's enclave
3. **SGX Phase 2**: Verify all players' attestations and exchange encrypted entropy
4. **SGX Phase 3**: Combine entropy, shuffle deck, deal hole cards
5. **Betting Rounds**: Pre-flop, flop, turn, river betting via smart contracts
6. **Card Revelation**: Community cards revealed with multi-signature authorization
7. **Winner Determination**: Smart contract evaluates hands and distributes prizes

### Player Commands
- `join` - Join the current poker game
- `start` - Begin the poker round (requires all players)
- `bet <amount>` - Place a bet
- `call` - Match the current bet
- `raise <amount>` - Increase the bet
- `fold` - Fold current hand
- `check` - Pass without betting
- `status` - View current game state

## 📁 Project Structure

```
Poker_Games/Decentralisé/
│
├── 🚀 GameStart.sh              # QBFT network launcher
├── 🚀 GameStart_Clique.sh       # Clique PoA network launcher
│
├── 📱 app/
│   └── player_interface.py     # Python player interface with SGX integration
│
├── ⛓️ blockchain/
│   ├── contracts/              # Solidity smart contracts
│   │   ├── ContractRegistry.sol    # Service discovery
│   │   ├── PokerToken.sol          # ERC20-like betting tokens
│   │   ├── PokerHandEvaluator.sol  # Hand ranking logic
│   │   └── GameManager.sol         # Main game orchestration
│   ├── besu-network/           # Hyperledger Besu blockchain network
│   │   ├── keys/                   # Node private keys and addresses
│   │   ├── node1/                  # Node 1 configuration and data
│   │   ├── node2/                  # Node 2 configuration and data
│   │   ├── node3/                  # Node 3 configuration and data
│   │   ├── genesis.json            # Network genesis configuration
│   │   └── *.toml                  # Node configuration files
│   ├── compile_contract.py     # Solidity compilation script
│   ├── deploy_contracts.py     # Contract deployment automation
│   ├── add_players.py          # Network setup and Ether distribution
│   ├── compiled_contracts.json # Compiled contract artifacts
│   └── registry_address.txt    # Contract registry address storage
│
├── 🔐 enclave/
│   ├── Enclave/                # SGX trusted code
│   │   ├── Enclave.cpp             # Main enclave implementation
│   │   ├── Enclave.h               # Header definitions
│   │   ├── Enclave.edl             # SGX interface definition
│   │   └── Enclave.config.xml      # SGX configuration
│   ├── App/                    # Untrusted wrapper
│   │   ├── EnclaveWrapper.c        # C wrapper for Python integration
│   │   └── EnclaveWrapper.so       # Compiled shared library
│   ├── Include/                # Header files
│   ├── Makefile               # SGX compilation configuration
│   ├── enclave.signed.so      # Signed enclave binary
│   └── README.txt             # SGX-specific documentation
│
└── 📝 requirements.txt         # Python dependencies
```

## 🔧 Technical Details

### Blockchain Network Configuration
- **Consensus**: QBFT (n ≥ 3f + 1 fault tolerance) or Clique PoA
- **Block Time**: 1 second for responsive gaming
- **Gas Limit**: Optimized for smart contract interactions
- **Network ID**: 1234 (private network)

### SGX Enclave Specifications
- **Key Size**: RSA-3072 for post-quantum resistance
- **Random Number Generation**: Hardware-based entropy
- **Attestation**: Full remote attestation support
- **Memory Protection**: Hardware-enforced isolation

### Smart Contract Gas Optimization
- **Hand Evaluation**: Optimized lookup tables
- **State Management**: Minimal storage usage
- **Batch Operations**: Combined transactions where possible

## 🛠️ Development

### Adding New Features
1. **Smart Contract Changes**: Modify contracts in `blockchain/contracts/`
2. **SGX Modifications**: Update enclave code in `enclave/Enclave/`
3. **Player Interface**: Enhance Python interface in `app/`

## 🔍 Security Considerations

### Threat Model
- **Malicious Players**: Cannot predict or manipulate card order
- **Network Attacks**: Byzantine fault tolerance with QBFT
- **Code Tampering**: SGX attestation prevents modified enclave execution
- **Replay Attacks**: Nonce-based protection in smart contracts

### Limitations
- **SGX Hardware Requirement**: Players must have SGX-capable processors
- **Network Dependency**: Requires stable network connectivity
- **Scalability**: Currently optimized for up to 10 players

## 📖 Additional Resources

- [Intel SGX Developer Guide](https://www.intel.com/content/www/us/en/developer/tools/software-guard-extensions/linux-overview.html)
- [Hyperledger Besu Documentation](https://besu.hyperledger.org/)
- [Solidity Smart Contract Guide](https://docs.soliditylang.org/)
- [Web3.py Documentation](https://web3py.readthedocs.io/)

## 👤 Author

**Loïc Barbier**  
Master's Thesis Project
Computer Science Engineering

This project represents a comprehensive exploration of decentralized gaming systems, combining cutting-edge technologies like Intel SGX trusted execution environments with blockchain smart contracts to solve real-world challenges in online video games fairness and security.

**Contact:**  
- GitHub: [@Bayr0nn](https://github.com/Bayr0nn)
- Project Repository: [Poker_Games](https://github.com/Bayr0nn/Poker_Games)

**Academic Context:**  
Developed as part of a Master's degree final project, this work demonstrates the practical implementation of advanced cryptographic protocols, blockchain technology, and trusted computing for creating verifiable fair gaming systems.

---

# Version française

## 🎯 Aperçu du Projet

Ce projet implémente un jeu de poker complètement décentralisé qui répond au défi fondamental du poker en ligne : **comment garantir un jeu équitable sans faire confiance à une autorité centrale**. La solution combine :

- **Intel SGX (Software Guard Extensions)** pour la distribution et le mélange sécurisé des cartes dans un environnement d'exécution de confiance
- **Smart Contracts Ethereum** pour la gestion transparente de l'état du jeu, des mises et de la distribution des prix
- **Protocole Cryptographique Multi-phases** garantissant qu'aucun joueur ne peut tricher ou prédire les résultats
- **Réseau Blockchain Privé** pour des transactions rapides et peu coûteuses pendant le jeu

## 🏗️ Architecture du Système

### Composants Principaux

1. **Enclave SGX (`enclave/`)**
   - **Objectif** : Génération, mélange et révélation sécurisés des cartes
   - **Sécurité** : Exécution protégée par le matériel empêchant toute altération
   - **Protocole** : Échange de clés cryptographiques multi-joueurs et attestation

2. **Smart Contracts (`blockchain/contracts/`)**
   - **PokerToken.sol** : Token de type ERC20 pour les mises et la gestion des jetons
   - **GameManager.sol** : Orchestration du jeu, tours de mises, détermination du gagnant
   - **PokerHandEvaluator.sol** : Classement et comparaison des mains on-chain
   - **ContractRegistry.sol** : Découverte de services et gestion des contrats

3. **Interface Joueur (`app/`)**
   - **Objectif** : Interaction utilisateur avec la blockchain et l'enclave SGX
   - **Fonctionnalités** : Rejoindre des parties, placer des mises, révéler des cartes, voir l'état du jeu
   - **Intégration** : Communication directe avec les smart contracts et SGX

4. **Infrastructure Blockchain (`blockchain/besu-network/`)**
   - **Réseau** : Réseau privé Hyperledger Besu à 3 nœuds
   - **Consensus** : QBFT (Tolérant aux Fautes Byzantines) ou Clique PoA
   - **Performance** : Temps de bloc de 1 seconde pour un jeu en temps réel

## 🔒 Modèle de Sécurité

### Protocole Poker Multi-phases

**Phase 1 : Génération de Clés et Attestation**
- L'enclave SGX de chaque joueur génère une paire de clés RSA-3072
- SGX crée un rapport d'attestation prouvant l'authenticité de l'enclave
- Clés publiques et attestations partagées avec tous les joueurs

**Phase 2 : Vérification Croisée et Chiffrement**
- Chaque joueur vérifie les attestations SGX des autres joueurs
- Les joueurs chiffrent leurs contributions d'entropie avec les clés publiques des autres
- La confiance distribuée assure l'absence de point de défaillance unique

**Phase 3 : Mélange Sécurisé**
- Toute l'entropie chiffrée combinée pour initialiser le mélange du deck
- Algorithme de mélange Fisher-Yates exécuté dans l'enclave SGX
- Cartes distribuées selon les règles du Texas Hold'em

**Phase 4 : Révélation Autorisée**
- Cartes communes révélées uniquement avec autorisation multi-signature
- Tous les joueurs doivent signer avant que le flop, turn et river ne soient révélés
- Les smart contracts vérifient les signatures avant divulgation des cartes

### Garanties de Sécurité

- **Mélange Imprévisible** : RNG matériel + entropie multi-joueurs
- **Exécution Inviolable** : Protection matérielle Intel SGX
- **Mises Transparentes** : Toutes les transactions enregistrées sur la blockchain
- **Équité Vérifiable** : Preuves cryptographiques pour toutes les actions de jeu

## 🚀 Démarrage Rapide

### Prérequis

```bash
# Intel SGX SDK (Linux)
# Hyperledger Besu
# Python 3.8+ avec venv
```

### Installation

1. **Cloner le Dépôt**
   ```bash
   git clone <repository-url>
   cd Poker_Games/Decentralisé
   ```

2. **Configuration Environnement Python**
   ```bash
   python3 -m venv venv
   source venv/bin/activate
   pip install -r requirements.txt
   ```

3. **Compiler l'Enclave SGX**
   ```bash
   cd enclave
   make
   cd ..
   ```

4. **Compiler les Smart Contracts**
   ```bash
   python3 blockchain/compile_contract.py
   ```

### Lancement du Jeu

**Pour Réseau QBFT (Tolérant aux Fautes Byzantines) :**
```bash
./GameStart.sh
```

**Pour Réseau Clique (Preuve d'Autorité) :**
```bash
./GameStart_Clique.sh
```

Les deux scripts vont :
1. Initialiser un réseau blockchain à 3 nœuds
2. Déployer tous les smart contracts
3. Lancer les interfaces joueurs dans des terminaux séparés
4. Préparer le système pour le jeu de poker

## 🎮 Flux de Jeu

### Initialisation du Jeu
1. **Configuration Réseau** : 3 nœuds blockchain démarrent avec le mécanisme de consensus
2. **Déploiement Contrats** : Tous les contrats poker déployés et enregistrés
3. **Interfaces Joueurs** : Chaque joueur obtient une interface terminal dédiée

### Exécution Tour de Poker
1. **Rejoindre Jeu** : Les joueurs appellent la fonction smart contract `joinGame()`
2. **SGX Phase 1** : Générer clés et attestations dans l'enclave de chaque joueur
3. **SGX Phase 2** : Vérifier toutes les attestations des joueurs et échanger l'entropie chiffrée
4. **SGX Phase 3** : Combiner l'entropie, mélanger le deck, distribuer les cartes fermées
5. **Tours de Mises** : Mises pré-flop, flop, turn, river via smart contracts
6. **Révélation Cartes** : Cartes communes révélées avec autorisation multi-signature
7. **Détermination Gagnant** : Smart contract évalue les mains et distribue les prix

### Commandes Joueur
- `join` - Rejoindre la partie de poker actuelle
- `start` - Commencer le tour de poker (nécessite tous les joueurs)
- `bet <montant>` - Placer une mise
- `call` - Égaler la mise actuelle
- `raise <montant>` - Augmenter la mise
- `fold` - Se coucher
- `check` - Passer sans miser
- `status` - Voir l'état actuel du jeu

## 📁 Structure du Projet

```
Poker_Games/Decentralisé/
│
├── 🚀 GameStart.sh              # Lanceur réseau QBFT
├── 🚀 GameStart_Clique.sh       # Lanceur réseau Clique PoA
│
├── 📱 app/
│   └── player_interface.py     # Interface Python joueur avec intégration SGX
│
├── ⛓️ blockchain/
│   ├── contracts/              # Smart contracts Solidity
│   │   ├── ContractRegistry.sol    # Découverte de services
│   │   ├── PokerToken.sol          # Tokens de mise type ERC20
│   │   ├── PokerHandEvaluator.sol  # Logique de classement des mains
│   │   └── GameManager.sol         # Orchestration principale du jeu
│   ├── besu-network/           # Réseau blockchain Hyperledger Besu
│   │   ├── keys/                   # Clés privées et adresses des nœuds
│   │   ├── node1/                  # Configuration et données du nœud 1
│   │   ├── node2/                  # Configuration et données du nœud 2
│   │   ├── node3/                  # Configuration et données du nœud 3
│   │   ├── genesis.json            # Configuration genesis du réseau
│   │   └── *.toml                  # Fichiers de configuration des nœuds
│   ├── compile_contract.py     # Script de compilation Solidity
│   ├── deploy_contracts.py     # Automatisation déploiement contrats
│   ├── add_players.py          # Configuration réseau et distribution Ether
│   ├── compiled_contracts.json # Artefacts de contrats compilés
│   └── registry_address.txt    # Stockage adresse registre contrats
│
├── 🔐 enclave/
│   ├── Enclave/                # Code SGX de confiance
│   │   ├── Enclave.cpp             # Implémentation principale enclave
│   │   ├── Enclave.h               # Définitions d'en-tête
│   │   ├── Enclave.edl             # Définition interface SGX
│   │   └── Enclave.config.xml      # Configuration SGX
│   ├── App/                    # Wrapper non-confiance
│   │   ├── EnclaveWrapper.c        # Wrapper C pour intégration Python
│   │   └── EnclaveWrapper.so       # Bibliothèque partagée compilée
│   ├── Include/                # Fichiers d'en-tête
│   ├── Makefile               # Configuration compilation SGX
│   ├── enclave.signed.so      # Binaire enclave signé
│   └── README.txt             # Documentation spécifique SGX
│
└── 📝 requirements.txt         # Dépendances Python
```

## 🔧 Détails Techniques

### Configuration Réseau Blockchain
- **Consensus** : QBFT (tolérance aux fautes n ≥ 3f + 1) ou Clique PoA
- **Temps de Bloc** : 1 seconde pour un jeu réactif
- **Limite Gas** : Optimisée pour les interactions smart contracts
- **ID Réseau** : 1234 (réseau privé)

### Spécifications Enclave SGX
- **Taille Clé** : RSA-3072 pour résistance post-quantique
- **Génération Nombres Aléatoires** : Entropie basée matériel
- **Attestation** : Support attestation distante complète
- **Protection Mémoire** : Isolation renforcée par le matériel

### Optimisation Gas Smart Contracts
- **Évaluation Mains** : Tables de recherche optimisées
- **Gestion État** : Usage stockage minimal
- **Opérations Batch** : Transactions combinées quand possible

## 🛠️ Développement

### Ajout de Nouvelles Fonctionnalités
1. **Modifications Smart Contracts** : Modifier contrats dans `blockchain/contracts/`
2. **Modifications SGX** : Mettre à jour code enclave dans `enclave/Enclave/`
3. **Interface Joueur** : Améliorer interface Python dans `app/`

## 🔍 Considérations de Sécurité

### Modèle de Menace
- **Joueurs Malveillants** : Ne peuvent pas prédire ou manipuler l'ordre des cartes
- **Attaques Réseau** : Tolérance aux fautes byzantines avec QBFT
- **Altération Code** : L'attestation SGX empêche l'exécution d'enclave modifiée
- **Attaques Replay** : Protection basée nonce dans smart contracts

### Limitations
- **Exigence Matériel SGX** : Les joueurs doivent avoir des processeurs compatibles SGX
- **Dépendance Réseau** : Nécessite connectivité réseau stable
- **Scalabilité** : Actuellement optimisé pour jusqu'à 10 joueurs

## 📖 Ressources Additionnelles

- [Guide Développeur Intel SGX](https://www.intel.com/content/www/us/en/developer/tools/software-guard-extensions/linux-overview.html)
- [Documentation Hyperledger Besu](https://besu.hyperledger.org/)
- [Guide Smart Contracts Solidity](https://docs.soliditylang.org/)
- [Documentation Web3.py](https://web3py.readthedocs.io/)

## 👤 Auteur

**Loïc Barbier**  
Projet de Travail de Fin d'Études (TFE)  
Ingénieur Civil en Informatique

Ce projet représente une exploration complète des systèmes de jeux décentralisés, combinant des technologies de pointe comme les environnements d'exécution de confiance Intel SGX avec les smart contracts blockchain pour résoudre les défis du monde réel concernant l'équité et la sécurité des jeux vidéos en ligne.

**Contact :**  
- GitHub : [@Bayr0nn](https://github.com/Bayr0nn)
- Dépôt du Projet : [Poker_Games](https://github.com/Bayr0nn/Poker_Games)

**Contexte Académique :**  
Développé dans le cadre d'un projet de fin d'études de Master, ce travail démontre l'implémentation pratique de protocoles cryptographiques avancés, de la technologie blockchain et de l'informatique de confiance pour créer des systèmes de jeu vérifiablement équitables.

---
