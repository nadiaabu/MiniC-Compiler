#ifndef QBE_H
#define QBE_H

#include <stdio.h>
#include "ast.h"

/* Generate the student TAC first, then lower that IR to QBE IL. */
int qbe_generate(ASTNode *root, FILE *out);

#endif
