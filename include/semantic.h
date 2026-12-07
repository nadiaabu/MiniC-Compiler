#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include "symbol_table.h"

int semantic_analyze(ASTNode *root);
int semantic_analyze_ex(ASTNode *root, int print_tables, int print_summary);
void semantic_dump_symbols(void);

#endif