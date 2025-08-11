/* === 📄 server/game.js === */
const Player = require('./player');
const Deck = require('./deck');
const { evaluateHand } = require('./pokerHandEvaluator');

function convertCardToFrench(card) {
    if (!card || typeof card !== 'string') {
        return 'Carte invalide'; // Gérer les cas où la carte est mal formatée
    }

    const suits = { H: '♥', D: '♦', C: '♣', S: '♠' };
    const ranks = {
        2: '2', 3: '3', 4: '4', 5: '5', 6: '6', 7: '7', 8: '8', 9: '9', 10: '10',
        11: 'Valet', 12: 'Dame', 13: 'Roi', 14: 'As'
    };

    const rank = ranks[parseInt(card.slice(0, -1))];
    const suit = suits[card.slice(-1)];

    if (!rank || !suit) {
        return 'Carte invalide'; // Gérer les cas où le rang ou la couleur est introuvable
    }

    return `${rank} ${suit}`;
}

class Game {
    constructor(roomId) {
        this.roomId = roomId;
        this.players = [];
        this.activePlayers = [];
        this.deck = new Deck();
        this.pot = 0;
        this.communityCards = [];
        this.currentPlayerIndex = 0;
        this.stage = 'waiting'; // waiting, preflop, flop, turn, river, showdown
        this.lastRaiser = null; // Nouveau marqueur pour le dernier joueur ayant relancé
        this.premierTour = true; // Nouveau marqueur pour le premier tour
    }

    addPlayer(ws, name) {
        console.log(`${name} a rejoint la partie.`);
        const player = new Player(ws, name);
        player.chips = 1000;
        this.players.push(player);
        this.broadcastPlayers();
        this.broadcast(`${name} a rejoint la partie !`);
    
        // Informer les clients d'afficher le bouton "Je suis prêt"
        this.players.forEach(p => p.send({ showStartButton: true }));
    }

    markReady(ws) {
        console.log(`Un joueur est prêt.`);
        const player = this.players.find(p => p.ws === ws);
        if (player) player.ready = true;
        this.broadcastReadyPlayers();

        // Vérifier si tous les joueurs sont prêts et qu'il y a entre 2 et 10 joueurs
        const readyPlayers = this.players.filter(p => p.ready);
        const totalPlayers = this.players.length;

        if (totalPlayers >= 2 && totalPlayers <= 10 && readyPlayers.length === totalPlayers) {
            this.startGame();
        } else if (totalPlayers < 2) {
            this.broadcast("Il faut au moins 2 joueurs connectés pour commencer la partie.");
        } else {
            this.broadcast("Tous les joueurs doivent être prêts pour commencer la partie.");
        }
    }

    startGame() {
        this.deck.shuffle();
        this.activePlayers = [...this.players];
        this.players.forEach(p => {
            p.hand = [this.deck.draw(), this.deck.draw()];
            p.bet = 0; // Initialiser la mise actuelle du joueur
            p.betTot = 0; // Réinitialiser la mise totale du joueur
            p.betTurn = 0; // Réinitialiser la mise du tour
        });
        this.stage = 'preflop';
        this.pot = 0;
        this.broadcast("La partie commence !");
        this.broadcastPlayers();
        this.sendHands();
        this.promptPlayerAction();
    }

    sendHands() {
        this.players.forEach(player => {
            const frenchCards = player.hand.map(card => convertCardToFrench(card)).join(', ');
            player.send({ cards: frenchCards });
        });
    }

    promptPlayerAction() {
        const current = this.activePlayers[this.currentPlayerIndex];
        this.broadcast(`Au tour de ${current.name}`);
        current.send({ action: 'yourTurn', pot: this.pot, chips: current.chips });
    }

    handlePlayerAction(ws, action, amount = 0) {
        const player = this.players.find(p => p.ws === ws);
        if (this.activePlayers[this.currentPlayerIndex] !== player) {
            player.send({
                error: "Ce n'est pas ton tour !",
                hideActions: true
            });
            return;
        }

        const highestBet = this.getHighestBet();

        if (action === 'fold') {
            // Log pour indiquer que le joueur se couche
            console.log(`${player.name} se couche.`);
            this.activePlayers = this.activePlayers.filter(p => p !== player);

            // Vérifie si un seul joueur reste actif
            if (this.activePlayers.length === 1) {
                this.endRound(this.activePlayers[0]);
                return;
            }
            
            this.currentPlayerIndex -= 1; // Réinitialiser l'index du joueur actuel

            console.log(`Liste des joueurs actifs après suppression :`, this.activePlayers.map(p => p.name));
            this.broadcast(`${player.name} se couche.`);
        } else if (action === 'check') {
            if ((player.betTurn || 0) < highestBet) {
                player.send({ error: "Tu ne peux pas checker car il y a une mise en cours.", action: 'yourTurn' });
                return;
            }

            // Log pour indiquer que le joueur check
            console.log(`${player.name} check.`);
            this.broadcast(`${player.name} check.`);
        } else if (action === 'call') {
            const callAmount = highestBet - (player.betTurn || 0);
            if (callAmount <= 0) {
                player.send({ error: "Tu ne peux pas suivre car il n'y a pas de mise en cours." });
                return;
            }
            if (callAmount > player.chips) {
                player.send({ error: "Tu n'as pas assez de jetons pour suivre." });
                return;
            }

            player.chips -= callAmount;
            this.pot += callAmount;
            player.bet = callAmount;
            player.betTurn += callAmount; // Mettre à jour la mise du tour
            player.betTot += callAmount; // Mettre à jour la mise totale

            // Log pour indiquer que le joueur suit
            console.log(`${player.name} suit avec ${callAmount}.`);
            this.broadcast(`${player.name} suit avec ${callAmount}.`);
        } else if (action === 'bet') {
            if (amount <= highestBet) {
                player.send({ error: "La mise doit être supérieure à la mise actuelle." });
                return;
            }
            if (amount > player.chips) {
                player.send({ error: "Tu n'as pas assez de jetons pour miser." });
                return;
            }

            player.chips -= amount;
            this.pot += amount;
            player.bet = amount;
            player.betTurn += amount; // Mettre à jour la mise du tour
            player.betTot += amount; // Mettre à jour la mise totale
            this.lastRaiser = player;

            // Log pour indiquer que le joueur mise ou relance
            console.log(`${player.name} mise ou relance à ${amount}.`);
            this.broadcast(`${player.name} mise ou relance à ${amount}.`);
        }
        this.broadcastPlayers(); // Diffuser l'état des joueurs après l'action
        
        this.nextTurnOrStage(); // Passe au joueur suivant ou au stage suivant
    }

    nextTurnOrStage() {
        console.log(`Index actuel avant incrémentation : ${this.currentPlayerIndex}`);
        console.log(`Liste des joueurs actifs :`, this.activePlayers.map(p => p.name));

        this.currentPlayerIndex++;

        // Si l'index dépasse la liste des joueurs actifs, revenez au début
        if (this.currentPlayerIndex >= this.activePlayers.length) {
            this.currentPlayerIndex = 0;
            this.premierTour = false; // Tous les joueurs ont parlé au moins une fois
            console.log("Tous les joueurs ont parlé au moins une fois. Premier tour terminé.");
        }

        console.log(`Index actuel après ajustement : ${this.currentPlayerIndex}`);
        console.log(`Premier tour : ${this.premierTour}`);
        console.log(`Dernier relanceur : ${this.lastRaiser ? this.lastRaiser.name : "Aucun"}`);

        // Si ce n'est plus le premier tour et qu'il n'y a plus de dernier relanceur, passez au stage suivant
        if (!this.premierTour && !this.lastRaiser) {
            console.log("Fin du tour : passage au stage suivant.");
            this.nextStage();
            return;
        }

        if (this.activePlayers[this.currentPlayerIndex] === this.lastRaiser) {
            this.lastRaiser = null; // Réinitialiser le dernier relanceur
        }

        const currentPlayer = this.activePlayers[this.currentPlayerIndex];
        console.log(`Prochain joueur : ${currentPlayer.name}`);
        this.promptPlayerAction();
    }

    nextStage() {
        this.currentPlayerIndex = 0;
        this.premierTour = true; // Réinitialisez le marqueur pour le nouveau stage

        // Ajouter les mises actuelles au pot avant de réinitialiser
        this.activePlayers.forEach(player => {
            player.betTurn = 0; // Réinitialisez la mise pour le nouveau stage
            player.bet = 0; // Réinitialisez la mise pour le nouveau stage
        });

        // Diffuser immédiatement les mises réinitialisées aux joueurs
        this.broadcastPlayers();

        console.log("Vérification des conditions pour passer au stage suivant...");
        console.log(`Stage actuel : ${this.stage}`); // Log pour afficher le stage actuel

        if (this.stage === 'preflop') {
            // Révéler le flop (3 cartes)
            this.stage = 'flop';
            console.log("Passage au stage : flop"); // Log pour indiquer le passage au flop
            this.communityCards.push(this.deck.draw(), this.deck.draw(), this.deck.draw());
            this.broadcastCommunityCards();
            this.broadcast("Phase de discussion : flop révélé.");
        } else if (this.stage === 'flop') {
            // Révéler le turn (1 carte)
            this.stage = 'turn';
            console.log("Passage au stage : turn"); // Log pour indiquer le passage au turn
            this.communityCards.push(this.deck.draw());
            this.broadcastCommunityCards();
            this.broadcast("Phase de discussion : turn révélé.");
        } else if (this.stage === 'turn') {
            // Révéler la river (1 carte)
            this.stage = 'river';
            console.log("Passage au stage : river"); // Log pour indiquer le passage à la river
            this.communityCards.push(this.deck.draw());
            this.broadcastCommunityCards();
            this.broadcast("Phase de discussion : river révélée.");
        } else if (this.stage === 'river') {
            // Passer au showdown
            this.stage = 'showdown';
            console.log("Passage au stage : showdown"); // Log pour indiquer le passage au showdown
            this.showdown();
            return; // Fin de la partie
        }
        this.promptPlayerAction(); // Demander l'action du joueur suivant
    }

    broadcastCommunityCards() {
        const french = this.communityCards.map(convertCardToFrench).join(', ');
        this.broadcast(`Cartes sur la table : ${french}`);
        this.players.forEach(player => {
            player.send({ community: french });
        });
    }

    showdown() {
        this.stage = 'showdown';
        this.broadcast("Fin du round, showdown !");
        let bestRank = -1;
        let winner = null;
        let winningHandDescription = '';
        let winningCards = [];

        this.activePlayers.forEach(player => {
            const totalHand = [...player.hand, ...this.communityCards];
            const handResult = evaluateHand(totalHand);

            console.log(`Main totale de ${player.name} :`, totalHand);
            console.log(`Résultat de la main :`, handResult);

            if (handResult.rank > bestRank || 
                (handResult.rank === bestRank && handResult.high > (winner?.high || 0))) {
                bestRank = handResult.rank;
                winner = player;
                winningHandDescription = handResult.desc;
                winningCards = handResult.cards; // Cartes spécifiques de la combinaison gagnante
            }
        });

        if (winner) {
            this.endRound(winner, winningCards, winningHandDescription);
        } else {
            this.broadcast("Aucun gagnant pour ce round.");
        }
    }

    endRound(winner, winningCards, winningHandDescription) {
        const winningCardsFrench = winningCards.map(convertCardToFrench).join(', ');
        console.log(`Cartes gagnantes :`, winningCards);
        this.broadcast(`${winner.name} gagne le pot de ${this.pot} jetons avec ${winningHandDescription} (${winningCardsFrench}) !`);
        winner.chips += this.pot;
    }

    broadcast(message) {
        this.players.forEach(player => player.send({ message }));
    }

    broadcastPlayers() {
        const playersStatus = this.players.map(p => ({
            name: p.name,
            chips: p.chips,
            betTot: p.betTot,   // Mise totale du joueur
            betTurn: p.betTurn, // Mise pendant la phase actuelle
            bet: p.bet          // Mise pendant ce tour
        }));

        console.log("État des joueurs :");
        playersStatus.forEach(p => {
            console.log(`${p.name} - Jetons : ${p.chips}, Mise totale : ${p.betTot}, Mise phase : ${p.betTurn}, Mise tour : ${p.bet}`);
        });

        console.log("État des joueurs :", playersStatus); // Ajoutez ce log pour vérifier les données

        console.log(`Pot actuel : ${this.pot}`);

        this.players.forEach(player => {
            player.send({
                players: playersStatus,
                pot: this.pot,
                community: this.communityCards.map(convertCardToFrench).join(', ')
            });
        });
    }

    broadcastReadyPlayers() {
        const readyList = this.players.filter(p => p.ready).map(p => p.name).join(', ');
        this.players.forEach(player => player.send({ readyPlayers: readyList }));
    }

    getHighestBet() {
        const bets = this.activePlayers.map(p => p.bet || 0); // Récupérer les mises actuelles des joueurs actifs
        console.log(`Mises actuelles des joueurs actifs : ${bets}`); // Afficher les mises actuelles
        const highestBet = Math.max(...bets); // Calculer la mise la plus élevée
        console.log(`Mise actuelle la plus élevée parmi les joueurs actifs : ${highestBet}`); // Afficher la mise la plus élevée
        return highestBet;
    }

}
module.exports = Game;
