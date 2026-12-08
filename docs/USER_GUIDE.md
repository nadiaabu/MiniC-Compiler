# User Guide

## Build

Install GCC, GNU Bison, GNU Make, Python 3 and QBE 1.3-compatible tools on Linux x86-64. From the project root:

```bash
make clean
make
```

## Compile a source file

```bash
./cminorcc program.cm -o program.s
```

The compiler validates syntax and semantics, lowers the source program to QBE IL internally, and invokes `qbe -t amd64_sysv` to write GNU-compatible x86-64 assembly. If `-o` is omitted, `program.cm` produces `program.s`.

Assemble and link only the generated assembly:

```bash
gcc -c program.s -o program.o
gcc program.o -o program
./program
echo $?
```

Do not compile the `.cm` source with GCC or Clang. The required pipeline is the student compiler -> QBE -> `.s` -> assembler -> `.o` -> linker.

## Stage inspection

Each stage command is independent:

- `--dump-tokens`: token stream with file, line, column, token name and lexeme.
- `--dump-ast`: readable AST with approximate node source locations.
- `--dump-symbols`: local symbol table and function table.
- `--dump-ir`: student-developed three-address-code IR.
- `--emit-backend-ir`: QBE IL to standard output; add `-o path.ssa` to save it.
- `--check`: syntax and semantic checks without invoking QBE.
- `--capabilities`, `--help`, `--version`: compiler information.

Stage options cannot be combined. `--backend=qbe` selects the implemented backend. `--backend=llvm` is not implemented.

## Language outline

```c
int add(int a, int b)
{
    return a + b;
}

int main(void)
{
    int result;
    result = add(10, 20);
    return result;
}
```

A valid source file has exactly one `int main(void)` definition. Other declared functions must be defined in the same file. Function prototypes must appear before calls to later functions. The language supports zero to six `int` parameters, direct calls and recursion.

## Tests

```bash
make test
make backend-test
```

`make test` does not require QBE. `make backend-test` requires Linux x86-64, QBE and GCC; it creates `.s`, `.o`, links executables and compares process exit statuses with expected values.
## Supported Language Features

The compiler supports:
- Signed 32-bit integer variables.
- `int` and `void` function return types.
- Function prototypes, definitions, direct function calls and recursion.
- Zero to six integer parameters.
- Local variable declarations and initialization.
- Arithmetic, comparison and logical expressions.
- Assignment statements.
- `if`, `else`, `while` and `for` statements.
- `break`, `continue` and `return`.
- Nested blocks and local variable shadowing.

## Unsupported Language Features

The compiler does not support:
- Global variables.
- Arrays and pointers.
- Strings, `char`, `float` and `double`.
- Increment and decrement operators (`++`, `--`).
- Compound assignment operators.
- Bitwise and shift operators.
- Ternary expressions and type casts.
- Preprocessor directives.
- Comma operator.

## Resource Limits

The implementation targets the following SRS limits:
- Maximum source file size: 32 KiB.
- Maximum token count: 4,000.
- Maximum nesting depth: 16.
- Maximum functions: 32.
- Maximum parameters per function: 6.
- Maximum local declarations per block: 64.
- Maximum source line length: 2,048 characters.

## Target Environment

The required target environment is Linux x86-64 using the System V AMD64 ABI and ELF object format.

The backend uses QBE to generate GNU-compatible x86-64 assembly. GNU-compatible assembler and linker tools are used to produce object files and executables.

## Exit Status

- Exit status `0` indicates successful completion.
- A non-zero exit status indicates a compilation, validation, or execution failure.

## Build Commands

Run the following commands separately from the project root:

```bash
make clean
make
make test
make backend-test
```

The native backend acceptance test requires Linux x86-64, QBE and GCC.
