# Prototype Serveur Poker (Node.js + WebSocket)

## 🎯 Project Overview

This project implements a classic Texas Hold'em poker game using a client-server architecture. The server is built with Node.js and WebSocket, providing real-time multiplayer gameplay in a web environment. The goal is to offer a baseline implementation for secure, fair, and scalable online poker, serving as a reference for comparison with decentralized and enclave-based prototypes.

## 🏗️ System Architecture

### Core Components

1. **Poker Server (`server/`)**
   - **Purpose**: Manages game logic, player sessions, card shuffling, and betting rounds
   - **Technology**: Node.js, Express, WebSocket, Crypto
   - **Security**: Server-side card shuffling and hand management

2. **Client Interface (`public/`)**
   - **Purpose**: Web-based user interface for joining games, placing bets, and viewing game state
   - **Features**: Real-time updates, interactive gameplay, responsive design
   - **Integration**: Communicates with server via WebSocket

## 🔒 Security Model

- **Server-Side Card Management**: All card shuffling and dealing are performed on the server to prevent client-side manipulation
- **Session Isolation**: Each player's actions and hand are managed in isolated sessions
- **Basic Input Validation**: Ensures only valid game actions are processed

## 🚀 Quick Start

### Prerequisites

```bash
# Node.js and npm
```

### Installation

1. **Install Dependencies**
   ```bash
   npm install express ws crypto
   ```

2. **Launch Server**
   ```bash
   node server/index.js
   ```

3. **Access the Game**
   Open your browser and navigate to [http://localhost:8080](http://localhost:8080)

## 🎮 Gameplay Flow

1. **Join Game**: Players connect via the web interface
2. **Start Round**: Server shuffles deck and deals cards
3. **Betting Rounds**: Players place bets, call, raise, fold, or check
4. **Card Revelation**: Community cards revealed according to Texas Hold'em rules
5. **Winner Determination**: Server evaluates hands and announces winner

### Player Commands (via UI)
- Join game
- Place bet
- Call
- Raise
- Fold
- Check
- View game status

## 📁 Project Structure

```
Poker_Games/ClientServeur/
│
├── public/
│   └── index.html            # Web client interface
│
├── server/
│   ├── index.js              # Main server entry point
│   ├── deck.js               # Card deck logic
│   ├── game.js               # Game state management
│   ├── gameManager.js        # Game orchestration
│   ├── player.js             # Player session management
│   └── pokerHandEvaluator.js # Hand ranking logic
│
├── package.json              # Node.js dependencies
└── README.md                 # Project documentation
```

## 🔧 Technical Details

- **Server Framework**: Express.js for HTTP, ws for WebSocket
- **Card Shuffling**: Secure randomization using Node.js Crypto
- **Game Logic**: Texas Hold'em rules, betting rounds, hand evaluation
- **Session Management**: Each player tracked via WebSocket connection

## 🛠️ Development

### Adding New Features
1. **Game Logic**: Extend or modify rules in `server/game.js` and `server/pokerHandEvaluator.js`
2. **Client UI**: Enhance user experience in `public/index.html`
3. **Security**: Add advanced validation or anti-cheat mechanisms

## 🔍 Security Considerations

- **Server Trust**: All game integrity relies on the server; clients cannot access or manipulate card data
- **Network Attacks**: Basic protection against malformed requests; for production, consider HTTPS and authentication
- **Limitations**: Does not prevent cheating by server operator; for trustless play, see decentralized/enclave prototypes

## 📖 Additional Resources

- [Node.js Documentation](https://nodejs.org/en/docs/)
- [Express.js Guide](https://expressjs.com/)
- [WebSocket API](https://developer.mozilla.org/en-US/docs/Web/API/WebSockets_API)

## 👤 Author

**Loïc Barbier**  
Master's Thesis Project  
Computer Science Engineering

This project serves as a foundational reference for secure online poker, demonstrating classic client-server architecture and providing a baseline for comparison with advanced decentralized gaming systems.

**Contact:**  
- GitHub: [@Bayr0nn](https://github.com/Bayr0nn)  
- Project Repository: [Poker_Games](https://github.com/Bayr0nn/Poker_Games)

**Academic Context:**  
Developed as part of a Master's degree final project, this work explores practical implementation of multiplayer game logic, secure card management, and real-time web technologies.

---

# Version française

## 🎯 Aperçu du Projet

Ce projet propose une implémentation classique du jeu de poker Texas Hold'em en architecture client-serveur. Le serveur, développé en Node.js avec WebSocket, gère la logique du jeu et permet des parties multijoueurs en temps réel via une interface web. L'objectif est de fournir une référence de base pour un poker en ligne sécurisé, équitable et évolutif, servant de point de comparaison avec les prototypes décentralisés et basés sur enclave.

## 🏗️ Architecture du Système

### Composants Principaux

1. **Serveur Poker (`server/`)**
   - **Objectif** : Gestion de la logique du jeu, des sessions joueurs, du mélange des cartes et des tours de mise
   - **Technologies** : Node.js, Express, WebSocket, Crypto
   - **Sécurité** : Mélange et distribution des cartes côté serveur

2. **Interface Client (`public/`)**
   - **Objectif** : Interface web pour rejoindre une partie, miser et visualiser l'état du jeu
   - **Fonctionnalités** : Mises à jour en temps réel, gameplay interactif, design réactif
   - **Intégration** : Communication avec le serveur via WebSocket

## 🔒 Modèle de Sécurité

- **Gestion des Cartes côté Serveur** : Toutes les opérations de mélange et de distribution sont réalisées côté serveur pour éviter toute manipulation côté client
- **Isolation des Sessions** : Les actions et mains de chaque joueur sont gérées dans des sessions isolées
- **Validation des Entrées** : Seules les actions de jeu valides sont acceptées

## 🚀 Démarrage Rapide

### Prérequis

```bash
# Node.js et npm
```

### Installation

1. **Installer les dépendances**
   ```bash
   npm install express ws crypto
   ```

2. **Lancer le serveur**
   ```bash
   node server/index.js
   ```

3. **Accéder au jeu**
   Ouvrez votre navigateur à l'adresse [http://localhost:3000](http://localhost:3000)

## 🎮 Déroulement d'une Partie

1. **Rejoindre la Partie** : Les joueurs se connectent via l'interface web
2. **Démarrer le Tour** : Le serveur mélange le paquet et distribue les cartes
3. **Tours de Mise** : Les joueurs misent, suivent, relancent, se couchent ou passent
4. **Révélation des Cartes** : Les cartes communes sont révélées selon les règles du Texas Hold'em
5. **Détermination du Gagnant** : Le serveur évalue les mains et annonce le vainqueur

### Commandes Joueur (via l'interface)
- Rejoindre la partie
- Miser
- Suivre
- Relancer
- Se coucher
- Passer
- Voir l'état du jeu

## 📁 Structure du Projet

```
Poker_Games/ClientServeur/
│
├── public/
│   └── index.html            # Interface web client
│
├── server/
│   ├── index.js              # Point d'entrée du serveur
│   ├── deck.js               # Logique du paquet de cartes
│   ├── game.js               # Gestion de l'état du jeu
│   ├── gameManager.js        # Orchestration des parties
│   ├── player.js             # Gestion des sessions joueurs
│   └── pokerHandEvaluator.js # Évaluation des mains
│
├── package.json              # Dépendances Node.js
└── README.md                 # Documentation du projet
```

## 🔧 Détails Techniques

- **Framework Serveur** : Express.js pour HTTP, ws pour WebSocket
- **Mélange des Cartes** : Randomisation sécurisée via Node.js Crypto
- **Logique de Jeu** : Règles Texas Hold'em, tours de mise, évaluation des mains
- **Gestion des Sessions** : Suivi de chaque joueur via WebSocket

## 🛠️ Développement

### Ajouter des Fonctionnalités
1. **Logique de Jeu** : Étendre ou modifier les règles dans `server/game.js` et `server/pokerHandEvaluator.js`
2. **Interface Client** : Améliorer l'expérience utilisateur dans `public/index.html`
3. **Sécurité** : Ajouter des validations avancées ou des mécanismes anti-triche

## 🔍 Considérations de Sécurité

- **Confiance Serveur** : L'intégrité du jeu repose sur le serveur ; les clients n'ont pas accès aux données des cartes
- **Attaques Réseau** : Protection basique contre les requêtes malformées ; pour la production, envisager HTTPS et authentification
- **Limitations** : Ne protège pas contre la triche du côté opérateur serveur ; pour un jeu sans confiance, voir les prototypes décentralisés/enclave

## 📖 Ressources Additionnelles

- [Documentation Node.js](https://nodejs.org/en/docs/)
- [Guide Express.js](https://expressjs.com/)
- [API WebSocket](https://developer.mozilla.org/fr/docs/Web/API/WebSockets_API)

## 👤 Auteur

**Loïc Barbier**  
Projet de Travail de Fin d'Études (TFE)  
Ingénieur Civil en Informatique

Ce projet sert de référence pour le poker en ligne sécurisé, illustrant l'architecture classique client-serveur et fournissant une base de comparaison avec les systèmes de jeu décentralisés avancés.

**Contact :**  
- GitHub : [@Bayr0nn](https://github.com/Bayr0nn)  
- Dépôt du Projet : [Poker_Games](https://github.com/Bayr0nn/Poker_Games)

**Contexte Académique :**  
Développé dans le cadre d'un projet de fin d'études de Master, ce travail explore l'implémentation pratique de la logique multijoueur, la gestion sécurisée des cartes et les technologies web temps réel.
