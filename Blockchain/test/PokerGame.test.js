const PokerGame = artifacts.require("PokerGame");

contract("PokerGame", (accounts) => {
    it("should allow players to join the game", async () => {
        const pokerGame = await PokerGame.deployed();
        await pokerGame.joinGame({ from: accounts[1], value: web3.utils.toWei("1", "ether") });
        const players = await pokerGame.getPlayers();
        assert.equal(players.length, 1, "Player was not added to the game");
    });

    it("should allow a player to place a bet", async () => {
        const pokerGame = await PokerGame.deployed();
        await pokerGame.placeBet(web3.utils.toWei("0.5", "ether"), { from: accounts[1] });
        const players = await pokerGame.getPlayers();
        assert.equal(players[0].bet, web3.utils.toWei("0.5", "ether"), "Bet was not placed correctly");
    });
});