const crypto = require('crypto');

class Deck {
    constructor() {
        this.cards = [];
        ['H', 'D', 'C', 'S'].forEach(suit => {
            for (let rank = 2; rank <= 14; rank++) {
                this.cards.push(`${rank}${suit}`);
            }
        });
    }

    shuffle() {
        for (let i = this.cards.length - 1; i > 0; i--) {
            const j = crypto.randomInt(0, i + 1);
            [this.cards[i], this.cards[j]] = [this.cards[j], this.cards[i]];
        }
    }

    draw() {
        return this.cards.pop();
    }
}

module.exports = Deck;
