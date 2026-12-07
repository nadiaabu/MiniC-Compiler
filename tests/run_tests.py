#!/usr/bin/env python3
import glob
import os
import pathlib
import subprocess
import tempfile
import shutil

ROOT = pathlib.Path(__file__).resolve().parents[1]
BIN = ROOT / "cminorcc"
TESTS = ROOT / "tests"

POSITIVE = {
    "control_flow.cm", "function_definition.cm", "function_prototype.cm",
    "nested_scope.cm", "valid_assignment.cm", "valid_break.cm", "valid_continue.cm",
    "arithmetic_precedence.cm", "recursive_factorial.cm", "mutual_recursion.cm",
    "void_function.cm", "short_circuit_and.cm", "short_circuit_or.cm",
    "for_empty_condition.cm", "nested_shadowing.cm", "while_continue.cm",
    "six_parameters.cm", "assignment_chain.cm", "if_else.cm",
    "for_local_scope_valid.cm", "parenthesized_lvalue.cm", "nested_calls.cm",
    "unary_operators.cm",
}


def run(args, timeout=5):
    return subprocess.run(args, cwd=ROOT, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, timeout=timeout)


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def main():
    cases = sorted(TESTS.glob("*.cm"))
    require(len(cases) >= 50, f"Expected at least 50 source cases, found {len(cases)}")
    passed = 0
    for source in cases:
        expected_success = source.name in POSITIVE
        result = run([str(BIN), "--check", str(source)])
        actual_success = result.returncode == 0
        require(actual_success == expected_success,
                f"{source.name}: expected {'success' if expected_success else 'failure'}, "
                f"got {result.returncode}\nstdout={result.stdout.decode(errors='replace')}\n"
                f"stderr={result.stderr.decode(errors='replace')}")
        passed += 1

    # Deterministic stage/CLI smoke tests.
    checks = [
        ("--dump-tokens", "IDENTIFIER"),
        ("--dump-ast", "FunctionDefinition: add"),
        ("--dump-symbols", "FUNCTION TABLE"),
        ("--dump-ir", "function int add"),
        ("--emit-backend-ir", "call $add(w 10, w 20)"),
    ]
    sample = TESTS / "function_definition.cm"
    for flag, expected in checks:
        result = run([str(BIN), flag, str(sample)])
        require(result.returncode == 0, f"{flag} failed: {result.stderr.decode(errors='replace')}")
        require(expected in result.stdout.decode(errors='replace'), f"{flag} output missing {expected!r}")
        passed += 1

    short_ir = run([str(BIN), "--dump-ir", str(TESTS / "short_circuit_and.cm")])
    short_text = short_ir.stdout.decode(errors="replace")
    require(short_ir.returncode == 0 and
            short_text.find("ifFalse 0 goto") < short_text.find("x_0 = 1"),
            "Student TAC does not preserve short-circuit evaluation order")
    passed += 1

    for source_name, expected in [
        ("short_circuit_and.cm", "jnz"),
        ("control_flow.cm", "jnz"),
        ("recursive_factorial.cm", "call $fact(w"),
        ("six_parameters.cm", "w %arg5"),
    ]:
        result = run([str(BIN), "--emit-backend-ir", str(TESTS / source_name)])
        require(result.returncode == 0 and expected in result.stdout.decode(errors='replace'),
                f"QBE lowering check failed for {source_name}")
        passed += 1

    with tempfile.TemporaryDirectory(prefix="cminor-stage-") as tmp:
        ssa_path = pathlib.Path(tmp) / "stage.ssa"
        result = run([str(BIN), "--emit-backend-ir", str(sample), "-o", str(ssa_path)])
        require(result.returncode == 0 and "call $add(w 10, w 20)" in ssa_path.read_text(),
                "--emit-backend-ir -o did not write QBE IL")
        passed += 1

    if not shutil.which("qbe"):
        with tempfile.TemporaryDirectory(prefix="cminor-atomic-") as tmp:
            old_asm = pathlib.Path(tmp) / "preserve.s"
            old_asm.write_text("PREVIOUS_ASSEMBLY\n")
            result = run([str(BIN), str(sample), "-o", str(old_asm)])
            require(result.returncode != 0 and old_asm.read_text() == "PREVIOUS_ASSEMBLY\n",
                    "Failed backend must preserve an existing assembly destination")
            passed += 1

    misuse = run([str(BIN), "--check", "--dump-ast", str(sample)])
    require(misuse.returncode == 2, "Mutually exclusive stage flags must return command status 2")
    passed += 1

    for flag, expected in [
        ("--help", "Usage: cminorcc"),
        ("--version", "C Minor Compiler 1.0"),
        ("--capabilities", "Linux x86-64"),
    ]:
        result = run([str(BIN), flag])
        require(result.returncode == 0 and expected in result.stdout.decode(errors='replace'),
                f"{flag} did not report expected information")
        passed += 1

    unsupported = run([str(BIN), "--backend=llvm", str(sample)])
    require(unsupported.returncode == 2, "Unimplemented LLVM backend must be rejected")
    passed += 1
    invalid_output_option = run([str(BIN), "--check", str(sample), "-o", "unused.s"])
    require(invalid_output_option.returncode == 2, "-o must be rejected with --check")
    passed += 1

    # Unit tests for the symbol and function tables.
    with tempfile.TemporaryDirectory(prefix="cminor-unit-") as tmp:
        for name, source, extra in [
            ("symbol", TESTS / "test_symbol_table.c", ["src/semantic/symbol_table.c"]),
            ("function", TESTS / "test_function_table.c", ["src/semantic/function_table.c"]),
        ]:
            exe = pathlib.Path(tmp) / name
            cmd = [os.environ.get("CC", "gcc"), "-std=c11", "-Iinclude", str(source), *extra, "-o", str(exe)]
            built = run(cmd)
            require(built.returncode == 0, f"unit test build failed: {built.stderr.decode(errors='replace')}")
            result = run([str(exe)])
            require(result.returncode == 0 and "FAIL" not in result.stdout.decode(),
                    f"{name} unit test failed")
            passed += 1

    # 100 distinct malformed mutations; every invocation has a 5-second timeout.
    base = sample.read_text()
    with tempfile.TemporaryDirectory(prefix="cminor-mutated-") as tmp:
        for i in range(100):
            mutated = pathlib.Path(tmp) / f"mutated_{i:03d}.cm"
            mutated.write_text(base + f"\n@MALFORMED_{i:03d}\n")
            result = run([str(BIN), "--check", str(mutated)], timeout=5)
            require(result.returncode != 0, f"Malformed mutation {i} was incorrectly accepted")
            passed += 1

    # Resource boundary checks.
    with tempfile.TemporaryDirectory(prefix="cminor-limits-") as tmp:
        too_large = pathlib.Path(tmp) / "too_large.cm"
        too_large.write_text(" " * 32769)
        result = run([str(BIN), "--check", str(too_large)])
        require(result.returncode != 0 and "LIMIT_ERROR" in result.stderr.decode(errors='replace'),
                "Input-size limit was not enforced")
        passed += 1
        too_long = pathlib.Path(tmp) / "too_long.cm"
        too_long.write_text(" " * 2049 + "\n")
        result = run([str(BIN), "--check", str(too_long)])
        require(result.returncode != 0 and "LIMIT_ERROR" in result.stderr.decode(errors='replace'),
                "Line-length limit was not enforced")
        passed += 1

        too_many_tokens = pathlib.Path(tmp) / "too_many_tokens.cm"
        too_many_tokens.write_text("int main(void){" + ";" * 4001 + "return 0;}")
        result = run([str(BIN), "--check", str(too_many_tokens)])
        require(result.returncode != 0 and "LIMIT_ERROR" in result.stderr.decode(errors='replace'),
                "Token-count limit was not enforced")
        passed += 1

        too_deep_blocks = pathlib.Path(tmp) / "too_deep_blocks.cm"
        too_deep_blocks.write_text("int main(void){" + "{" * 16 + "}" * 16 + "return 0;}")
        result = run([str(BIN), "--check", str(too_deep_blocks)])
        require(result.returncode != 0 and "LIMIT_ERROR" in result.stderr.decode(errors='replace'),
                "Block-nesting limit was not enforced")
        passed += 1

        too_deep_expr = pathlib.Path(tmp) / "too_deep_expr.cm"
        too_deep_expr.write_text("int main(void){return " + "(" * 17 + "1" + ")" * 17 + ";}")
        result = run([str(BIN), "--check", str(too_deep_expr)])
        require(result.returncode != 0 and "LIMIT_ERROR" in result.stderr.decode(errors='replace'),
                "Expression-nesting limit was not enforced")
        passed += 1

        too_many_locals = pathlib.Path(tmp) / "too_many_locals.cm"
        declarations = "".join(f"int v{i};" for i in range(65))
        too_many_locals.write_text("int main(void){" + declarations + "return 0;}")
        result = run([str(BIN), "--check", str(too_many_locals)])
        require(result.returncode != 0, "64-local block limit was not enforced")
        passed += 1

        too_many_functions = pathlib.Path(tmp) / "too_many_functions.cm"
        functions = "".join(f"int f{i}(void){{return 0;}}\n" for i in range(32))
        too_many_functions.write_text(functions + "int main(void){return 0;}\n")
        result = run([str(BIN), "--check", str(too_many_functions)])
        require(result.returncode != 0, "32-function limit was not enforced")
        passed += 1

        # Positive boundary cases: values exactly at the documented minima.
        max_locals = pathlib.Path(tmp) / "max_locals.cm"
        declarations = "".join(f"int v{i};" for i in range(64))
        max_locals.write_text("int main(void){" + declarations + "return 0;}")
        result = run([str(BIN), "--check", str(max_locals)])
        require(result.returncode == 0, "Exactly 64 locals in one block should be accepted")
        passed += 1

        max_functions = pathlib.Path(tmp) / "max_functions.cm"
        functions = "".join(f"int f{i}(void){{return 0;}}\n" for i in range(31))
        max_functions.write_text(functions + "int main(void){return 0;}\n")
        result = run([str(BIN), "--check", str(max_functions)])
        require(result.returncode == 0, "Exactly 32 functions should be accepted")
        passed += 1

        max_tokens = pathlib.Path(tmp) / "max_tokens.cm"
        max_tokens.write_text("int main(void){" + ";" * 1990 + "\n" + ";" * 2000 + "return 0;}")
        result = run([str(BIN), "--check", str(max_tokens)])
        require(result.returncode == 0, "Exactly 4000 tokens should be accepted")
        passed += 1

        max_blocks = pathlib.Path(tmp) / "max_blocks.cm"
        max_blocks.write_text("int main(void){" + "{" * 15 + "}" * 15 + "return 0;}")
        result = run([str(BIN), "--check", str(max_blocks)])
        require(result.returncode == 0, "Exactly 16 nested blocks should be accepted")
        passed += 1

        max_parens = pathlib.Path(tmp) / "max_parens.cm"
        max_parens.write_text("int main(void){return " + "(" * 16 + "1" + ")" * 16 + ";}")
        result = run([str(BIN), "--check", str(max_parens)])
        require(result.returncode == 0, "Exactly 16 nested parentheses should be accepted")
        passed += 1

        max_line = pathlib.Path(tmp) / "max_line.cm"
        first_line = "int main(void){"
        max_line.write_text(first_line + " " * (2048 - len(first_line)) + "\nreturn 0;}\n")
        result = run([str(BIN), "--check", str(max_line)])
        require(result.returncode == 0, "A 2048-character source line should be accepted")
        passed += 1

    print(f"PASS: {len(cases)} source cases, 100 malformed mutations, CLI/unit/resource checks ({passed} checks total)")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (RuntimeError, subprocess.TimeoutExpired) as exc:
        print(f"FAIL: {exc}", file=__import__('sys').stderr)
        raise SystemExit(1)
