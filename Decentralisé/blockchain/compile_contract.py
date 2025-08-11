"""
Poker Smart Contract Compilation Script

This module handles the compilation of all Solidity smart contracts for the poker application.
It uses the py-solc-x library to compile contracts with optimizations and generates JSON output
containing both ABI (Application Binary Interface) and bytecode for deployment.

Key Features:
- Automated Solidity compiler version management
- Optimized compilation with 200 optimization runs
- IR-based compilation for better gas efficiency
- Consolidated JSON output for easy contract deployment
- Support for all poker application contracts (Registry, Token, HandEvaluator, GameManager)

Compiled Contracts:
1. ContractRegistry.sol - Central contract address registry
2. PokerToken.sol - ERC20-like token for poker chips
3. PokerHandEvaluator.sol - Poker hand ranking and comparison logic
4. GameManager.sol - Main game orchestration with TEE integration

Output:
- Creates 'compiled_contracts.json' with ABI and bytecode for each contract
- Enables deployment scripts to access contract interfaces and bytecode

Author: Loïc Barbier
Description: Compiles all Solidity contracts and saves ABI/bin output to JSON.
"""
import json
from solcx import compile_files, install_solc, set_solc_version

# =============================================================================
# CONFIGURATION CONSTANTS
# =============================================================================
SOLC_VERSION = "0.8.19"
OPTIMIZATION_RUNS = 200
OUTPUT_FILE = "blockchain/compiled_contracts.json"

# Contract file paths for compilation
CONTRACT_PATHS = [
    "blockchain/contracts/ContractRegistry.sol",
    "blockchain/contracts/PokerToken.sol", 
    "blockchain/contracts/PokerHandEvaluator.sol",
    "blockchain/contracts/GameManager.sol"
]

# =============================================================================
# SOLIDITY COMPILER SETUP FUNCTIONS
# =============================================================================

def setup_solidity_compiler():
    """
    Initialize and configure the Solidity compiler.
    
    This function handles the installation and version selection of the Solidity
    compiler. It ensures that the correct compiler version is available and selected
    for consistent compilation results across different environments.
    
    Compiler Configuration:
    - Version: 0.8.19 (Stable version with security improvements)
    - Automatically downloads if not present locally
    - Sets as active version for compilation
    
    Raises:
        Exception: If compiler installation or version setting fails
    """
    print(f"🔧 Installing Solidity compiler version {SOLC_VERSION}...")
    install_solc(SOLC_VERSION)
    set_solc_version(SOLC_VERSION)
    print(f"✅ Solidity compiler {SOLC_VERSION} ready")

def compile_smart_contracts():
    """
    Compile all poker application smart contracts with optimizations.
    
    This function performs the actual compilation of all Solidity contracts
    using advanced optimization settings for better gas efficiency and
    security. The compilation includes:
    
    Compilation Settings:
    - Optimization: Enabled with 200 runs (standard for production)
    - Via IR: Enabled for better optimization and debugging
    - Output: ABI and bytecode for deployment
    
    Returns:
        dict: Compiled contract data with ABI and bytecode for each contract
        
    Raises:
        FileNotFoundError: If any contract file is missing
        CompilationError: If compilation fails due to syntax or logic errors
    """
    print("🏗️ Compiling smart contracts...")
    print(f"📄 Contracts to compile: {len(CONTRACT_PATHS)}")
    
    for i, path in enumerate(CONTRACT_PATHS, 1):
        contract_name = path.split('/')[-1]
        print(f"  {i}. {contract_name}")
    
    compiled = compile_files(
        CONTRACT_PATHS,
        output_values=["abi", "bin"],
        optimize=True,
        optimize_runs=OPTIMIZATION_RUNS,
        via_ir=True
    )
    
    print("✅ All contracts compiled successfully")
    return compiled

def save_compilation_output(compiled_data):
    """
    Save compiled contract data to JSON file for deployment use.
    
    This function serializes the compiled contract data (ABI and bytecode)
    to a JSON file that can be used by deployment scripts and frontend
    applications to interact with the smart contracts.
    
    Args:
        compiled_data (dict): Compiled contract data from solcx
        
    File Structure:
    - Each contract has ABI and bin (bytecode) entries
    - JSON format for easy parsing by deployment tools
    - Saved to blockchain/compiled_contracts.json
    
    Raises:
        IOError: If unable to write to output file
        JSONEncodeError: If compilation data cannot be serialized
    """
    print(f"💾 Saving compilation output to {OUTPUT_FILE}...")
    
    with open(OUTPUT_FILE, "w") as f:
        json.dump(compiled_data, f, indent=2)
    
    print(f"✅ Compilation output saved successfully")

# =============================================================================
# MAIN EXECUTION FUNCTIONS  
# =============================================================================

def main():
    """
    Main compilation workflow orchestrating the entire process.
    
    This function coordinates the complete smart contract compilation process:
    1. Sets up the Solidity compiler with the correct version
    2. Compiles all poker application contracts with optimizations
    3. Saves the compiled output (ABI + bytecode) to JSON file
    
    The process is designed to be idempotent and can be run multiple times
    safely. It provides comprehensive feedback throughout the compilation.
    
    Exit Codes:
    - 0: Successful compilation
    - 1: Compilation or setup error
    
    Raises:
        SystemExit: On any critical error during the process
    """
    try:
        print("🚀 Starting Poker Smart Contract Compilation")
        print("=" * 50)
        
        # Phase 1: Compiler setup
        setup_solidity_compiler()
        print()
        
        # Phase 2: Contract compilation
        compiled_data = compile_smart_contracts()
        print()
        
        # Phase 3: Output generation
        save_compilation_output(compiled_data)
        print()
        
        print("🎉 Poker smart contract compilation completed successfully!")
        print(f"📁 Output file: {OUTPUT_FILE}")
        print("💡 Ready for deployment!")
        
    except FileNotFoundError as e:
        print(f"❌ Error: Contract file not found - {e}")
        print("Please ensure all contract files are present in the contracts directory.")
        exit(1)
    except Exception as e:
        print(f"❌ Compilation failed: {e}")
        print("Please check contract syntax and dependencies.")
        exit(1)

if __name__ == "__main__":
    """
    Script entry point with comprehensive error handling.
    
    Executes the main compilation process with proper error handling
    and user-friendly output messages for debugging and monitoring.
    """
    main()