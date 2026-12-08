
# Developer Report

## Architecture

The compiler is implemented in C. The active scanner is handwritten in `src/lexer/lexer.c`; it returns token kinds, lexemes, source paths and 1-based token positions. The Bison grammar in `src/parser.y` creates a heap-allocated AST. The AST distinguishes function declarations/definitions, parameters, blocks, local declarations, statements, calls and expression precedence levels.

Semantic analysis in `src/semantic/semantic.c` registers function signatures, checks definitions and `main`, validates local declarations and lexical scopes, resolves identifiers, checks call counts, validates return forms, checks loop-only `break`/`continue`, checks void-returning calls in value contexts, enforces final top-level return expressions for `int` functions, and checks declaration-before-call order. `symbol_table.c` and `function_table.c` implement the corresponding tables.

The student IR in `src/ir/ir.c` is a readable three-address-code form with uniquely named locals/parameters, temporaries, labels, branches, calls and returns. It is separate from the AST and QBE IL. The driver first serializes that student IR to a temporary stream. `src/ir/qbe.c` then parses the student TAC and lowers it into QBE IL; it does not translate the source AST directly. It uses QBE stack slots for source variables and QBE temporaries for generated values. It lowers function parameters, calls (including nested calls), arithmetic, signed comparisons, short-circuit logical branches, if/else, while/for loops, break/continue and returns.

The driver supports deterministic stage inspection. For normal compilation it writes student-generated QBE IL to a temporary file, launches `qbe -t amd64_sysv` using `fork`/`execvp` (not a shell command), writes assembly to a temporary destination, and atomically renames the assembly file only after QBE succeeds.

## Build and Verification

The `Makefile` rebuilds the parser from `src/parser.y`, compiles the handwritten scanner and compiler modules, and provides source, unit and malformed-input tests.

`tests/run_backend_tests.py` performs the native backend pipeline on Linux x86-64 and checks process exit status.

The GitHub Actions workflow uses Ubuntu 24.04 on Linux x86-64. It downloads the official QBE 1.3 release archive, verifies its SHA-256 checksum, builds QBE, builds the compiler, runs the compiler tests and runs the Linux backend tests.

The successful workflow generated assembly, object files and executable evidence in the `linux-x86-64-backend-evidence` artifact.

## Known Limitations

The compiler is not claimed to be fully SRS-compliant until every compulsory requirement has been individually verified.

The remaining limitations include:

- Source-location information is approximate rather than complete AST source spans.
- Diagnostics are not yet a complete structured diagnostic system.
- Some semantic edge cases and control-flow guarantees need further review.
- The complete requirement-by-requirement evidence review remains necessary.

The successful Linux x86-64 backend workflow confirms the tested native backend pipeline, but does not establish full SRS acceptance.

