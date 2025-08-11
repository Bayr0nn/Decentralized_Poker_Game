class Player {
    constructor(ws, name) {
        this.ws = ws;
        this.name = name;
        this.hand = [];
        this.chips = 1000;
        this.betTot = 0;
        this.betTurn = 0;
        this.bet =0;
        this.ready = false;

    }

    send(message) {
        this.ws.send(JSON.stringify(message));
    }
}

module.exports = Player;
