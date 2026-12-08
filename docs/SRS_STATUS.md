# SRS Status and Traceability Snapshot

This is an honest implementation snapshot, not an acceptance certificate. Mark a requirement complete only after the corresponding test or inspection has been run and its evidence retained.

| SRS area | Current implementation | Status / evidence needed |
|---|---|---|
| CM-SCP-001/002 | Handwritten lexer, Bison grammar/AST, semantic tables, TAC and QBE lowering exist | Partial; full compulsory language and backend tests still needed |
| CM-SCP-003 | Single `.cm`/`.c` input; preprocessing not run | Implemented at driver level; lexical directive coverage still needs expanded tests |
CM-SCP-004/006 | Driver generates QBE assembly and backend tests assemble, link and execute it | Verified in GitHub Actions on Linux x86-64 using QBE 1.3; backend tests passed and evidence artifact was generated
| EXT-002/003 | Student-authored scanner, grammar, semantics, IR and QBE lowering | Implemented in project sources; walkthrough required |
| CM-LEX-001..007 | Token names, positions, supported keywords/operators, comments and resource limits | Partial; edge-case lexical acceptance matrix still required |
| CM-SYN-001..005 | Bison grammar and AST nodes for required statements/expressions | Partial; full grammar and recovery tests required; AST has approximate locations, not full spans |
| CM-SEM-001..007 | Function/local scopes, declarations, calls, lvalues, returns, loop control, void-value checks | Partial; type/context and declaration-order edge cases need broader validation |
| CM-IR-001..004 | Student TAC generator with labels, branches, loops, calls and returns | Partial; short-circuit and all control-flow cases need comparison against expected behavior |
CM-CG-001..009 | QBE IL lowering from student TAC and native backend generation | Partial; Linux x86-64 backend pipeline passed, but complete requirement-by-requirement mapping remains
CM-CLI-001..005 | cminorcc, stage flags, output, backend selection, help/version/capabilities and exit codes | Partial; complete option and diagnostic verification remains
| CM-DIA-001..004 | Lexer/parser/semantic/backend errors have category-like prefixes | Partial; full stable categories and related locations remain |
CM-NFR-001..005 | Input limits, timeout-driven malformed-input tests and deterministic behavior | Partial; 100 malformed mutations tested; complete resource-limit and determinism evidence remains
CM-VER-001..006 | Source tests, malformed-input tests and Linux x86-64 backend workflow | Partial; 57 source cases, 100 malformed mutations and successful Linux backend workflow recorded; full evidence ledger review remains
| CM-DEL-001..005 | Source, Makefile, README, user guide, developer report and traceability snapshot | Partial; record actual tool versions/results and student walkthrough |
| OPT-IR-001 | No student optimizer claimed | Optional; not required |

## Local verification record

- Build command: `make` (or direct GCC command in Makefile)
- Source tests: `make test`
- Native backend tests: `make backend-test` (requires Linux x86-64 and QBE)
- Do not report native backend acceptance until `make backend-test` completes without skips and its output is saved.
