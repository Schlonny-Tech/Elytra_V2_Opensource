# Elytra V2 - Module and Injector Source

![License](https://img.shields.io/badge/License-STS%201.0-green)
![Platform](https://img.shields.io/badge/Platform-Windows-blue)
![Language](https://img.shields.io/badge/Language-C%2B%2B20-orange)
![Status](https://img.shields.io/badge/Status-Open%20Source-brightgreen)
![Version](https://img.shields.io/badge/Version-2.0-purple)

Owned and made by Schlonny
License: [STS 1.0](LICENSE) - Schlonny Tech Shared Source License

**A powerful Polytoria Luau execution engine designed for Luau VM integration on Windows.**

## Important Notices

Pipe connection and networking functionality has been removed from public releases to prevent leaking of internal systems. These features will be reimplemented in future updates.

**This project currently does not work on Polytoria out of the box. Users will need to fix and adapt it themselves for their specific target.**

## Overview

Elytra V2 is a sophisticated Lua execution environment that interfaces with the Luau virtual machine. It provides:

- Full Luau API binding support
- Custom function registration and execution
- Thread management and scheduling
- Memory-safe pattern scanning for state capture
- HTTP/HTTPS request capabilities
- File loading and code compilation

## Features

- Luau VM Integration - Direct binding to Luau VM internals
- Custom Executor API - Extended functionality beyond standard Luau
- Thread Management - Async execution with yield/resume support
- Pattern Scanner - Automated state detection and capture
- HTTP Support - GET/POST requests from within scripts

## Project Structure
```txt
native/win/src/

├── injector/
│   ├── injector.cpp    - DLL injection system and process management
│   └── injector.h      - Injector header definitions
└── module/
    ├── elytra.cpp      - Core execution engine and Lua state management
    ├── elytra.h        - Main header with Luau API type definitions
    ├── api.cpp         - Lua API function bindings and loader
    ├── hooks.cpp       - VM hooking system and memory scanner
    ├── funcs.cpp       - Lua function registrations (loadstring, HTTP, etc.)
    ├── http.cpp        - HTTP/HTTPS client implementation
    ├── http.h          - HTTP module header
    ├── util.cpp        - Utility functions and helpers
    └── log.h           - Logging system with file and console output
```
## Building

Cross-compile from Linux using CMake with MinGW (Recommended) :
```
cd native/win/build
cmake ..
make
```

Or build directly on Windows with Visual Studio and C++20 support.

## Usage

Documentation is available in the source files. Feel free to use this code in your projects under the terms of the [STS 1.0 License](LICENSE).

Users are expected to fix and adapt the code themselves for their specific target application.

## License

This project is licensed under the [STS 1.0 - Schlonny Tech Shared Source License](LICENSE).

Summary: Give credit, don't sell this code as a standalone product, but feel free to use it in your projects. Schlonny Tech is not responsible for what you do with this code.

## Author

Schlonny - [Schlonny Tech](https://github.com/Schlonny-Tech)

---

Copyright 2026 Schlonny Tech. All rights reserved.
