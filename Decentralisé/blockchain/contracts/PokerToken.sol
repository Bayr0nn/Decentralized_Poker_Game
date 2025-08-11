// SPDX-License-Identifier: MIT
pragma solidity ^0.8.19;

/**
 * @title PokerToken
 * @dev ERC20-like token contract for poker game chip management
 * @notice This contract manages poker tokens used as chips in the secure poker game
 * @author Loïc Barbier
 */
contract PokerToken {
    /// @notice Token name
    string public name = "PokerToken";
    
    /// @notice Token symbol
    string public symbol = "PKT";
    
    /// @notice Number of decimal places (0 for whole tokens only)
    uint8 public decimals = 0;
    
    /// @notice Total supply of tokens
    uint256 public totalSupply;

    /// @notice Mapping of token balances for each address
    mapping(address => uint256) public balanceOf;
    
    /// @notice Mapping of spending allowances (owner => spender => amount)
    mapping(address => mapping(address => uint256)) public allowance;

    /// @notice Emitted when tokens are transferred
    /// @param from Address tokens are transferred from
    /// @param to Address tokens are transferred to  
    /// @param value Number of tokens transferred
    event Transfer(address indexed from, address indexed to, uint256 value);
    
    /// @notice Emitted when spending allowance is set
    /// @param owner Address that owns the tokens
    /// @param spender Address that is approved to spend tokens
    /// @param value Number of tokens approved for spending
    event Approval(address indexed owner, address indexed spender, uint256 value);

    /**
     * @notice Constructor that creates initial token supply
     * @param _supply Initial number of tokens to create
     * @dev All tokens are initially assigned to contract deployer
     */
    constructor(uint256 _supply) {
        totalSupply = _supply;
        balanceOf[msg.sender] = _supply;
    }

    /**
     * @notice Transfer tokens from sender to another address
     * @param _to Recipient address
     * @param _amount Number of tokens to transfer
     * @return bool True if transfer successful
     * @dev Requires sender to have sufficient balance
     */
    function transfer(address _to, uint256 _amount) public returns (bool) {
        require(balanceOf[msg.sender] >= _amount, "Insufficient tokens");
        balanceOf[msg.sender] -= _amount;
        balanceOf[_to] += _amount;
        emit Transfer(msg.sender, _to, _amount);
        return true;
    }

    /**
     * @notice Approve another address to spend tokens on behalf of sender
     * @param _spender Address that will be approved to spend tokens
     * @param _amount Number of tokens to approve for spending
     * @return bool True if approval successful
     * @dev This creates or updates the spending allowance
     */
    function approve(address _spender, uint256 _amount) public returns (bool) {
        allowance[msg.sender][_spender] = _amount;
        emit Approval(msg.sender, _spender, _amount);
        return true;
    }

    /**
     * @notice Transfer tokens from one address to another using allowance
     * @param _from Address to transfer tokens from
     * @param _to Address to transfer tokens to
     * @param _amount Number of tokens to transfer
     * @return bool True if transfer successful
     * @dev Requires sufficient balance and allowance
     */
    function transferFrom(address _from, address _to, uint256 _amount) public returns (bool) {
        require(balanceOf[_from] >= _amount, "Insufficient tokens");
        require(allowance[_from][msg.sender] >= _amount, "Insufficient allowance");
        balanceOf[_from] -= _amount;
        balanceOf[_to] += _amount;
        allowance[_from][msg.sender] -= _amount;
        emit Transfer(_from, _to, _amount);
        return true;
    }
}
