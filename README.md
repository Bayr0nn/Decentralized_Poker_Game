# 🎲 Secure and Decentralized Poker Games

*Master's Thesis Implementation - UMONS (University of Mons)*

[![License: CC BY-NC 4.0](https://img.shields.io/badge/License-CC%20BY--NC%204.0-lightgrey.svg)](https://creativecommons.org/licenses/by-nc/4.0/legalcode)
[![Node.js](https://img.shields.io/badge/Node.js-14+-green.svg)](https://nodejs.org/)
[![Python](https://img.shields.io/badge/Python-3.8+-blue.svg)](https://python.org/)
[![Intel SGX](https://img.shields.io/badge/Intel-SGX-blue.svg)](https://www.intel.com/content/www/us/en/developer/tools/software-guard-extensions/overview.html)
[![Ethereum](https://img.shields.io/badge/Ethereum-Blockchain-purple.svg)](https://ethereum.org/)

## 📋 Abstract

This repository contains the complete implementation and analysis of **three distinct poker prototypes** developed as part of a master's thesis on secure and decentralized gaming systems. The research explores the evolution from traditional client-server architectures to cutting-edge blockchain and trusted execution environment solutions.

### 🎯 Research Objectives

- **Security Analysis**: Compare vulnerabilities and attack vectors across different architectural approaches
- **Performance Evaluation**: Measure latency, throughput, and resource consumption
- **Decentralization Trade-offs**: Analyze the balance between security, performance, and decentralization
- **Practical Implementation**: Provide working prototypes demonstrating each approach

## 🏗️ Architecture Overview

### 1️⃣ [ClientServeur/](./ClientServeur/) - Traditional Client-Server
```
🖥️ Centralized Architecture
├── Node.js WebSocket Server
├── Real-time Multiplayer Support
├── Centralized Game Logic
└── Performance Baseline
```

**Tech Stack**: Node.js, WebSocket, Express  
**Key Features**: Fast, simple, centralized trust model  
**Security Model**: Server-based authority, traditional approach  

### 2️⃣ [Blockchain/](./Blockchain/) - Pure Blockchain (Research)
```
⛓️ Blockchain-Only Approach [ABANDONED]
├── Ethereum Smart Contracts
├── On-chain Game Logic
├── Theoretical Implementation
└── Identified Fundamental Limitations
```

**Tech Stack**: Solidity, Truffle, Web3.js  
**Research Finding**: Pure blockchain insufficient for secure card games  
**Key Limitation**: Impossible to achieve secure card shuffling without trusted components  

### 3️⃣ [Decentralisé/](./Decentralisé/) - Hybrid Blockchain + SGX
```
🔐 Advanced Hybrid Architecture
├── Ethereum Blockchain (State & Verification)
├── Intel SGX Enclaves (Secure Computation)
├── Cryptographic Protocols (Card Management)
└── Decentralized Trust Model
```

**Tech Stack**: Python, Web3.py, Intel SGX, Besu Network  
**Key Innovation**: Combines blockchain transparency with SGX confidentiality  
**Security Model**: Cryptographic proofs + hardware-based trust  

## 📊 Performance Comparison

| Metric | Client-Server | Blockchain-Only | Hybrid SGX+Blockchain |
|--------|---------------|-----------------|----------------------|
| **Game Launch** | ~100ms | N/A (Abandoned) | ~17s |
| **Phase Transition** | ~2ms | N/A | ~3-5s |
| **Security Model** | Server Trust | Theoretical | Cryptographic + HW |
| **Decentralization** | ❌ Centralized | ✅ Full | ✅ Hybrid |
| **Practical Viability** | ✅ Research Proof | ❌ Impossible | ✅ Research Proof |

## 🚀 Quick Start

### Client-Server Prototype
```bash
cd ClientServeur/
npm install
./GameStart.sh  # Launches server + 3 Firefox instances
```

### Decentralized Prototype  
```bash
cd Decentralisé/
pip install -r requirements.txt
./GameStart.sh  # Launches blockchain network + SGX enclaves
```

## 🔬 Research Contributions

### 1. **Security Analysis Framework**
- Comprehensive threat modeling for online poker
- Attack vector analysis across architectures
- Mitigation strategies and their trade-offs

### 2. **Hybrid Architecture Design**
- Novel combination of blockchain and SGX technologies
- Cryptographic protocols for secure card management
- Verifiable fairness without revealing private information

### 3. **Implementation Challenges**
- Real-world deployment considerations
- Hardware requirements and limitations
- Development complexity analysis

## 📚 Master Thesis Report

The report is available here : [📄Report](./Master_Thesis_Report.pdf)

## 🏆 Academic Context

**Institution**: University of Mons (UMONS)  
**Program**: Master's in Computer Science and Management 
**Supervisor**: [Mahmoudi Saïd]  
**Defense Date**: [Defense Date]  
**Keywords**: Blockchain, Intel SGX, Secure Gaming, Decentralized Systems, Poker

## 📄 License & Citation

This project is licensed under the Creative Commons Attribution-NonCommercial 4.0 International License - see the [LICENSE](LICENSE) file for details.

### Academic Citation
```bibtex
@mastersthesis{barbier2025poker,
  title={Secure and Decentralized Poker Games: From Client-Server to Blockchain and SGX},
  author={Loïc Barbier},
  school={University of Mons (UMONS)},
  year={2025},
  type={Master's Thesis},
  url={https://github.com/Decentralized_Poker_Game/poker-games}
}
```

## 🤝 Contributing

While this is primarily an academic research project, contributions and discussions are welcome:

1. **Issues**: Report bugs or suggest improvements
2. **Discussions**: Share insights on secure gaming architectures  
3. **Research**: Reference this work in related academic research

## 📞 Contact

**Loïc Barbier**  
📧 Email: [barbierloic@hotmail.com]  
🎓 University of Mons (UMONS)  
💼 LinkedIn: [www.linkedin.com/in/loïc-barbier]  

---

*This repository represents the practical implementation component of academic research into secure and decentralized gaming systems. All code and documentation are provided for educational and research purposes.*
