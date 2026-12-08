
# SRS Requirement Traceability Ledger

This ledger maps compulsory SRS requirements to implementation evidence and verification results. PASS indicates that the specific recorded verification succeeded; it does not imply complete SRS acceptance.

| SRS Requirement | Verification / Evidence | Expected Result | Observed Result | Status |
|---|---|---|---|---|
| CM-SCP-001/002 | Source inspection and `make test` | Lexer, parser, AST and semantic analysis work | 57 source cases passed; complete individual requirement mapping remains pending | PARTIAL |
| CM-SCP-003 | Source inspection and lexical tests | One source file is processed without preprocessing | Driver supports `.cm` input; directive coverage needs review | PARTIAL |
| CM-SCP-004/006 | GitHub Actions Linux x86-64 backend test | QBE generates assembly and executable pipeline works | QBE 1.3 workflow passed; backend evidence artifact generated | PASS - workflow |
| EXT-002/003 | Source inspection and student walkthrough | Student-authored compiler stages are identifiable | Implementation exists; student walkthrough pending | PARTIAL |
| CM-LEX-001..007 | Lexer source and lexical test cases | Required tokens, locations, comments and limits work | 57 source cases passed; full edge-case matrix not separately recorded | PARTIAL |
| CM-SYN-001..005 | Grammar, AST source and parser tests | Required grammar and AST behavior work | Parser tests exist; full grammar and recovery evidence pending | PARTIAL |
| CM-SEM-001..007 | Semantic source and semantic tests | Scope, type, declaration and function rules work | Semantic tests exist; complete edge-case evidence pending | PARTIAL |
| CM-IR-001..004 | TAC source and `--dump-ir` inspection | Student IR represents required operations and control flow | TAC implementation exists; complete behavior comparison pending | PARTIAL |
| CM-CG-001..009 | QBE lowering and Linux backend test | Student IR lowers to QBE IL and executable output | Linux x86-64 backend pipeline passed; full requirement mapping pending | PARTIAL |
| CM-CLI-001..005 | CLI tests and help/version inspection | Required command-line options work | CLI tests exist; complete option matrix pending | PARTIAL |
| CM-DIA-001..004 | Negative tests and diagnostic inspection | Stable diagnostic categories and source locations | Error handling exists; complete diagnostic matrix pending | PARTIAL |
| CM-NFR-001..005 | Resource and malformed-input tests | Limits, timeouts and deterministic behavior meet SRS | 100 malformed mutations tested; remaining limits and determinism evidence pending | PARTIAL |
| CM-VER-001..006 | `make test`, `make backend-test`, GitHub Actions | Reproducible verification and evidence for every requirement | 57 source cases, 100 malformed mutations and successful Linux backend workflow recorded; full evidence review pending | PARTIAL |
| CM-DEL-001..005 | Repository and documentation inspection | Source, guides, reports and output evidence are included | Source and documentation exist; complete deliverable audit pending | PARTIAL |

## Recorded Test Results

- Source test cases: 57 passed.
- Malformed input mutations: 100 tested.
- Linux x86-64 backend workflow: passed in GitHub Actions.
- QBE release: 1.3; official archive checksum verified by the workflow.
- Backend evidence: generated in the `linux-x86-64-backend-evidence` artifact.

## Remaining Verification

- Record exact GCC, Bison, GNU Make and Python versions.
- Inspect the latest backend artifact and confirm its required contents.
- Complete the individual compulsory requirement evidence review.
- Confirm all required SRS output evidence files are retained.
- Complete the student implementation walkthrough.

## Final Note

The successful backend workflow verifies the tested Linux x86-64 compilation pipeline. It does not establish full SRS acceptance. Requirements marked PARTIAL still need the evidence and verification described above.
