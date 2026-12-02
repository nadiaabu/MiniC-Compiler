
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

static char *copy_string(const char *text)
{
    if (text == NULL)
        return NULL;

    char *copy = malloc(strlen(text) + 1);

    if (copy == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }

    strcpy(copy, text);
    return copy;
}

ASTNode *ast_create(const char *kind, const char *value)
{
    ASTNode *node = malloc(sizeof(ASTNode));

    if (node == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }

    node->kind = copy_string(kind);
    node->value = copy_string(value);
    node->children = NULL;
    node->next = NULL;

    return node;
}

void ast_add_child(ASTNode *parent, ASTNode *child)
{
    if (parent == NULL || child == NULL)
        return;

    if (parent->children == NULL) {
        parent->children = child;
        return;
    }

    ASTNode *current = parent->children;

    while (current->next != NULL)
        current = current->next;

    current->next = child;
}

void ast_print(ASTNode *root, int level)
{
    if (root == NULL)
        return;

    for (int i = 0; i < level; i++)
        printf("  ");

    printf("%s", root->kind);

    if (root->value != NULL)
        printf(": %s", root->value);

    printf("\n");

    ASTNode *child = root->children;

    while (child != NULL) {
        ast_print(child, level + 1);
        child = child->next;
    }
}

void ast_free(ASTNode *root)
{
    if (root == NULL)
        return;

    ASTNode *child = root->children;

    while (child != NULL) {
        ASTNode *next_child = child->next;
        ast_free(child);
        child = next_child;
    }

    free(root->kind);
    free(root->value);
    free(root);
}
