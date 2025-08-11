const PokerGame = artifacts.require("PokerGame");

module.exports = function (deployer) {
    deployer.deploy(PokerGame);
};