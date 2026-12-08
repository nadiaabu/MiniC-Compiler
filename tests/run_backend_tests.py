
#!/usr/bin/env python3
import pathlib
import platform
import shutil
import subprocess

ROOT = pathlib.Path(__file__).resolve().parents[1]
BIN = ROOT / "cminorcc"

CASES = {
    "function_definition.cm": 30,
    "nested_calls.cm": 5,
    "unary_operators.cm": 5,
    "control_flow.cm": 5,
    "recursive_factorial.cm": 120,
    "mutual_recursion.cm": 1,
    "void_function.cm": 0,
    "short_circuit_and.cm": 0,
    "short_circuit_or.cm": 0,
    "for_empty_condition.cm": 0,
    "nested_shadowing.cm": 7,
    "while_continue.cm": 5,
    "six_parameters.cm": 21,
    "assignment_chain.cm": 10,
    "if_else.cm": 2,
    "for_local_scope_valid.cm": 3,
    "valid_assignment.cm": 10,
    "valid_break.cm": 0,
    "valid_continue.cm": 0,
}


def run(args, timeout=10):
    return subprocess.run(
        args,
        cwd=ROOT,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        timeout=timeout
    )


def main():
    if platform.system() != "Linux" or platform.machine() not in ("x86_64", "amd64"):
        print("BLOCKED: backend acceptance must be run on Linux x86-64.")
        return 77

    if not shutil.which("qbe"):
        print("BLOCKED: QBE executable not found.")
        return 77

    if not shutil.which("gcc"):
        raise RuntimeError("gcc is required to assemble and link generated files")

    tmp = ROOT / "artifacts" / "backend"

    if tmp.exists():
        shutil.rmtree(tmp)

    tmp.mkdir(parents=True, exist_ok=True)

    for filename, expected in CASES.items():
        source = ROOT / "tests" / filename

        if filename == "function_definition.cm":
            ssa = tmp / "function_definition.ssa"

            ir_result = run([
                str(BIN),
                "--backend=qbe",
                "--emit-backend-ir",
                str(source),
                "-o",
                str(ssa)
            ])

            if ir_result.returncode != 0:
                raise RuntimeError(
                    "QBE IL generation failed: "
                    + ir_result.stderr.decode(errors="replace")
                )

            if not ssa.is_file() or ssa.stat().st_size == 0:
                raise RuntimeError("QBE IL evidence missing")

            ssa_asm = tmp / "function_definition_from_ssa.s"

            translated = run([
                "qbe",
                "-t",
                "amd64_sysv",
                "-o",
                str(ssa_asm),
                str(ssa)
            ])

            if translated.returncode != 0:
                raise RuntimeError(
                    "QBE IL translation failed: "
                    + translated.stderr.decode(errors="replace")
                )

            if not ssa_asm.is_file() or ssa_asm.stat().st_size == 0:
                raise RuntimeError("Assembly from QBE IL missing")

        asm = tmp / (source.stem + ".s")
        obj = tmp / (source.stem + ".o")
        exe = tmp / source.stem

        compiled = run([
            str(BIN),
            "--backend=qbe",
            str(source),
            "-o",
            str(asm)
        ])

        if compiled.returncode != 0:
            raise RuntimeError(
                f"compiler failed for {filename}: "
                f"{compiled.stderr.decode(errors='replace')}"
            )

        if not asm.is_file() or asm.stat().st_size == 0:
            raise RuntimeError(f"assembly missing for {filename}")

        assembled = run([
            "gcc",
            "-c",
            str(asm),
            "-o",
            str(obj)
        ])

        if assembled.returncode != 0:
            raise RuntimeError(
                f"assembler failed for {filename}: "
                f"{assembled.stderr.decode(errors='replace')}"
            )

        linked = run([
            "gcc",
            str(obj),
            "-o",
            str(exe)
        ])

        if linked.returncode != 0:
            raise RuntimeError(
                f"link failed for {filename}: "
                f"{linked.stderr.decode(errors='replace')}"
            )

        executed = run([str(exe)])

        if executed.returncode != expected:
            raise RuntimeError(
                f"{filename}: expected process status {expected}, "
                f"got {executed.returncode}"
            )

        print(
            f"PASS {filename}: .s -> .o -> executable "
            f"(status {expected})"
        )

    print(f"PASS: {len(CASES)} end-to-end Linux x86-64 backend cases")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (RuntimeError, subprocess.TimeoutExpired) as exc:
        print(f"FAIL: {exc}", file=__import__("sys").stderr)
        raise SystemExit(1)
