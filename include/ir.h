
#ifndef IR_H
#define IR_H

#include <stdio.h>
#include "ast.h"

void ir_generate(ASTNode *root);
int ir_generate_to_file(ASTNode *root, FILE *out);

#endif
