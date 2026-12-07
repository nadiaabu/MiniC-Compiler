#ifndef AST_H
#define AST_H

typedef struct ASTNode
{
    char *kind;
    char *value;
    int line;
    int column;
    struct ASTNode *first_child;
    struct ASTNode *next_sibling;
} ASTNode;

#endif