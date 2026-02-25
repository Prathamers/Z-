Z++ Programming Language
Z++ is a high-performance, low-level programming language designed for efficiency, memory control, and seamless integration with custom game engines and system-level applications. It combines the granular control of C++ with a modernized syntax and optimized compilation for the PrathOS ecosystem.

🚀 Key Features
Native Performance: Compiles directly to machine code for maximum execution speed.

Memory Management: Fine-tuned control over memory allocation, ideal for game development and kernel-level tasks.

Oxygen Engine Integration: Built-in support for the Oxygen game engine and netGL libraries.

Clean Syntax: Reduced boilerplate compared to traditional C++, focusing on logical flow and developer productivity.

PrathOS Optimized: Designed to be the primary systems language for the PrathOS kernel and PilinGNU GUI.

🛠️ Architecture Overview
The Z++ compiler follows a modular design to ensure fast build times and extensible optimization passes.

Lexer: Tokenizes source code into a stream of Z++ primitives.

Parser: Generates an Abstract Syntax Tree (AST) based on the language grammar.

Optimizer: Performs constant folding and register allocation tuning.

Backend: Outputs architecture-specific binaries (x86_64/ARM).
