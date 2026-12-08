# SRS Status and Traceability Snapshot

This is an honest implementation snapshot, not an acceptance certificate. Mark a requirement complete only after the corresponding test or inspection has been run and its evidence retained.

| SRS area | Current implementation | Status / evidence needed |
|---|---|---|
| CM-SCP-001/002 | Handwritten lexer, Bison grammar/AST, semantic tables, TAC and QBE lowering exist | Partial; full compulsory language and backend tests still needed |
| CM-SCP-003 | Single `.cm`/`.c` input; preprocessing not run | Implemented at driver level; lexical directive coverage still needs expanded tests |
| CM-SCP-004/006 | Driver can request QBE-generated x86-64 `.s`; test script assembles/links/runs | Verified in GitHub Actions on Linux x86-64; backend test run passed and evidence artifact was generated
| EXT-002/003 | Student-authored scanner, grammar, semantics, IR and QBE lowering | Implemented in project sources; walkthrough required |
| CM-LEX-001..007 | Token names, positions, supported keywords/operators, comments and resource limits | Partial; edge-case lexical acceptance matrix still required |
| CM-SYN-001..005 | Bison grammar and AST nodes for required statements/expressions | Partial; full grammar and recovery tests required; AST has approximate locations, not full spans |
| CM-SEM-001..007 | Function/local scopes, declarations, calls, lvalues, returns, loop control, void-value checks | Partial; type/context and declaration-order edge cases need broader validation |
| CM-IR-001..004 | Student TAC generator with labels, branches, loops, calls and returns | Partial; short-circuit and all control-flow cases need comparison against expected behavior |
| CM-CG-001..009 | QBE IL lowering from the student TAC for functions, parameters, arithmetic, calls, control flow and returns; driver invokes QBE | Partial; QBE 1.3 syntax and runtime behavior must be verified with backend test script |
| CM-CLI-001..005 | `cminorcc`, stage flags, `-o`, QBE selection, help/version/capabilities, exit codes | Partial; exact installed backend version and complete diagnostic/option matrix remain |
| CM-DIA-001..004 | Lexer/parser/semantic/backend errors have category-like prefixes | Partial; full stable categories and related locations remain |
| CM-NFR-001..005 | Source/token/line/nesting limits; timeout-driven malformed test harness | Partial; Linux x86-64 run, deterministic outputs and full 100-case evidence required |
| CM-VER-001..006 | 57 source tests, 100 malformed mutations and Linux x86-64 backend tests | Partial; GitHub Actions backend run passed. Requirement traceability ledger evidence and remaining verification records still need completion |
| CM-DEL-001..005 | Source, Makefile, README, user guide, developer report and traceability snapshot | Partial; record actual tool versions/results and student walkthrough |
| OPT-IR-001 | No student optimizer claimed | Optional; not required |

## Local verification record

- Build command: `make` (or direct GCC command in Makefile)
- Source tests: `make test`
- Native backend tests: `make backend-test` (requires Linux x86-64 and QBE)
- Do not report native backend acceptance until `make backend-test` completes without skips and its output is saved.
