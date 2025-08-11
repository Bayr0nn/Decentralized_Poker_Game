// SPDX-License-Identifier: MIT
pragma solidity ^0.8.19;

import "./PokerToken.sol";
import "./PokerHandEvaluator.sol";

/**
 * @title GameManager
 * @dev Main contract managing poker game lifecycle and player interactions
 * @notice This contract orchestrates complete poker games with cryptographic security,
 *         handling game phases, betting rounds, secure card distribution,
 *         and integration with trusted execution environment (TEE) for fairness
 * @author Loïc Barbier
 */
contract GameManager {
    // ========== CONSTANTS & IMMUTABLE ==========
    uint8 public constant MIN_PLAYERS = 2;
    uint8 public constant MAX_PLAYERS = 10;
    PokerToken public immutable token;
    PokerHandEvaluator public immutable evaluator;

    // ========== ENUMS ==========
    /**
     * @dev Game phases representing the poker game lifecycle
     *      Each phase requires specific actions from players before progression
     */
    enum GamePhase { Waiting, KeyGeneration, Encryption, DeckShuffle, Preflop, Flop, Turn, River, Showdown }
    
    /**
     * @dev Available player actions during betting rounds
     */
    enum Action { None, Fold, Check, Call, Raise, Bet }

    // ========== STATE VARIABLES ==========
    address[] public players;
    GamePhase public currentPhase = GamePhase.Waiting;
    uint public pot;
    uint public currentBet;
    uint public dealerIndex;
    uint public currentPlayerIndex;
    uint public playersInHand;

    // ========== STRUCTS ==========
    /**
     * @dev Player state structure containing game status and cryptographic data
     *      Tracks both poker game state and TEE interaction requirements
     */
    struct Player {
        bool joined;
        bool folded;
        bool keyGenerated;
        bool encryptionDone;
        bool shuffleDone;
        bool actedThisRound;
    
        uint chips;
        uint currentBet;
        
        bytes publicKey;
        bytes attestation;
        bytes32 pubkeyHash;
        bytes ciphertexts;
        bytes validationSignature;
        bytes32[] hash2List;
    }

    /**
     * @dev Structure for revealed player hands during showdown
     */
    struct RevealedHand {
        uint8[2] cards;
        bytes32[2] handHashes;
        bool revealed;
    }

    // ========== MAPPINGS ==========
    mapping(address => Player) public playerData;
    mapping(address => bool) public hasStarted;
    mapping(address => RevealedHand) public revealedHands;
    mapping(GamePhase => mapping(address => bytes)) public readySignatures;
    mapping(GamePhase => mapping(address => bytes)) public revealedCards;
    mapping(GamePhase => bool) public phaseCardsRevealed;

    // ========== EVENTS ==========
    /**
     * @dev Emitted when the game transitions to a new phase
     * @param newPhase The new game phase
     */
    event PhaseChanged(GamePhase newPhase);
    
    // Game Events
    /**
     * @dev Emitted when a player reveals their hand with verification hashes
     * @param player Address of the player revealing cards
     * @param cards The two hole cards
     * @param handHashes Cryptographic hashes for card verification
     */
    event HandRevealedWithHashes(address player, uint8[2] cards, bytes32[2] handHashes);
    
    /**
     * @dev Emitted when a winner is declared and pot is distributed
     * @param winner Address of the winning player
     * @param amount Amount of chips won
     */
    event WinnerDeclared(address winner, uint256 amount);
    
    /**
     * @dev Debug event for hand evaluation details
     */
    event DebugHand(address player, uint8[7] allCards, uint8 rank, uint8[5] bestCards);
    
    /**
     * @dev Debug event for hand comparison details
     */
    event DebugComparison(address player1, address player2, uint8 rank1, uint8 rank2, uint8[5] cards1, uint8[5] cards2, int8 result);

    // ========== CONSTRUCTOR ==========
    /**
     * @dev Initialize the game manager with token contract
     * @param tokenAddress Address of the PokerToken contract for chip management
     */
    constructor(address tokenAddress) {
        token = PokerToken(tokenAddress);
        evaluator = new PokerHandEvaluator();
    }

    // ========== MODIFIERS ==========
    /**
     * @dev Ensures only registered players can call the function
     */
    modifier onlyPlayer() {
        require(playerData[msg.sender].joined, "Player not in game");
        _;
    }

    /**
     * @dev Ensures only the current active player can perform betting actions
     */
    modifier onlyCurrentPlayer() {
        require(players[currentPlayerIndex] == msg.sender, "Not your turn");
        _;
    }

    /**
     * @dev Ensures the game is in the specified phase before allowing function execution
     * @param phase Required game phase for the function to execute
     */
    modifier inPhase(GamePhase phase) {
        require(currentPhase == phase, "Wrong phase");
        _;
    }

    // ========== GAME SETUP ==========
    /**
     * @dev Creates a new poker game with the caller as the first player
     *      Initializes the game state and adds the creator to the player list
     * @notice Only one game can exist at a time per contract instance
     */
    function createGame() external {
        require(players.length == 0, "Game already created");
        _addPlayer(msg.sender);
    }

    /**
     * @dev Allows a player to join an existing game
     *      Validates game capacity and prevents duplicate joins
     * @notice Game must exist and have available slots (< MAX_PLAYERS)
     */
    function joinGame() external {
        require(players.length > 0 && players.length < MAX_PLAYERS, "Cannot join");
        require(!playerData[msg.sender].joined, "Already joined");
        _addPlayer(msg.sender);
    }

    /**
     * @dev Internal function to add a player to the game
     * @param player Address of the player to add
     */
    function _addPlayer(address player) private {
        playerData[player].joined = true;
        players.push(player);
    }

    /**
     * @dev Signals player readiness to start the game
     *      Game begins when all players have called this function
     * @notice Requires minimum number of players before game can start
     */
    function startGame() external onlyPlayer {
        require(players.length >= MIN_PLAYERS, "Need more players");
        require(!hasStarted[msg.sender], "Already started");
        
        hasStarted[msg.sender] = true;
        
        if (_allPlayersStarted()) {
            currentPhase = GamePhase.KeyGeneration;
            emit PhaseChanged(currentPhase);
        }
    }

    /**
     * @dev Allows players to add chips to their game balance
     *      Transfers tokens from player to contract for in-game use
     * @param amount Number of tokens to add as chips
     * @notice Requires prior token approval for the transfer
     */
    function addChips(uint amount) external onlyPlayer {
        require(token.transferFrom(msg.sender, address(this), amount), "Transfer failed");
        playerData[msg.sender].chips = amount;
    }

    // ========== SGX PHASES ==========
    /**
     * @dev Submit public key and attestation for TEE-based key generation phase
     *      Each player must provide cryptographic proof of secure key generation
     * @param publicKey Player's public key generated in trusted environment
     * @param attestation TEE attestation proving secure key generation
     * @param pubkeyHash Hash of the public key for verification
     * @notice Progresses to Encryption phase when all players submit keys
     */
    function postPublicKeyAndAttestation(bytes calldata publicKey, bytes calldata attestation, bytes32 pubkeyHash) 
        external onlyPlayer inPhase(GamePhase.KeyGeneration) {
        
        Player storage player = playerData[msg.sender];
        require(!player.keyGenerated, "Already generated");
        
        player.publicKey = publicKey;
        player.attestation = attestation;
        player.pubkeyHash = pubkeyHash;
        player.keyGenerated = true;
        
        if (_allKeysGenerated()) {
            currentPhase = GamePhase.Encryption;
            emit PhaseChanged(currentPhase);
        }
    }

    /**
     * @dev Submit encrypted card data and validation signature
     *      Players encrypt their portion of the deck using TEE-generated keys
     * @param ciphertexts Encrypted card data from trusted environment
     * @param validationSignature Cryptographic signature validating the encryption
     * @notice Progresses to DeckShuffle phase when all players complete encryption
     */
    function postCiphertextsAndValidation(bytes calldata ciphertexts, bytes calldata validationSignature) 
        external onlyPlayer inPhase(GamePhase.Encryption) {
        
        Player storage player = playerData[msg.sender];
        require(!player.encryptionDone, "Already done");
        
        player.ciphertexts = ciphertexts;
        player.validationSignature = validationSignature;
        player.encryptionDone = true;
        
        if (_allEncryptionsDone()) {
            currentPhase = GamePhase.DeckShuffle;
            emit PhaseChanged(currentPhase);
        }
    }

    /**
     * @dev Submit hash list for deck shuffle verification
     *      Ensures all players receive the same shuffled deck order
     * @param hash2List Array of hashes representing the shuffled card order
     * @notice Initializes betting when all players submit consistent hash lists
     */
    function postHash2List(bytes32[] calldata hash2List) 
        external onlyPlayer inPhase(GamePhase.DeckShuffle) {
        
        Player storage player = playerData[msg.sender];
        require(!player.shuffleDone && hash2List.length > 0, "Invalid shuffle");
        
        player.hash2List = hash2List;
        player.shuffleDone = true;
        
        if (_allShufflesDone()) {
            bool consistent = _verifyHash2ListsConsistency();
            require(consistent, "Hash2Lists inconsistent");
            _initializeBetting();
        }
    }

    // ========== BETTING ACTIONS ==========
    /**
     * @dev Place a bet or raise the current bet
     *      Updates pot, player chips, and current bet amount
     * @param amount Amount to bet (must be >= current bet)
     * @notice Resets other players' action status if this is a raise
     */
    function bet(uint amount) external onlyPlayer onlyCurrentPlayer {
        require(_isBettingPhase(), "Not betting phase");
        require(!playerData[msg.sender].folded, "Folded");
        require(amount >= currentBet, "Bet too low");
        
        _processBet(amount);
        _nextPlayerOrPhase();
    }

    /**
     * @dev Call the current bet amount
     *      Matches the current bet to stay in the hand
     * @notice Requires sufficient chips to match the current bet
     */
    function call() external onlyPlayer onlyCurrentPlayer {
        require(_isBettingPhase(), "Not betting phase");
        require(!playerData[msg.sender].folded, "Folded");
        
        uint toCall = currentBet - playerData[msg.sender].currentBet;
        require(playerData[msg.sender].chips >= toCall, "Not enough chips");
        
        _processBet(currentBet);
        _nextPlayerOrPhase();
    }

    /**
     * @dev Check when no bet is required
     *      Passes action to next player without betting
     * @notice Only allowed when player's current bet equals the table bet
     */
    function check() external onlyPlayer onlyCurrentPlayer {
        require(currentBet == playerData[msg.sender].currentBet, "Must call or raise");
        
        playerData[msg.sender].actedThisRound = true;
        _nextPlayerOrPhase();
    }

    /**
     * @dev Fold hand and exit the current game round
     *      Player forfeits their chance to win the current pot
     * @notice Reduces the number of active players in the hand
     */
    function fold() external onlyPlayer onlyCurrentPlayer {
        playerData[msg.sender].folded = true;
        playersInHand--;
        _nextPlayerOrPhase();
    }

    // ========== CARD REVELATION ==========
    /**
     * @dev Submit cryptographic signature indicating readiness for card reveal
     *      Coordination mechanism ensuring all players are ready for community cards
     * @param phase Game phase for which the signature is submitted (Flop, Turn, or River)
     * @param signature Cryptographic signature proving readiness
     * @notice Required before community cards can be revealed
     */
    function postReadySignature(GamePhase phase, bytes calldata signature) external onlyPlayer {
        require(_isRevealPhase(phase) && currentPhase == phase, "Invalid phase");
        require(readySignatures[phase][msg.sender].length == 0, "Already posted");
        
        readySignatures[phase][msg.sender] = signature;
    }

    /**
     * @dev Submit revealed community card data
     *      Provides decrypted card information for community cards (flop, turn, river)
     * @param card Decrypted card data from trusted environment
     * @notice Validates card consistency across all players before acceptance
     */
    function postRevealedCard(bytes calldata card) external onlyPlayer {
        require(_isRevealPhase(currentPhase), "Not reveal phase");
        require(_allReadySignaturesCollected(currentPhase), "Missing signatures");
        
        _validateRevealedCard(card);
        revealedCards[currentPhase][msg.sender] = card;
        
        // Check if all cards are posted
        if (_allCardsPosted(currentPhase)) {
            phaseCardsRevealed[currentPhase] = true;
        }
    }

    /**
     * @dev Reveal player's hole cards with cryptographic verification
     *      Final step where players show their private cards for hand evaluation
     * @param cards Array of two hole cards (card numbers 1-52)
     * @param handHashes Cryptographic hashes proving card authenticity
     * @notice Triggers winner determination when all active players reveal
     */
    function revealHandWithHashes(uint8[2] memory cards, bytes32[2] memory handHashes) 
        external onlyPlayer inPhase(GamePhase.Showdown) {
        
        require(!playerData[msg.sender].folded && !revealedHands[msg.sender].revealed, "Invalid reveal");
        require(_verifyPlayerHandHashes(cards, handHashes), "Invalid hashes");
        
        revealedHands[msg.sender] = RevealedHand(cards, handHashes, true);
        emit HandRevealedWithHashes(msg.sender, cards, handHashes);
        
        if (_allHandsRevealed()) {
            _determineWinner();
        }
    }

    // ========== INTERNAL FUNCTIONS ==========
    /**
     * @dev Process a betting action by updating player and game state
     *      Handles chip deduction, pot updates, and betting round management
     * @param amount Total bet amount from the player
     * @notice Resets other players' actions if this represents a raise
     */
    function _processBet(uint amount) private {
        Player storage player = playerData[msg.sender];
        uint extraAmount = amount - player.currentBet;
        
        player.chips -= extraAmount;
        player.currentBet = amount;
        player.actedThisRound = true;
        pot += extraAmount;
        
        // FIXED: Reset actions if this is a bet or raise
        if (amount > 0 && (currentBet == 0 || amount > currentBet)) {
            currentBet = amount;
            _resetOtherPlayersActions();
        }
    }

    /**
     * @dev Advance to next player or next game phase
     *      Manages turn rotation and phase transitions during betting rounds
     * @notice Automatically progresses to showdown if only one player remains
     */
    function _nextPlayerOrPhase() private {
        if (playersInHand == 1) {
            currentPhase = GamePhase.Showdown;
            emit PhaseChanged(currentPhase);
            return;
        }
        
        currentPlayerIndex = _findNextActivePlayer();
        
        if (_allPlayersActed()) {
            _advancePhase();
        }
    }

    /**
     * @dev Progress the game to the next betting phase
     *      Transitions through Preflop → Flop → Turn → River → Showdown
     * @notice Resets betting state and player actions for new phase
     */
    function _advancePhase() private {
        _resetPlayerStates();
        currentBet = 0;
        currentPlayerIndex = 0;
        
        if (currentPhase == GamePhase.Preflop) {
            currentPhase = GamePhase.Flop;
        } else if (currentPhase == GamePhase.Flop) {
            currentPhase = GamePhase.Turn;
        } else if (currentPhase == GamePhase.Turn) {
            currentPhase = GamePhase.River;
        } else if (currentPhase == GamePhase.River) {
            currentPhase = GamePhase.Showdown;
        }
        
        emit PhaseChanged(currentPhase);
    }

    /**
     * @dev Determine the winner(s) and distribute the pot
     *      Evaluates all revealed hands, compares them, and transfers winnings
     * @notice Handles ties by splitting the pot equally among winners
     *         Refunds remaining chips and resets game state
     */
    function _determineWinner() private {
        address[] memory activePlayers = _getActivePlayers();
        PokerHandEvaluator.Hand[] memory hands = new PokerHandEvaluator.Hand[](activePlayers.length);
        
        // Evaluate all player hands using 7-card poker logic
        for (uint i = 0; i < activePlayers.length; i++) {
            uint8[7] memory allCards = _getPlayerCards(activePlayers[i]);
            hands[i] = evaluator.evaluateHand(allCards);
            hands[i].player = activePlayers[i];
            
            emit DebugHand(activePlayers[i], allCards, hands[i].rank, hands[i].cards);
        }
        
        // Identify all winners (handles ties)
        address[] memory winners = _findWinners(hands);
        
        // Distribute pot among winners
        uint winnerShare = pot / winners.length;
        for (uint i = 0; i < winners.length; i++) {
            uint amount = winnerShare;
            if (i == 0) amount += pot % winners.length; // First winner gets remainder
            
            require(token.transfer(winners[i], amount), "Transfer failed");
            emit WinnerDeclared(winners[i], amount);
        }
        
        // Refund remaining player chips and reset game
        _refundChips();
        
        pot = 0;
        currentPhase = GamePhase.Waiting;
        emit PhaseChanged(currentPhase);
    }

    // ========== VIEW FUNCTIONS ==========
    /**
     * @dev Get the list of all players in the game
     * @return Array of player addresses in join order
     */
    function getPlayers() external view returns (address[] memory) {
        return players;
    }

    /**
     * @dev Get the current chip balance for a specific player
     * @param player Address of the player to query
     * @return Current chip balance
     */
    function getPlayerChips(address player) external view returns (uint) {
        return playerData[player].chips;
    }

    /**
     * @dev Get the current bet amount for a specific player in this round
     * @param player Address of the player to query
     * @return Current bet amount for this betting round
     */
    function getPlayerCurrentBet(address player) external view returns (uint) {
        return playerData[player].currentBet;
    }

    /**
     * @dev Check if the game can continue after card revelation phase
     * @return True if not in reveal phase or all cards have been revealed
     */
    function canContinueAfterReveal() external view returns (bool) {
        return !_isRevealPhase(currentPhase) || phaseCardsRevealed[currentPhase];
    }

    /**
     * @dev Check if all ready signatures have been collected for a phase
     * @param phase Game phase to check (Flop, Turn, or River)
     * @return True if all active players have submitted ready signatures
     */
    function areAllReadySignaturesCollected(GamePhase phase) external view returns (bool) {
        return _allReadySignaturesCollected(phase);
    }

    /**
     * @dev Get all ready signatures for a specific phase
     * @param phase Game phase to query
     * @return Array of ready signatures from all players
     */
    function getAllReadySignatures(GamePhase phase) external view returns (bytes[] memory) {
        bytes[] memory signatures = new bytes[](players.length);
        for (uint i = 0; i < players.length; i++) {
            signatures[i] = readySignatures[phase][players[i]];
        }
        return signatures;
    }

    /**
     * @dev Verify consistency of hash2Lists across all players
     * @return True if all players have submitted identical hash2Lists
     */
    function checkHash2ListsConsistency() external view returns (bool) {
        return _verifyHash2ListsConsistency();
    }

    // SGX Helper Functions
    /**
     * @dev Check if all players have generated their keys in TEE
     * @return True if all players completed key generation phase
     */
    function areAllKeysGenerated() external view returns (bool) {
        return _allKeysGenerated();
    }

    /**
     * @dev Check if all players have completed encryption phase
     * @return True if all players submitted their encrypted data
     */
    function areAllEncryptionsDone() external view returns (bool) {
        return _allEncryptionsDone();
    }

    /**
     * @dev Check if all players have completed deck shuffling
     * @return True if all players submitted their hash2Lists
     */
    function areAllShufflesDone() external view returns (bool) {
        return _allShufflesDone();
    }

    /**
     * @dev Get encrypted data from all players for a specific player
     *      Used by TEE to decrypt cards using all players' contributions
     * @param player Address of the requesting player
     * @return Array of encrypted data from all players
     */
    function getAllCiphertextsForPlayer(address player) external view returns (bytes[] memory) {
        require(playerData[player].joined, "Player not joined");
        bytes[] memory result = new bytes[](players.length);
        for (uint i = 0; i < players.length; i++) {
            result[i] = playerData[players[i]].ciphertexts;
        }
        return result;
    }

    /**
     * @dev Get validation signatures from all players
     * @return Array of cryptographic validation signatures
     */
    function getAllValidationSignatures() external view returns (bytes[] memory) {
        bytes[] memory result = new bytes[](players.length);
        for (uint i = 0; i < players.length; i++) {
            result[i] = playerData[players[i]].validationSignature;
        }
        return result;
    }

    /**
     * @dev Get the count of other players (excluding the requesting player)
     * @param requestingPlayer Address of the player making the request
     * @return Number of other players in the game
     */
    function getOtherPlayersCount(address requestingPlayer) external view returns (uint) {
        require(playerData[requestingPlayer].joined, "Player not joined");
        return players.length - 1;
    }

    /**
     * @dev Get public key and attestation data for other players
     *      Used during key exchange phase for secure communication setup
     * @param requestingPlayer Address of the player requesting the data
     * @param index Index of the other player (0 to getOtherPlayersCount()-1)
     * @return publicKey Public key of the other player
     * @return attestation TEE attestation of the other player
     * @return playerIndex Original index of the player in the players array
     */
    function getOtherPlayerKeyAt(address requestingPlayer, uint index) external view 
        returns (bytes memory, bytes memory, uint) {
        
        require(playerData[requestingPlayer].joined, "Player not joined");
        
        uint currentIndex = 0;
        for (uint i = 0; i < players.length; i++) {
            if (players[i] != requestingPlayer) {
                if (currentIndex == index) {
                    return (
                        playerData[players[i]].publicKey,
                        playerData[players[i]].attestation,
                        i
                    );
                }
                currentIndex++;
            }
        }
        revert("Index out of bounds");
    }

    /**
     * @dev Get the public key hash for a specific player
     * @param player Address of the player
     * @return Hash of the player's public key
     */
    function getPlayerPubkeyHash(address player) external view returns (bytes32) {
        return playerData[player].pubkeyHash;
    }

    // ========== PRIVATE HELPER FUNCTIONS ==========
    /**
     * @dev Check if all players have indicated they want to start the game
     * @return True if all players called startGame()
     */
    function _allPlayersStarted() private view returns (bool) {
        for (uint i = 0; i < players.length; i++) {
            if (!hasStarted[players[i]]) return false;
        }
        return true;
    }

    /**
     * @dev Check if all players have completed key generation
     * @return True if all players submitted keys and attestations
     */
    function _allKeysGenerated() private view returns (bool) {
        for (uint i = 0; i < players.length; i++) {
            if (!playerData[players[i]].keyGenerated) return false;
        }
        return true;
    }

    /**
     * @dev Check if all players have completed encryption phase
     * @return True if all players submitted encrypted data
     */
    function _allEncryptionsDone() private view returns (bool) {
        for (uint i = 0; i < players.length; i++) {
            if (!playerData[players[i]].encryptionDone) return false;
        }
        return true;
    }

    /**
     * @dev Check if all players have completed deck shuffling
     * @return True if all players submitted hash2Lists
     */
    function _allShufflesDone() private view returns (bool) {
        for (uint i = 0; i < players.length; i++) {
            if (!playerData[players[i]].shuffleDone) return false;
        }
        return true;
    }

    /**
     * @dev Verify that all players have submitted identical hash2Lists
     *      Ensures deck shuffle integrity across all participants
     * @return True if all hash2Lists are identical
     */
    function _verifyHash2ListsConsistency() private view returns (bool) {
        if (players.length == 0) return false;
        
        bytes32 referenceHash = keccak256(abi.encodePacked(playerData[players[0]].hash2List));
        for (uint i = 1; i < players.length; i++) {
            if (keccak256(abi.encodePacked(playerData[players[i]].hash2List)) != referenceHash) {
                return false;
            }
        }
        return true;
    }

    /**
     * @dev Initialize betting phase after successful deck preparation
     *      Sets up initial betting state and transitions to Preflop
     */
    function _initializeBetting() private {
        dealerIndex = 0;
        currentPlayerIndex = 0;
        playersInHand = players.length;
        pot = 0;
        currentBet = 0;
        
        _resetPlayerStates();
        
        currentPhase = GamePhase.Preflop;
        emit PhaseChanged(currentPhase);
    }

    /**
     * @dev Reset player betting state for a new betting round
     *      Clears action flags and current bet amounts
     */
    function _resetPlayerStates() private {
        for (uint i = 0; i < players.length; i++) {
            playerData[players[i]].actedThisRound = false;
            playerData[players[i]].currentBet = 0;
        }
    }

    /**
     * @dev Reset action status for other players when a raise occurs
     *      Forces all other players to act again after a bet/raise
     */
    function _resetOtherPlayersActions() private {
        for (uint i = 0; i < players.length; i++) {
            if (players[i] != msg.sender && !playerData[players[i]].folded) {
                playerData[players[i]].actedThisRound = false;
            }
        }
    }

    /**
     * @dev Find the next active (non-folded) player for betting rotation
     * @return Index of the next active player in the players array
     */
    function _findNextActivePlayer() private view returns (uint) {
        for (uint i = 1; i <= players.length; i++) {
            uint idx = (currentPlayerIndex + i) % players.length;
            if (!playerData[players[idx]].folded) {
                return idx;
            }
        }
        return currentPlayerIndex;
    }

    /**
     * @dev Check if all active players have acted in the current betting round
     * @return True if all non-folded players have taken their action
     */
    function _allPlayersActed() private view returns (bool) {
        for (uint i = 0; i < players.length; i++) {
            if (!playerData[players[i]].folded && !playerData[players[i]].actedThisRound) {
                return false;
            }
        }
        return true;
    }

    /**
     * @dev Check if the current phase allows betting actions
     * @return True if in Preflop, Flop, Turn, or River phase
     */
    function _isBettingPhase() private view returns (bool) {
        return currentPhase >= GamePhase.Preflop && currentPhase <= GamePhase.River;
    }

    /**
     * @dev Check if a phase requires card revelation from TEE
     * @param phase Game phase to check
     * @return True if phase is Flop, Turn, or River (community card phases)
     */
    function _isRevealPhase(GamePhase phase) private pure returns (bool) {
        return phase == GamePhase.Flop || phase == GamePhase.Turn || phase == GamePhase.River;
    }

    /**
     * @dev Check if all ready signatures have been collected for a phase
     * @param phase Game phase to check
     * @return True if all active players submitted ready signatures
     */
    function _allReadySignaturesCollected(GamePhase phase) private view returns (bool) {
        for (uint i = 0; i < players.length; i++) {
            if (!playerData[players[i]].folded && readySignatures[phase][players[i]].length == 0) {
                return false;
            }
        }
        return true;
    }

    /**
     * @dev Validate that revealed card matches existing cards from other players
     *      Ensures consistency of community cards across all players
     * @param card Card data to validate
     * @notice Reverts if card doesn't match previously submitted cards
     */
    function _validateRevealedCard(bytes calldata card) private view {
        for (uint i = 0; i < players.length; i++) {
            bytes memory existing = revealedCards[currentPhase][players[i]];
            if (existing.length > 0) {
                require(keccak256(card) == keccak256(existing), "Card mismatch");
                return;
            }
        }
    }

    /**
     * @dev Check if all active players have posted revealed cards for a phase
     * @param phase Game phase to check
     * @return True if all non-folded players submitted their revealed cards
     */
    function _allCardsPosted(GamePhase phase) private view returns (bool) {
        for (uint i = 0; i < players.length; i++) {
            if (!playerData[players[i]].folded && revealedCards[phase][players[i]].length == 0) {
                return false;
            }
        }
        return true;
    }

    /**
     * @dev Check if all active players have revealed their hands for showdown
     * @return True if all non-folded players revealed their hole cards
     */
    function _allHandsRevealed() private view returns (bool) {
        for (uint i = 0; i < players.length; i++) {
            if (!playerData[players[i]].folded && !revealedHands[players[i]].revealed) {
                return false;
            }
        }
        return true;
    }

    /**
     * @dev Verify player hand hashes against the reference hash2List
     *      Cryptographic verification that cards are authentic and not forged
     * @param cards Player's hole cards
     * @param handHashes Cryptographic hashes of the cards
     * @return True if hashes can be verified against the shuffled deck
     */
    function _verifyPlayerHandHashes(uint8[2] memory cards, bytes32[2] memory handHashes) 
        private view returns (bool) {
        
        bytes32[] memory referenceHash2List = playerData[players[0]].hash2List;
        if (referenceHash2List.length == 0) return false;
        
        for (uint i = 0; i < 2; i++) {
            bytes32 calculatedHash = sha256(abi.encodePacked(handHashes[i], cards[i]));
            
            bool found = false;
            for (uint j = 0; j < referenceHash2List.length; j++) {
                if (referenceHash2List[j] == calculatedHash) {
                    found = true;
                    break;
                }
            }
            if (!found) return false;
        }
        return true;
    }

    /**
     * @dev Get list of players eligible for hand comparison (not folded and revealed)
     * @return Array of player addresses who revealed their hands
     */
    function _getActivePlayers() private view returns (address[] memory) {
        uint count = 0;
        for (uint i = 0; i < players.length; i++) {
            if (!playerData[players[i]].folded && revealedHands[players[i]].revealed) {
                count++;
            }
        }
        
        address[] memory activePlayers = new address[](count);
        uint index = 0;
        for (uint i = 0; i < players.length; i++) {
            if (!playerData[players[i]].folded && revealedHands[players[i]].revealed) {
                activePlayers[index++] = players[i];
            }
        }
        return activePlayers;
    }

    /**
     * @dev Construct a player's complete 7-card hand from hole cards and community cards
     *      Combines 2 hole cards + 3 flop cards + 1 turn card + 1 river card
     * @param player Address of the player
     * @return Array of 7 cards for hand evaluation
     */
    function _getPlayerCards(address player) private view returns (uint8[7] memory) {
        uint8[7] memory cards;
        
        cards[0] = revealedHands[player].cards[0];
        cards[1] = revealedHands[player].cards[1];
        
        if (revealedCards[GamePhase.Flop][player].length > 0) {
            uint8[] memory flopCards = _parseCardData(revealedCards[GamePhase.Flop][player], 3);
            cards[2] = flopCards[0];
            cards[3] = flopCards[1];
            cards[4] = flopCards[2];
        }
        
        if (revealedCards[GamePhase.Turn][player].length > 0) {
            uint8[] memory turnCard = _parseCardData(revealedCards[GamePhase.Turn][player], 1);
            cards[5] = turnCard[0];
        }
        
        if (revealedCards[GamePhase.River][player].length > 0) {
            uint8[] memory riverCard = _parseCardData(revealedCards[GamePhase.River][player], 1);
            cards[6] = riverCard[0];
        }
        
        return cards;
    }

    /**
     * @dev Parse comma-separated card data from bytes into card numbers
     *      Converts string format like "5,12,33" to array of card numbers
     * @param data Encoded card data as bytes
     * @param count Expected number of cards to parse
     * @return Array of parsed card numbers
     */
    function _parseCardData(bytes memory data, uint8 count) private pure returns (uint8[] memory) {
        string memory str = string(data);
        bytes memory strBytes = bytes(str);
        
        uint8[] memory cards = new uint8[](count);
        uint8 cardIndex = 0;
        uint256 currentNumber = 0;

        for (uint i = 0; i < strBytes.length && cardIndex < count; i++) {
            if (strBytes[i] >= '0' && strBytes[i] <= '9') {
                currentNumber = currentNumber * 10 + (uint8(strBytes[i]) - 48);
            }

            if (strBytes[i] == ',' || i == strBytes.length - 1) {
                cards[cardIndex++] = uint8(currentNumber);
                currentNumber = 0;
            }
        }
        
        return cards;
    }

    /**
     * @dev Find all winners from evaluated hands, handling ties
     *      Compares all hands and identifies players with equal best hands
     * @param hands Array of evaluated poker hands
     * @return Array of winning player addresses
     */
    function _findWinners(PokerHandEvaluator.Hand[] memory hands) private view returns (address[] memory) {
        uint bestIdx = 0;
        for (uint i = 1; i < hands.length; i++) {
            if (evaluator.compareHands(hands[i], hands[bestIdx]) > 0) bestIdx = i;
        }
        uint winnerCount = 1;
        for (uint i = 0; i < hands.length; i++) {
            if (i != bestIdx && evaluator.compareHands(hands[i], hands[bestIdx]) == 0) winnerCount++;
        }
        address[] memory winners = new address[](winnerCount);
        winners[0] = hands[bestIdx].player;
        uint idx = 1;
        for (uint i = 0; i < hands.length; i++) {
            if (i != bestIdx && evaluator.compareHands(hands[i], hands[bestIdx]) == 0) winners[idx++] = hands[i].player;
        }
        return winners;
    }

    /**
     * @dev Refund remaining chips to all players at game end
     *      Transfers any leftover player balances back to their addresses
     * @notice Called after pot distribution to return unused chips
     */
    function _refundChips() private {
        for (uint i = 0; i < players.length; i++) {
            if (playerData[players[i]].chips > 0) {
                require(token.transfer(players[i], playerData[players[i]].chips), "Refund failed");
            }
        }
    }
}