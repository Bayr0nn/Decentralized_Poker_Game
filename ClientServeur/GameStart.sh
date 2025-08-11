#!/bin/bash

# =============================================================================
# CLIENT-SERVER POKER GAME LAUNCHER
# =============================================================================
# Author: GitHub Copilot Assistant  
# Description: Launches poker server and 3 Firefox instances automatically
# Similar to the blockchain/enclave prototype launcher
# =============================================================================

echo "🎮 LANCEMENT DU JEU DE POKER CLIENT-SERVEUR"
echo "============================================"

# Configuration
SERVER_PORT=8080
SERVER_URL="http://localhost:$SERVER_PORT"

# Function to cleanup processes on exit
cleanup() {
    echo ""
    echo "🧹 Nettoyage des processus..."
    
    # Kill server
    if [ -n "$server_pid" ]; then
        kill "$server_pid" 2>/dev/null
        wait "$server_pid" 2>/dev/null
        echo "✅ Serveur arrêté"
    fi
    
    # Kill Firefox instances (optional - user might want to keep them open)
    # pkill -f "firefox.*localhost:$SERVER_PORT" 2>/dev/null
    
    echo "✅ Nettoyage terminé"
}

# Trap cleanup on script exit
trap cleanup EXIT INT TERM

# Check dependencies
if ! command -v node >/dev/null 2>&1; then
    echo "❌ Node.js non trouvé. Veuillez installer Node.js"
    exit 1
fi

if ! command -v firefox >/dev/null 2>&1; then
    echo "❌ Firefox non trouvé. Veuillez installer Firefox"
    exit 1
fi

if ! command -v nc >/dev/null 2>&1; then
    echo "❌ netcat (nc) non trouvé. Installation: sudo apt install netcat"
    exit 1
fi

# Navigate to the correct directory
cd /home/loicb/Documents/TFE/Poker_Games/ClientServeur

if [ ! -f "server/index.js" ]; then
    echo "❌ Serveur non trouvé dans $(pwd)"
    exit 1
fi

echo "📊 Mesure du temps de démarrage du serveur poker..."

# Marquer le début
start_time=$(date +%s.%3N)

# Lancer le serveur en arrière-plan
echo "🚀 Démarrage du serveur..."
node server/index.js &
server_pid=$!

# Attendre que le serveur soit prêt (vérifier si le port 8080 répond)
echo "⏳ Attente que le serveur soit prêt..."
wait_attempts=0
max_attempts=100

while ! nc -z localhost $SERVER_PORT; do
    sleep 0.1
    wait_attempts=$((wait_attempts + 1))
    
    if [ $wait_attempts -ge $max_attempts ]; then
        echo "❌ Timeout: le serveur n'a pas démarré dans les temps"
        exit 1
    fi
done

# Calculer le temps écoulé du serveur
end_time=$(date +%s.%3N)
startup_time=$(echo "$end_time - $start_time" | bc)

echo "✅ Serveur prêt !"
echo "⏱️  Temps de démarrage du serveur: ${startup_time}s"

# Attendre un peu pour que le serveur soit complètement stabilisé
sleep 1

# Lancer Firefox avec 3 onglets automatiquement
echo ""
echo "🌐 Lancement de 3 interfaces de jeu Firefox..."

# Player 1 - Premier onglet (nouvelle fenêtre)
echo "🤖 Ouverture Player 1 (première fenêtre)..."
firefox "$SERVER_URL" &
firefox_pid=$!
sleep 3

# Player 2 - Nouvel onglet dans la même fenêtre
echo "🤖 Ouverture Player 2 (nouvel onglet)..."
firefox --new-tab "$SERVER_URL" &
sleep 2

# Player 3 - Nouvel onglet dans la même fenêtre
echo "🤖 Ouverture Player 3 (nouvel onglet)..."
firefox --new-tab "$SERVER_URL" &
sleep 2

echo "✅ Firefox ouvert avec 3 onglets pour le jeu !"
echo ""
echo "🎯 JEU PRÊT À COMMENCER"
echo "======================="
echo ""
echo "📋 Instructions:"
echo "   1. Dans chaque fenêtre Firefox, entrez un nom différent:"
echo "      • Fenêtre 1: 'Joueur1'"
echo "      • Fenêtre 2: 'Joueur2'" 
echo "      • Fenêtre 3: 'Joueur3'"
echo "   2. Cliquez sur 'Rejoindre' dans chaque fenêtre"
echo "   3. Cliquez sur 'Je suis prêt' dans chaque fenêtre"
echo "   4. Le jeu commence automatiquement !"
echo ""
echo "🖥️  URL du jeu: $SERVER_URL"
echo "🔧 Serveur PID: $server_pid"
echo "🌐 Firefox PID: $firefox_pid"
echo ""
echo "⏱️  Temps de démarrage total: ${startup_time}s"
echo ""
echo "🛑 Appuyez sur Ctrl+C ou Entrée pour arrêter le serveur et nettoyer..."

# Attendre que l'utilisateur veuille arrêter
read
