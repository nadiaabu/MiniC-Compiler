# Developer Report

## Architecture

The compiler is implemented in C. The active scanner is handwritten in `src/lexer/lexer.c`; it returns token kinds, lexemes, source paths and 1-based token positions. The Bison grammar in `src/parser.y` creates a heap-allocated AST. The AST distinguishes function declarations/definitions, parameters, blocks, local declarations, statements, calls and expression precedence levels.

Semantic analysis in `src/semantic/semantic.c` registers function signatures, checks definitions and `main`, validates local declarations and lexical scopes, resolves identifiers, checks call counts, validates return forms, checks loop-only `break`/`continue`, checks void-returning calls in value contexts, enforces final top-level return expressions for `int` functions, and checks declaration-before-call order. `symbol_table.c` and `function_table.c` implement the corresponding tables.

The student IR in `src/ir/ir.c` is a readable three-address-code form with uniquely named locals/parameters, temporaries, labels, branches, calls and returns. It is separate from the AST and QBE IL. The driver first serializes that student IR to a temporary stream. `src/ir/qbe.c` then parses the student TAC and lowers it into QBE IL; it does not translate the source AST directly. It uses QBE stack slots for source variables and QBE temporaries for generated values. It lowers function parameters, calls (including nested calls), arithmetic, signed comparisons, short-circuit logical branches, if/else, while/for loops, break/continue and returns.

The driver supports deterministic stage inspection. For normal compilation it writes student-generated QBE IL to a temporary file, launches `qbe -t amd64_sysv` using `fork`/`execvp` (not a shell command), writes assembly to a temporary destination, and atomically renames the assembly file only after QBE succeeds.

## Build and verification

`Makefile` rebuilds the parser from `src/parser.y`, compiles the handwritten scanner and compiler modules, and provides source/unit/malformed-input tests. `tests/run_backend_tests.py` performs the native backend pipeline on Linux x86-64 and checks process exit status.

## Known limitations

The compiler is not represented as fully SRS-compliant until all requirements have passing evidence. In particular, source-location information is currently approximate node location rather than full AST source spans; diagnostics are not yet a complete structured diagnostic system; some semantic edge cases and control-flow guarantees need further review; The native Linux x86-64 backend verification has now completed successfully in GitHub Actions. The workflow generated assembly, object files and executables and checked their expected process exit statuses. Backend evidence is retained in the `linux-x86-64-backend-evidence` artifact. The exact QBE version used by the workflow must still be recorded and checked against the SRS requirement.

Other limitations remain: source-location information is currently approximate rather than full AST source spans; diagnostics are not yet a complete structured diagnostic system; and some semantic edge cases and control-flow guarantees need further review. Therefore, full SRS compliance is not yet claimed.
