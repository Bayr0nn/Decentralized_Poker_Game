// Marquer le début du temps de démarrage
const startTime = Date.now();

const express = require('express');
const http = require('http');
const WebSocket = require('ws');
const GameManager = require('./gameManager');

const app = express();
const server = http.createServer(app);
const wss = new WebSocket.Server({ server });
const gameManager = new GameManager();

app.use(express.static('public'));

wss.on('connection', (ws) => {
    console.log('Nouveau joueur connecté');
    gameManager.handleConnection(ws);
});

server.listen(8080, () => {
    const launchTime = Date.now() - startTime;
    console.log(`🚀 Poker server running on ws://localhost:8080`);
    console.log(`⏱️  Temps de démarrage: ${launchTime}ms`);
});
