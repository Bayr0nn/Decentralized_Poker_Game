function parseCard(card) {
    const rank = parseInt(card.slice(0, -1));
    const suit = card.slice(-1);
    return { rank, suit };
}

function getHandRanks(hand) {
    return hand.map(parseCard).sort((a, b) => b.rank - a.rank);
}

function evaluateHand(cards) {
    const hand = getHandRanks(cards);
    const counts = {};
    const suits = {};

    hand.forEach(({ rank, suit }) => {
        counts[rank] = (counts[rank] || 0) + 1;
        suits[suit] = (suits[suit] || 0) + 1;
    });

    const isFlush = Object.values(suits).some(c => c >= 5);
    const ranks = hand.map(c => c.rank);
    const isStraight = checkStraight(ranks);

    const rankCounts = Object.entries(counts).sort((a, b) => b[1] - a[1]);

    if (isStraight && isFlush) {
        const flushCards = hand.filter(c => suits[c.suit] >= 5).slice(0, 5);
        return { rank: 8, desc: "Straight Flush", high: ranks[0], cards: flushCards.map(formatCard) };
    }
    if (rankCounts[0][1] === 4) {
        const quads = hand.filter(c => c.rank === parseInt(rankCounts[0][0]));
        const kicker = hand.find(c => c.rank !== parseInt(rankCounts[0][0]));
        return { rank: 7, desc: "Four of a Kind", high: parseInt(rankCounts[0][0]), cards: [...quads, kicker].map(formatCard) };
    }
    if (rankCounts[0][1] === 3 && rankCounts[1][1] === 2) {
        const trips = hand.filter(c => c.rank === parseInt(rankCounts[0][0]));
        const pair = hand.filter(c => c.rank === parseInt(rankCounts[1][0]));
        return { rank: 6, desc: "Full House", high: parseInt(rankCounts[0][0]), cards: [...trips, ...pair].map(formatCard) };
    }
    if (isFlush) {
        const flushCards = hand.filter(c => suits[c.suit] >= 5).slice(0, 5);
        return { rank: 5, desc: "Flush", high: ranks[0], cards: flushCards.map(formatCard) };
    }
    if (isStraight) {
        const straightCards = hand.slice(0, 5);
        return { rank: 4, desc: "Straight", high: ranks[0], cards: straightCards.map(formatCard) };
    }
    if (rankCounts[0][1] === 3) {
        const trips = hand.filter(c => c.rank === parseInt(rankCounts[0][0]));
        const kickers = hand.filter(c => c.rank !== parseInt(rankCounts[0][0])).slice(0, 2);
        return { rank: 3, desc: "Three of a Kind", high: parseInt(rankCounts[0][0]), cards: [...trips, ...kickers].map(formatCard) };
    }
    if (rankCounts[0][1] === 2 && rankCounts[1][1] === 2) {
        const highPair = hand.filter(c => c.rank === parseInt(rankCounts[0][0]));
        const lowPair = hand.filter(c => c.rank === parseInt(rankCounts[1][0]));
        const kicker = hand.find(c => c.rank !== parseInt(rankCounts[0][0]) && c.rank !== parseInt(rankCounts[1][0]));
        return { rank: 2, desc: "Two Pair", high: parseInt(rankCounts[0][0]), cards: [...highPair, ...lowPair, kicker].map(formatCard) };
    }
    if (rankCounts[0][1] === 2) {
        const pair = hand.filter(c => c.rank === parseInt(rankCounts[0][0]));
        const kickers = hand.filter(c => c.rank !== parseInt(rankCounts[0][0])).slice(0, 3);
        return { rank: 1, desc: "One Pair", high: parseInt(rankCounts[0][0]), cards: [...pair, ...kickers].map(formatCard) };
    }

    const highCards = hand.slice(0, 5);
    return { rank: 0, desc: "High Card", high: ranks[0], cards: highCards.map(formatCard) };
}

function checkStraight(ranks) {
    const uniqueRanks = [...new Set(ranks)];
    if (uniqueRanks.length < 5) return false;
    for (let i = 0; i <= uniqueRanks.length - 5; i++) {
        if (uniqueRanks[i] - uniqueRanks[i + 4] === 4) return true;
    }
    // Cas particulier de la roue A-2-3-4-5
    if (uniqueRanks.includes(14) && uniqueRanks.slice(-4).join() === '5,4,3,2') return true;
    return false;
}

function formatCard(card) {
    return `${card.rank}${card.suit}`;
}

module.exports = { evaluateHand };
