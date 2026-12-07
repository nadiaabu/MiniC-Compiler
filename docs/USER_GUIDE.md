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
