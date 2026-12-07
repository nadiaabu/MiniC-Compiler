CC ?= gcc
BISON ?= bison
PYTHON ?= python3
CPPFLAGS ?= -Iinclude
CFLAGS ?= -D_POSIX_C_SOURCE=200809L -std=c11 -O2 -Wall -Wextra
LDFLAGS ?=

SOURCES = parser.tab.c \
          src/lexer/lexer.c \
          src/semantic/semantic.c \
          src/semantic/symbol_table.c \
          src/semantic/function_table.c \
          src/ir/ir.c \
          src/ir/qbe.c

.PHONY: all clean test backend-test help

all: cminorcc

parser.tab.c: src/parser.y
	$(BISON) -d -o parser.tab.c src/parser.y

parser.tab.h: parser.tab.c
	@test -f parser.tab.h

cminorcc: $(SOURCES) include/ast.h include/lexer.h include/semantic.h include/ir.h include/qbe.h parser.tab.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) $(LDFLAGS) -o $@

test: cminorcc
	$(PYTHON) tests/run_tests.py

backend-test: cminorcc
	$(PYTHON) tests/run_backend_tests.py

clean:
	rm -f cminorcc *.o *.s *.ssa
	rm -f tests/*.s tests/*.o tests/*.ssa

help:
	@echo "make          Build cminorcc"
	@echo "make test     Run source, semantic, CLI and malformed-input tests"
	@echo "make backend-test  Run QBE -> x86-64 assembly -> object -> executable tests"
	@echo "make clean    Remove generated build artifacts"
