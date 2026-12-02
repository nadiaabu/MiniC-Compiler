#ifndef TAC_H
#define TAC_H

#include "ast.h"

typedef struct TAC {
    char *result;
    char *arg1;
    char *op;
    char *arg2;
    struct TAC *next;
} TAC;

TAC *tac_generate(ASTNode *root);
TAC *tac_optimize(TAC *code);
void tac_print(TAC *code);
void tac_free(TAC *code);

#endif