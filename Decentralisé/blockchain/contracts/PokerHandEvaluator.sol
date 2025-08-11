// SPDX-License-Identifier: MIT
pragma solidity ^0.8.19;

/**
 * @title PokerHandEvaluator
 * @dev Smart contract for evaluating and comparing poker hands
 * @notice This contract provides comprehensive poker hand evaluation logic
 *         for 7-card hands (2 hole cards + 5 community cards)
 * @author Loïc Barbier
 */
contract PokerHandEvaluator {
    /**
     * @notice Enumeration of poker hand rankings from weakest to strongest
     * @dev Used for hand comparison and ranking determination
     */
    enum HandRank { 
        HighCard,       // 0: No pair, no sequence, no flush
        OnePair,        // 1: Two cards of same rank
        TwoPair,        // 2: Two different pairs
        ThreeOfAKind,   // 3: Three cards of same rank (trips/set)
        Straight,       // 4: Five consecutive ranks
        Flush,          // 5: Five cards of same suit
        FullHouse,      // 6: Three of a kind + pair
        FourOfAKind,    // 7: Four cards of same rank (quads)
        StraightFlush   // 8: Straight + flush (including royal flush)
    }

    /**
     * @notice Structure representing an evaluated poker hand
     * @dev Contains the best 5-card combination from 7 available cards
     */
    struct Hand {
        address player;     // Player who owns this hand
        uint8 rank;        // Hand ranking (0-8, see HandRank enum)
        uint8[5] cards;    // Best 5 cards, stored as card numbers (1-52)
    }

    /**
     * @notice Evaluates a 7-card poker hand and returns the best 5-card hand
     * @param cards Array of 7 card numbers (1-52 format)
     * @return Hand struct containing the best possible hand from the 7 cards
     * @dev Checks all hand types from strongest to weakest:
     *      Straight Flush → Four of a Kind → Full House → Flush → Straight →
     *      Three of a Kind → Two Pair → One Pair → High Card
     */
    function evaluateHand(uint8[7] memory cards) external pure returns (Hand memory) {
        Hand memory hand;
        
        // Check each hand category from strongest to weakest
        if (isStraightFlush(cards, hand)) {
            hand.rank = uint8(HandRank.StraightFlush);
        } else if (isFourOfAKind(cards, hand)) {
            hand.rank = uint8(HandRank.FourOfAKind);
        } else if (isFullHouse(cards, hand)) {
            hand.rank = uint8(HandRank.FullHouse);
        } else if (isFlush(cards, hand)) {
            hand.rank = uint8(HandRank.Flush);
        } else if (isStraight(cards, hand)) {
            hand.rank = uint8(HandRank.Straight);
        } else if (isThreeOfAKind(cards, hand)) {
            hand.rank = uint8(HandRank.ThreeOfAKind);
        } else if (isTwoPair(cards, hand)) {
            hand.rank = uint8(HandRank.TwoPair);
        } else if (isOnePair(cards, hand)) {
            hand.rank = uint8(HandRank.OnePair);
        } else {
            hand.rank = uint8(HandRank.HighCard);
            setHighCard(cards, hand); // Set the 5 highest cards
        }
        return hand;
    }

    /**
     * @notice Compare two poker hands to determine winner
     * @param h1 First hand to compare
     * @param h2 Second hand to compare
     * @return int8 Result: 1 if h1 wins, -1 if h2 wins, 0 if tie
     * @dev First compares hand ranks, then compares cards if ranks are equal.
     *      Cards are compared in descending order with Ace high (A=14).
     */
    function compareHands(Hand memory h1, Hand memory h2) external pure returns (int8) {
        // First compare hand ranks (e.g., Full House > Flush)
        if (h1.rank != h2.rank) {
            return h1.rank > h2.rank ? int8(1) : int8(-1);
        }
        
        // If ranks are equal, compare card by card (highest first)
        for (uint8 i = 0; i < 5; i++) {
            // Get card values (1-13), then normalize (Ace=14)
            uint8 v1 = normalizeValue(((h1.cards[i] - 1) % 13) + 1);
            uint8 v2 = normalizeValue(((h2.cards[i] - 1) % 13) + 1);
            if (v1 != v2) {
                return v1 > v2 ? int8(1) : int8(-1);
            }
        }
        
        // All cards identical = tie
        return 0;
    }

    /**
     * @dev Helper functions for specific hand type detection
     *      These functions implement the core algorithms for identifying
     *      poker hands from a 7-card combination
     */
    
    /**
     * @dev Count occurrences of each card value (1-13) in the 7-card hand
     * @param cards Array of 7 cards to analyze
     * @return counts Array of 13 integers representing count of each rank (Ace=1, King=13)
     */
    function groupByRank(uint8[7] memory cards) internal pure returns (uint8[13] memory counts) {
        for (uint8 i = 0; i < 7; i++) {
            (uint8 value, ) = getValueAndSuit(cards[i]);
            if (value >= 1 && value <= 13) {
                counts[value - 1]++;
            }
        }
    }

    /**
     * @dev Checks for straight flush in the 7-card hand
     *      A straight flush is 5 consecutive cards of the same suit
     *      Includes both royal flush (A-K-Q-J-10) and wheel (A-2-3-4-5)
     * @param cards Array of 7 cards to analyze
     * @param hand Hand struct to populate with the straight flush cards if found
     * @return bool True if a straight flush is found, false otherwise
     */
    function isStraightFlush(uint8[7] memory cards, Hand memory hand) internal pure returns (bool) {
        // Group cards by suit
        uint8[4] memory suitCount;
        uint8[][] memory cardsBySuit = new uint8[][](4);
        for (uint8 i = 0; i < 4; i++) {
            cardsBySuit[i] = new uint8[](7); // Initialize array for each suit
        }
        // Fill arrays by suit
        for (uint8 i = 0; i < 7; i++) {
            if (cards[i] == 0 || cards[i] > 52) continue; // Ignore invalid cards
            (uint8 value, uint8 suit) = getValueAndSuit(cards[i]);
            if (suit < 4) {
                cardsBySuit[suit][suitCount[suit]] = value; // Add value to corresponding suit
                suitCount[suit]++; // Increment counter for this suit
            }
        }
        // For each suit with at least 5 cards
        for (uint8 s = 0; s < 4; s++) {
            if (suitCount[s] >= 5) {
                // Copy and sort values for this suit
                uint8[] memory vals = new uint8[](suitCount[s]);
                for (uint8 i = 0; i < suitCount[s]; i++) {
                    vals[i] = cardsBySuit[s][i];
                }
                // Sort values in ascending order
                for (uint8 i = 0; i < vals.length; i++) {
                    for (uint8 j = i + 1; j < vals.length; j++) {
                        if (vals[i] > vals[j]) {
                            (vals[i], vals[j]) = (vals[j], vals[i]);
                        }
                    }
                }
                // Mark present values (1-13, Ace = 1)
                bool[15] memory hasValue;
                for (uint8 i = 0; i < vals.length; i++) {
                    hasValue[vals[i]] = true;
                }
                // Special case: royal straight flush (A-K-Q-J-10)
                if (hasValue[1] && hasValue[13] && hasValue[12] && hasValue[11] && hasValue[10]) {

                    hand.cards = [1+(13*s), 13+(13*s), 12+(13*s), 11+(13*s), 10+(13*s)];
                    return true;
                }
                // Search for classic straight flush (high card from 13 to 5)
                for (uint8 top = 13; top >= 5; top--) {
                    bool straight = true;
                    for (uint8 off = 0; off < 5; off++) {
                        uint8 v = top - off;
                        if (v == 0 || !hasValue[v]) {
                            straight = false;
                            break;
                        }
                    }
                    if (straight) {
                        // Fill the 5 cards of the hand (descending order)
                        for (uint8 j = 0; j < 5; j++) {
                            hand.cards[j] = (top - j + (13 * s));
                        }
                        return true;
                    }
                }
                // Special case: wheel (A-2-3-4-5)
                if (hasValue[1] && hasValue[2] && hasValue[3] && hasValue[4] && hasValue[5]) {
                    hand.cards = [5+(13*s), 4+(13*s), 3+(13*s), 2+(13*s), 1+(13*s)];
                    return true;
                }
            }
        }
        return false; // No straight flush found
    }

    /**
     * @dev Check for Four of a Kind in the 7-card hand
     *      Four cards of the same rank with the best kicker
     * @param cards Array of 7 cards to analyze
     * @param hand Hand struct to populate with the four of a kind if found
     * @return bool True if four of a kind is found, false otherwise
     */
    function isFourOfAKind(uint8[7] memory cards, Hand memory hand) internal pure returns (bool) {
        uint8[13] memory count = groupByRank(cards);
        // Find the four of a kind value
        for (int8 i = 12; i >= 0; i--) {
            if (count[uint8(i)] == 4) {
                uint8 fourValue = uint8(i) + 1;
                uint8 filled = 0;
                // Add the 4 cards of the quad (original numbers)
                for (uint8 j = 0; j < 7; j++) {
                    (uint8 value, ) = getValueAndSuit(cards[j]);
                    if (value == fourValue) {
                        hand.cards[filled++] = cards[j];
                    }
                }
                // Add the best kicker
                uint8 kickerValue = 0;
                for (int8 j = 12; j >= 0; j--) {
                    uint8 v = uint8(j) + 1;
                    if (count[uint8(j)] > 0 && v != fourValue) {
                        kickerValue = v;
                        break;
                    }
                }
                for (uint8 j = 0; j < 7; j++) {
                    (uint8 value, ) = getValueAndSuit(cards[j]);
                    if (value == kickerValue) {
                        hand.cards[4] = cards[j];
                        break;
                    }
                }
                return true;
            }
        }
        return false;
    }

    /**
     * @dev Check for Full House in the 7-card hand
     *      Three cards of one rank and two cards of another rank
     * @param cards Array of 7 cards to analyze
     * @param hand Hand struct to populate with the full house if found
     * @return bool True if a full house is found, false otherwise
     */
    function isFullHouse(uint8[7] memory cards, Hand memory hand) internal pure returns (bool) {
        uint8[13] memory count = groupByRank(cards);
        uint8 threeVal = 0;
        uint8 pairVal = 0;
        // Look for the highest three of a kind
        for (int8 i = 12; i >= 0; i--) {
            if (count[uint8(i)] >= 3) {
                threeVal = uint8(i) + 1;
                break;
            }
        }
        // Look for the best pair (different from the three of a kind)
        for (int8 i = 12; i >= 0; i--) {
            uint8 v = uint8(i) + 1;
            if (count[uint8(i)] >= 2 && v != threeVal) {
                pairVal = v;
                break;
            }
        }
        if (threeVal > 0 && pairVal > 0) {
            uint8 filled = 0;
            // Add the 3 cards of the three of a kind
            for (uint8 j = 0; j < 7 && filled < 3; j++) {
                (uint8 value, ) = getValueAndSuit(cards[j]);
                if (value == threeVal) {
                    hand.cards[filled++] = cards[j];
                }
            }
            // Add the 2 cards of the pair
            for (uint8 j = 0; j < 7 && filled < 5; j++) {
                (uint8 value, ) = getValueAndSuit(cards[j]);
                if (value == pairVal) {
                    hand.cards[filled++] = cards[j];
                }
            }
            return true;
        }
        return false;
    }

    /**
     * @dev Check for Flush in the 7-card hand
     *      Five cards of the same suit (not in sequence)
     * @param cards Array of 7 cards to analyze
     * @param hand Hand struct to populate with the flush if found
     * @return bool True if a flush is found, false otherwise
     */
    function isFlush(uint8[7] memory cards, Hand memory hand) internal pure returns (bool) {
        uint8[4] memory suitCount;
        uint8[][] memory cardsBySuit = new uint8[][](4);
        for (uint8 i = 0; i < 4; i++) {
            cardsBySuit[i] = new uint8[](7);
        }
        for (uint8 i = 0; i < 7; i++) {
            if (cards[i] == 0 || cards[i] > 52) continue;
            (, uint8 suit) = getValueAndSuit(cards[i]);
            if (suit < 4) {
                cardsBySuit[suit][suitCount[suit]] = cards[i]; // Store original number
                suitCount[suit]++;
            }
        }
        for (uint8 s = 0; s < 4; s++) {
            if (suitCount[s] >= 5) {
                // Sort cards of the suit by descending value
                for (uint8 i = 0; i < suitCount[s]; i++) {
                    for (uint8 j = i + 1; j < suitCount[s]; j++) {
                        uint8 vi = ((cardsBySuit[s][i] - 1) % 13) + 1;
                        uint8 vj = ((cardsBySuit[s][j] - 1) % 13) + 1;
                        if (normalizeValue(vi) < normalizeValue(vj)) {
                            (cardsBySuit[s][i], cardsBySuit[s][j]) = (cardsBySuit[s][j], cardsBySuit[s][i]);
                        }
                    }
                }
                // Take the 5 best cards
                for (uint8 i = 0; i < 5; i++) {
                    hand.cards[i] = cardsBySuit[s][i];
                }
                return true;
            }
        }
        return false;
    }

    /**
     * @dev Check for Straight in the 7-card hand (any suit)
     *      Five cards in sequence regardless of suit
     *      Handles wheel (A-2-3-4-5) and broadway (10-J-Q-K-A) cases
     * @param cards Array of 7 cards to analyze
     * @param hand Hand struct to populate with the straight if found
     * @return bool True if a straight is found, false otherwise
     */
    function isStraight(uint8[7] memory cards, Hand memory hand) internal pure returns (bool) {
        // Mark present values and keep the highest original card for each value
        bool[15] memory hasValue;
        uint8[15] memory cardForValue;
        for (uint8 i = 0; i < 7; i++) {
            (uint8 value, ) = getValueAndSuit(cards[i]);
            uint8 norm = normalizeValue(value);
            if (!hasValue[norm] || cards[i] > cardForValue[norm]) {
                hasValue[norm] = true;
                cardForValue[norm] = cards[i];
            }
        }
        // Wheel (A-2-3-4-5)
        if (hasValue[14] && hasValue[2] && hasValue[3] && hasValue[4] && hasValue[5]) {
            hand.cards[0] = cardForValue[5];
            hand.cards[1] = cardForValue[4];
            hand.cards[2] = cardForValue[3];
            hand.cards[3] = cardForValue[2];
            hand.cards[4] = cardForValue[14];
            return true;
        }
        // Broadways (10-J-Q-K-A)
        if (hasValue[10] && hasValue[11] && hasValue[12] && hasValue[13] && hasValue[14]) {
            hand.cards[0] = cardForValue[14];
            hand.cards[1] = cardForValue[13];
            hand.cards[2] = cardForValue[12];
            hand.cards[3] = cardForValue[11];
            hand.cards[4] = cardForValue[10];
            return true;
        }
        // General straight: check from Ace down to 5
        for (uint8 top = 14; top >= 5; top--) {
            bool straight = true;
            for (uint8 off = 0; off < 5; off++) {
                if (!hasValue[top - off]) {
                    straight = false;
                    break;
                }
            }
            if (straight) {
                for (uint8 j = 0; j < 5; j++) {
                    hand.cards[j] = cardForValue[top - j];
                }
                return true;
            }
        }
        return false;
    }

    /**
     * @dev Check for Three of a Kind in the 7-card hand
     *      Three cards of the same rank with two best kickers
     * @param cards Array of 7 cards to analyze
     * @param hand Hand struct to populate with the three of a kind if found
     * @return bool True if three of a kind is found, false otherwise
     */
    function isThreeOfAKind(uint8[7] memory cards, Hand memory hand) internal pure returns (bool) {
    uint8[13] memory count = groupByRank(cards);
    for (int8 i = 12; i >= 0; i--) {
        if (count[uint8(i)] == 3) {
            uint8 threeVal = uint8(i) + 1;
            uint8 filled = 0;
            // Add the 3 cards of the three of a kind
            for (uint8 j = 0; j < 7 && filled < 3; j++) {
                (uint8 value, ) = getValueAndSuit(cards[j]);
                if (value == threeVal) {
                    hand.cards[filled++] = cards[j];
                }
            }
            // Add the 2 best kickers
            for (int8 j = 12; j >= 0 && filled < 5; j--) {
                uint8 v = uint8(j) + 1;
                if (count[uint8(j)] > 0 && v != threeVal) {
                    for (uint8 k = 0; k < 7 && filled < 5; k++) {
                        (uint8 value, ) = getValueAndSuit(cards[k]);
                        if (value == v) {
                            hand.cards[filled++] = cards[k];
                            break;
                        }
                    }
                }
            }
            return true;
        }
    }
    return false;
}

    /**
     * @dev Check for Two Pair in the 7-card hand
     *      Two cards of one rank, two cards of another rank, and one kicker
     * @param cards Array of 7 cards to analyze
     * @param hand Hand struct to populate with the two pair if found
     * @return bool True if two pair is found, false otherwise
     */
    function isTwoPair(uint8[7] memory cards, Hand memory hand) internal pure returns (bool) {
    uint8[13] memory count = groupByRank(cards);
    uint8[2] memory pairs;
    uint8 pairCount = 0;
    for (int8 i = 12; i >= 0; i--) {
        if (count[uint8(i)] >= 2) {
            if (pairCount < 2) {
                pairs[pairCount] = uint8(i) + 1;
            }
            pairCount++;
        }
    }
    if (pairCount >= 2) {
        uint8 filled = 0;
        // Add the 2 pairs
        for (uint8 j = 0; j < 7 && filled < 4; j++) {
            (uint8 value, ) = getValueAndSuit(cards[j]);
            if (value == pairs[0] || value == pairs[1]) {
                hand.cards[filled++] = cards[j];
            }
        }
        // Add the best kicker
        for (int8 j = 12; j >= 0 && filled < 5; j--) {
            uint8 v = uint8(j) + 1;
            if (count[uint8(j)] > 0 && v != pairs[0] && v != pairs[1]) {
                for (uint8 k = 0; k < 7; k++) {
                    (uint8 value, ) = getValueAndSuit(cards[k]);
                    if (value == v) {
                        hand.cards[filled++] = cards[k];
                        break;
                    }
                }
            }
        }
        return true;
    }
    return false;
}

    /**
     * @dev Check for One Pair in the 7-card hand
     *      Two cards of the same rank with three best kickers
     * @param cards Array of 7 cards to analyze
     * @param hand Hand struct to populate with the pair if found
     * @return bool True if a pair is found, false otherwise
     */
    function isOnePair(uint8[7] memory cards, Hand memory hand) internal pure returns (bool) {
    uint8[13] memory count = groupByRank(cards);
    for (int8 i = 12; i >= 0; i--) {
        if (count[uint8(i)] == 2) {
            uint8 pairVal = uint8(i) + 1;
            uint8 filled = 0;
            // Add the pair
            for (uint8 j = 0; j < 7 && filled < 2; j++) {
                (uint8 value, ) = getValueAndSuit(cards[j]);
                if (value == pairVal) {
                    hand.cards[filled++] = cards[j];
                }
            }
            // Add the 3 best kickers
            for (int8 j = 12; j >= 0 && filled < 5; j--) {
                uint8 v = uint8(j) + 1;
                if (count[uint8(j)] > 0 && v != pairVal) {
                    for (uint8 k = 0; k < 7 && filled < 5; k++) {
                        (uint8 value, ) = getValueAndSuit(cards[k]);
                        if (value == v) {
                            hand.cards[filled++] = cards[k];
                            break;
                        }
                    }
                }
            }
            return true;
        }
    }
    return false;
}

    /**
     * @dev Set best 5 high cards (sorted) for HighCard case
     *      Used when no poker hand is formed - takes the 5 highest cards
     * @param cards Array of 7 cards to analyze
     * @param hand Hand struct to populate with the high cards
     */
    function setHighCard(uint8[7] memory cards, Hand memory hand) internal pure {
    // Sort cards by descending value (keeping original numbers)
    for (uint8 i = 0; i < 7; i++) {
        for (uint8 j = i + 1; j < 7; j++) {
            uint8 vi = ((cards[i] - 1) % 13) + 1;
            uint8 vj = ((cards[j] - 1) % 13) + 1;
            if (normalizeValue(vi) < normalizeValue(vj)) {
                (cards[i], cards[j]) = (cards[j], cards[i]);
            }
        }
    }
    for (uint8 i = 0; i < 5; i++) {
        hand.cards[i] = cards[i];
    }
}

    /**
     * @dev Convert Ace to 14 for comparison purposes
     *      In poker, Aces are high (value 14) except in wheel straights
     * @param val Original card value (1-13 where 1=Ace, 13=King)
     * @return Normalized value (2-14 where 14=Ace, 13=King)
     */
    function normalizeValue(uint8 val) internal pure returns (uint8) {
        return (val == 1 ? 14 : val);
    }

    /**
     * @dev Parse card number into value and suit components
     *      Card encoding: 1-52 where each suit has 13 cards
     * @param card Card number (1-52)
     * @return value Card value (1-13 where 1=Ace, 13=King)
     * @return suit Card suit (0-3 representing different suits)
     */
    function getValueAndSuit(uint8 card) internal pure returns (uint8 value, uint8 suit) {
        value = ((card - 1) % 13) + 1; // 1..13
        suit = (card - 1) / 13;        // 0..3
    }
    
    /**
     * @dev Convert value and suit back to card number
     *      Inverse operation of getValueAndSuit
     * @param value Card value (1-13)
     * @param suit Card suit (0-3)
     * @return Card number (1-52)
     */
    function getCardNumber(uint8 value, uint8 suit) internal pure returns (uint8) {
        return (suit * 13) + value; // 1..52
    }
}
