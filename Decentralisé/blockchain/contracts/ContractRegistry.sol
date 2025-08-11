// SPDX-License-Identifier: MIT
pragma solidity ^0.8.19;

/**
 * @title ContractRegistry
 * @dev Central registry for managing poker application contract addresses
 * @notice This contract serves as a directory for all poker game smart contracts,
 *         enabling upgradeable contract architecture and centralized address management
 * @author Loïc Barbier
 */
contract ContractRegistry {
    /// @notice Address of the contract owner (deployer)
    address public owner;

    /// @notice Mapping from contract identifier to contract address
    /// @dev Uses bytes32 for gas-efficient string storage
    mapping(bytes32 => address) private contracts;

    /// @notice Emitted when a new contract is registered
    /// @param name Identifier of the registered contract
    /// @param contractAddress Address of the registered contract
    event ContractRegistered(bytes32 indexed name, address indexed contractAddress);
    
    /// @notice Emitted when an existing contract address is updated
    /// @param name Identifier of the updated contract
    /// @param oldAddress Previous contract address
    /// @param newAddress New contract address
    event ContractUpdated(bytes32 indexed name, address indexed oldAddress, address indexed newAddress);

    /**
     * @notice Restricts function access to contract owner only
     * @dev Throws if called by any account other than the owner
     */
    modifier onlyOwner() {
        require(msg.sender == owner, "Not authorized");
        _;
    }

    /**
     * @notice Constructor sets the deployer as contract owner
     * @dev Owner has exclusive rights to register and update contracts
     */
    constructor() {
        owner = msg.sender;
    }

    /**
     * @notice Register a new contract address in the registry
     * @param name Unique identifier for the contract (must not already exist)
     * @param contractAddress Address of the contract to register
     * @dev Only owner can register contracts. Name must be unique.
     */
    function registerContract(bytes32 name, address contractAddress) external onlyOwner {
        require(contracts[name] == address(0), "Already registered");
        contracts[name] = contractAddress;
        emit ContractRegistered(name, contractAddress);
    }

    /**
     * @notice Update an existing contract address in the registry
     * @param name Identifier of the contract to update (must already exist)
     * @param newAddress New address for the contract
     * @dev Only owner can update contracts. Contract must be previously registered.
     */
    function updateContract(bytes32 name, address newAddress) external onlyOwner {
        require(contracts[name] != address(0), "Contract not registered");
        address old = contracts[name];
        contracts[name] = newAddress;
        emit ContractUpdated(name, old, newAddress);
    }

    /**
     * @notice Retrieve a contract address by its identifier
     * @param name Identifier of the contract to look up
     * @return address The contract address, or zero address if not found
     * @dev Returns zero address for non-existent contracts
     */
    function getContract(bytes32 name) external view returns (address) {
        return contracts[name];
    }

    /**
     * @notice Utility function to convert string to bytes32 for frontend integration
     * @param str String to convert (must be 32 bytes or less)
     * @return result The string as bytes32
     * @dev Useful for frontend applications to generate proper identifiers
     */
    function stringToBytes32(string memory str) external pure returns (bytes32 result) {
        require(bytes(str).length <= 32, "String too long");
        assembly {
            result := mload(add(str, 32))
        }
    }
}
