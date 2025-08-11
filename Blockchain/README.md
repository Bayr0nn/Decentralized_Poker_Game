# Blockchain Poker Prototype

## 🎯 Project Overview

This folder contains the second prototype for secure online poker, designed to use only blockchain technology for game logic, card management, and player interactions. The goal was to create a fully decentralized Texas Hold'em poker game without relying on any centralized server. However, the project was abandoned due to fundamental limitations: it proved extremely difficult to securely shuffle and distribute cards using only blockchain mechanisms, without introducing a trusted third party or off-chain server.

## 🏗️ System Architecture

- **Smart Contracts**: Intended to manage game state, betting, and winner determination on-chain.
- **Card Distribution**: The main challenge was to implement secure, fair shuffling and private card dealing without a central authority. Existing blockchain solutions could not guarantee secrecy or fairness for hidden information like player hands.
- **No Off-Chain Server**: The prototype aimed to avoid any external server for card management, but this led to unsolved security and privacy issues.

## ❌ Project Status & Limitations

- **Abandoned**: The prototype was not completed due to the impossibility of secure card shuffling and distribution using only blockchain.
- **Key Limitation**: Blockchain is transparent by design; all data stored on-chain is visible to all participants, making it unsuitable for games requiring hidden information (e.g., poker hands).
- **Need for Trusted Component**: Without a server or trusted execution environment, it is not possible to prevent cheating or guarantee fairness in card distribution.

## 📖 Further Reading
- For a working decentralized poker solution, see the next prototype combining blockchain with secure enclaves (Intel SGX).
- [Solidity Documentation](https://docs.soliditylang.org/)
- [Ethereum Smart Contracts](https://ethereum.org/en/developers/docs/smart-contracts/)

## 👤 Author

**Loïc Barbier**
Master's Thesis Project
Computer Science Engineering

---

# Prototype Poker Blockchain

## 🎯 Aperçu du Projet

Ce dossier contient le deuxième prototype de poker en ligne sécurisé, conçu pour utiliser uniquement la technologie blockchain pour la logique du jeu, la gestion des cartes et les interactions entre joueurs. L'objectif était de créer un jeu de poker Texas Hold'em entièrement décentralisé, sans serveur centralisé. Cependant, le projet a été abandonné en raison de limitations fondamentales : il s'est avéré extrêmement difficile de mélanger et distribuer les cartes de manière sécurisée en utilisant uniquement la blockchain, sans introduire un tiers de confiance ou un serveur hors-chaîne.

## 🏗️ Architecture du Système

- **Smart Contracts** : Devaient gérer l'état du jeu, les mises et la détermination du gagnant directement sur la blockchain.
- **Distribution des Cartes** : Le principal défi était d'implémenter un mélange sécurisé et une distribution privée des cartes sans autorité centrale. Les solutions blockchain existantes ne garantissent ni la confidentialité ni l'équité pour les informations cachées comme les mains des joueurs.
- **Aucun Serveur Hors-Chaîne** : Le prototype visait à éviter tout serveur externe pour la gestion des cartes, mais cela a mené à des problèmes de sécurité et de confidentialité non résolus.

## ❌ Statut & Limitations du Projet

- **Abandonné** : Le prototype n'a pas été finalisé en raison de l'impossibilité de mélanger et distribuer les cartes de façon sécurisée en utilisant uniquement la blockchain.
- **Limitation Principale** : La blockchain est transparente par nature ; toutes les données stockées sur la chaîne sont visibles par tous les participants, ce qui la rend inadaptée aux jeux nécessitant des informations cachées (ex : mains de poker).
- **Besoin d'un Composant de Confiance** : Sans serveur ou environnement d'exécution sécurisé, il n'est pas possible d'empêcher la triche ou de garantir l'équité dans la distribution des cartes.

## 📖 Pour Aller Plus Loin
- Pour une solution décentralisée fonctionnelle, voir le prototype suivant combinant blockchain et enclaves sécurisées (Intel SGX).
- [Documentation Solidity](https://docs.soliditylang.org/)
- [Smart Contracts Ethereum](https://ethereum.org/fr/developers/docs/smart-contracts/)

## 👤 Auteur

**Loïc Barbier**
Projet de Travail de Fin d'Études (TFE)
Ingénieur Civil en Informatique
