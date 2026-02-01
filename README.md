# CAPL++

CAPL++ is a C++ implementation of the CAPL (Communication Access Programming Language) interpreter, designed for high performance, extensibility, and open-source collaboration.

## Project Structure

```
caplpp/
├── engine/              # C++ core logic
├── parser/              # ANTLR4 grammar & generated code
├── interpreter/         # AST, API, Execution logic
├── utils/               # Logger, JSON, DB, etc.
├── examples/            # Example scripts
├── build/               # Build output
├── scripts/             # Build scripts
└── docs/                # Documentation
```

## Features

- **Cross-Platform**: Designed for Windows (primary) and other platforms.
- **Extensible**: Modular architecture with ANTLR4 grammar.
- **Open Source**: MIT License.

## Getting Started

### Prerequisites

- Visual Studio 2019 or later (with C++ workload)
- CMake (optional, for advanced build)
- ANTLR4 Runtime (included or linked)

### Building
 
 1. Run `scripts/build.bat` to build the project.
 2. The executable `CAPL++.exe` will be generated in `build/Release`.
 
 ## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
