# QBE Setup for Linux x86-64

The native backend requires the QBE `amd64_sysv` target. The project driver invokes QBE with the documented `-t` target and `-o` output options.

1. Use a Linux x86-64 environment. An ARM64 Ubuntu VM does not demonstrate the required target.
2. Obtain the QBE release required by the course SRS (reference release 1.3; if another QBE release is used, record its version and compatibility evidence).
3. Build QBE using the upstream build instructions. The upstream project builds with `make` and supports `make install`.
4. Ensure `qbe` is available on `PATH`:

```bash
qbe -h
Check and record the installed QBE version and its source before running the backend tests. The backend must be compatible with the QBE 1.3 release required by the SRS.

Record the Linux distribution, architecture, QBE version, GCC version and GNU Make version in the verification report.
```

5. From this project folder, run:

```bash
make clean
make
make test
make backend-test
```

The backend test must complete without a `SKIP` message. It demonstrates `.ssa -> .s -> .o -> executable` on Linux x86-64.

Upstream references:

- QBE project: https://github.com/8l/qbe
- QBE IL documentation: https://c9x.me/compile/doc/il.html

Do not use GCC or Clang to compile the original `.cm` source. The system compiler is used only to assemble generated `.s` and link generated `.o` files.
