// SPDX-License-Identifier: MIT
pragma solidity ^0.8.9;

contract PokerGames {
    // État de la table
    enum TableState {
        Inactive,
        Active,
        Showdown
    }

    // Structure pour représenter une carte
    struct Card {
        uint8 id; // Identifiant unique de la carte (0-51)
        bytes32 commitment; // Engagement (hash) pour l'enrobage
    }

    // Structure pour représenter un joueur
    struct Player {
        address playerAddress; // Adresse Ethereum du joueur
        uint256 chips; // Jetons du joueur
        bool hasCommitted; // Indique si le joueur a soumis ses engagements
        bool hasRevealed; // Indique si le joueur a révélé ses engagements
        uint8[2] pocketCards; // Identifiants des cartes privées
    }

    // Structure pour représenter une table
    struct Table {
        TableState state; // État actuel de la table
        uint256 pot; // Montant total du pot
        uint256 currentPlayerIndex; // Index du joueur actuel
        address[] players; // Liste des joueurs
        mapping(address => Player) playerData; // Données des joueurs
        Card[] deck; // Paquet de cartes
        uint8[] communityCards; // Cartes communes (flop, turn, river)
    }

    // Mapping pour stocker toutes les tables
    mapping(uint256 => Table) public tables;
    uint256 public totalTables; // Nombre total de tables créées

    // Événements
    event TableCreated(uint256 tableId);
    event PlayerJoined(uint256 tableId, address player);
    event CommitmentSubmitted(uint256 tableId, address player, bytes32[] commitments);
    event CardsDealt(uint256 tableId, address player, uint8[2] pocketCards);
    event CommunityCardsRevealed(uint256 tableId, uint8[] communityCards);
    event Showdown(uint256 tableId);

    // Modificateur pour vérifier que la table est active
    modifier onlyActiveTable(uint256 tableId) {
        require(tables[tableId].state == TableState.Active, "Table is not active");
        _;
    }

    // Fonction pour créer une nouvelle table
    function createTable() external {
        Table storage table = tables[totalTables];
        table.state = TableState.Inactive;
        table.pot = 0;
        table.currentPlayerIndex = 0;

        // Initialiser le paquet de cartes
        for (uint8 i = 0; i < 52; i++) {
            table.deck.push(Card({id: i, commitment: bytes32(0)}));
        }

        emit TableCreated(totalTables);
        totalTables++;
    }

    // Fonction pour rejoindre une table
    function joinTable(uint256 tableId, uint256 chips) external {
        Table storage table = tables[tableId];
        require(table.state == TableState.Inactive, "Table is already active");
        require(table.playerData[msg.sender].playerAddress == address(0), "Player already joined");

        table.players.push(msg.sender);
        table.playerData[msg.sender] = Player({
            playerAddress: msg.sender,
            chips: chips,
            hasCommitted: false,
            hasRevealed: false,
            pocketCards: [0, 0]
        });

        emit PlayerJoined(tableId, msg.sender);
    }

    // Fonction pour soumettre les engagements (commitments) pour l'enrobage des cartes
    function submitCommitments(uint256 tableId, bytes32[] memory commitments) external onlyActiveTable(tableId) {
        Table storage table = tables[tableId];
        Player storage player = table.playerData[msg.sender];
        require(!player.hasCommitted, "Commitments already submitted");
        require(commitments.length == 52, "Must submit commitments for all cards");

        // Associer les engagements aux cartes
        for (uint8 i = 0; i < 52; i++) {
            table.deck[i].commitment = commitments[i];
        }

        player.hasCommitted = true;
        emit CommitmentSubmitted(tableId, msg.sender, commitments);
    }

    // Fonction pour démarrer la partie
    function startGame(uint256 tableId) external {
        Table storage table = tables[tableId];
        require(table.state == TableState.Inactive, "Table is already active");
        require(table.players.length >= 2, "Not enough players to start the game");

        table.state = TableState.Active;

        // Mélanger le paquet (simplifié pour Solidity)
        for (uint256 i = 0; i < table.deck.length; i++) {
            uint256 randomIndex = uint256(keccak256(abi.encodePacked(block.timestamp, i))) % table.deck.length;
            Card memory temp = table.deck[i];
            table.deck[i] = table.deck[randomIndex];
            table.deck[randomIndex] = temp;
        }
    }

    // Fonction pour distribuer les cartes privées (pocket cards)
    function dealPocketCards(uint256 tableId) external onlyActiveTable(tableId) {
        Table storage table = tables[tableId];
        require(table.players.length * 2 <= table.deck.length, "Not enough cards to deal");

        for (uint256 i = 0; i < table.players.length; i++) {
            address playerAddress = table.players[i];
            Player storage player = table.playerData[playerAddress];

            // Attribuer deux cartes au joueur
            player.pocketCards[0] = table.deck[i * 2].id;
            player.pocketCards[1] = table.deck[i * 2 + 1].id;

            emit CardsDealt(tableId, playerAddress, player.pocketCards);
        }
    }

    // Fonction pour révéler les cartes communes (flop, turn, river)
    function revealCommunityCards(uint256 tableId, uint8 numCards) external onlyActiveTable(tableId) {
        Table storage table = tables[tableId];
        require(numCards + table.communityCards.length <= 5, "Cannot reveal more than 5 community cards");

        for (uint8 i = 0; i < numCards; i++) {
            uint8 cardId = table.deck[table.communityCards.length + i].id;
            table.communityCards.push(cardId);
        }

        emit CommunityCardsRevealed(tableId, table.communityCards);
    }

    // Fonction pour gérer la fin de la partie (showdown)
    function showdown(uint256 tableId) external onlyActiveTable(tableId) {
        Table storage table = tables[tableId];
        table.state = TableState.Showdown;

        emit Showdown(tableId);
    }
}