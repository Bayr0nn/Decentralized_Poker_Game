const Game = require('./game');  // Ajoute cette ligne pour importer la classe Game

class GameManager {
    constructor() {
        this.games = new Map();  // Map roomId => Game instance
    }

    handleConnection(ws) {
        ws.on('message', (msg) => {
            const data = JSON.parse(msg);
            const game = this.getOrCreateGame('defaultRoom');
    
            if (data.type === 'join') {
                game.addPlayer(ws, data.name);
            }
    
            if (data.type === 'ready') {
                game.markReady(ws);
            }

            if (data.type === 'action') {
                game.handlePlayerAction(ws, data.action, data.amount);
            }

            if (data.type === 'playCard') {
                game.handlePlayCard(ws, data.card);
            }

            if (data.type === 'playerAction') {
                game.handlePlayerAction(ws, data.action, data.amount);
            }
        });
    }

    getOrCreateGame(roomId) {
        let game = this.games.get(roomId);
        if (!game) {
            game = new Game(roomId);
            this.games.set(roomId, game);
        }
        return game;
    }
}

module.exports = GameManager;
