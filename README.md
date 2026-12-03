
# MiniC – A Mini Programming Language Compiler

A Mini C-like compiler developed using C, Flex, and Bison as part of the Compiler Construction project.

## Project Overview

MiniC is a simplified compiler that demonstrates the major phases of compiler design. It analyzes source code, checks syntax and semantics, generates an Abstract Syntax Tree (AST), produces Three Address Code (TAC), performs constant folding, and generates C code.

## Features

- Lexical Analysis
- Syntax Analysis
- Abstract Syntax Tree (AST) Generation
- Semantic Analysis
- Symbol Table Management
- Variable Declaration Checking
- Undeclared Variable Detection
- Type Checking
- Three Address Code (TAC) Generation
- Constant Folding Optimization
- C Code Generation

## Compiler Phases

1. **Lexical Analysis:** Converts source code into tokens.
2. **Syntax Analysis:** Checks grammar and builds the AST.
3. **Semantic Analysis:** Checks variable declarations, scopes, and types.
4. **Intermediate Code Generation:** Generates Three Address Code.
5. **Code Optimization:** Performs constant folding.
6. **Code Generation:** Generates equivalent C source code.

## Technologies Used

- C Programming Language
- Flex
- Bison
- GCC
- Visual Studio Code

## Project Structure

```text
MiniC-Compiler/
├── lexer.l
├── parser.y
├── ast.c
├── ast.h
├── semantic.c
├── semantic.h
├── symbol_table.c
├── symbol_table.h
├── tac.c
├── tac.h
├── codegen.c
├── codegen.h
├── test_parser.c
├── test_semantic.c
├── test_scope.c
├── test_function.c
├── test_function_error.c
├── test_ast_integration.c
├── test_constant_folding.c
└── README.md
```

## Installation and Execution

### Requirements

Install GCC, Flex, and Bison.

### Compile the Compiler

```bash
bison -d parser.y
flex lexer.l
gcc -std=c11 -Wall -Wextra parser.tab.c lex.yy.c ast.c symbol_table.c semantic.c tac.c codegen.c -o minic
```

### Run the Compiler

```bash
./minic < test_ast_integration.c
```

The compiler displays syntax analysis, AST, semantic analysis, TAC, and C code generation results.

## Generated Output

The compiler generates a C source file named:

```text
generated.c
```

Compile the generated C program:

```bash
gcc -std=c11 -Wall -Wextra generated.c -o generated_program
```

Run it:

```bash
./generated_program
```

## Testing

The project includes test cases for:

- Syntax analysis
- Semantic analysis
- Variable scope
- Function definitions and calls
- Invalid function usage
- AST integration
- Constant folding
- Operators

## Team Members

This project was developed collaboratively by three members as part of the Compiler Construction course.

## Project Status

Core compiler phases and the tested integration features have been implemented. Further improvements and testing may be added.
