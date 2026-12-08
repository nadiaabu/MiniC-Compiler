
# QBE Setup for Linux x86-64

## Required Environment

The native backend requires QBE 1.3 with the `amd64_sysv` target.

The verified GitHub Actions environment is:

- Operating system: Ubuntu 24.04
- Architecture: Linux x86-64
- QBE release: 1.3
- QBE target: amd64_sysv

An ARM64 Ubuntu environment does not demonstrate the required Linux x86-64 backend.

## Install QBE 1.3

The project workflow downloads the official QBE 1.3 release archive and verifies its SHA-256 checksum before building it.

```bash
curl -fsSLO https://c9x.me/compile/release/qbe-1.3.tar.xz

echo "d587905d620dc5e1d2bfa7c2cc642b9b837aa89a3188c6e37b53d756cf66e320  qbe-1.3.tar.xz" | sha256sum -c -

tar -xf qbe-1.3.tar.xz

make -C qbe-1.3

sudo install -m 0755 qbe-1.3/qbe /usr/local/bin/qbe

qbe -h
```

The checksum verification must report `OK` before building QBE.

## Verify the Environment

Record the environment and tool versions:

```bash
uname -a
gcc --version
make --version
python3 --version
qbe -h
```

The QBE 1.3 release archive and its verified checksum establish the QBE source version.

## Build and Test the Compiler

From the project root directory, run each command separately:

```bash
make clean
make
make test
make backend-test
```

The backend test must complete without a `SKIP` message.

It verifies the native backend pipeline on Linux x86-64, including generated assembly, object files and executable output.

## Backend Pipeline

The compiler uses the following stages:

1. MiniC source processing
2. Student-generated intermediate representation (TAC)
3. QBE IL generation
4. QBE assembly generation for `amd64_sysv`
5. Assembly and object generation
6. Executable linking and execution

## Important Note

GCC or Clang must not compile the original `.cm` source directly.

The system compiler is used only for assembling generated assembly and linking generated object files.

## Upstream References

- QBE project: https://github.com/8l/qbe
- Official QBE release: https://c9x.me/compile/
- QBE IL documentation: https://c9x.me/compile/doc/il.html
