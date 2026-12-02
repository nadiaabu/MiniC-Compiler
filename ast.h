
#ifndef AST_H
#define AST_H

typedef struct ASTNode {
    char *kind;
    char *value;
    struct ASTNode *children;
    struct ASTNode *next;
} ASTNode;

ASTNode *ast_create(const char *kind, const char *value);

void ast_add_child(ASTNode *parent, ASTNode *child);

void ast_print(ASTNode *root, int level);

void ast_free(ASTNode *root);

#endif
