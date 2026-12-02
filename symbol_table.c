
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symbol_table.h"

static Scope *current_scope = NULL;

static char *copy_text(const char *text)
{
    char *copy = malloc(strlen(text) + 1);

    if (copy == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }

    strcpy(copy, text);
    return copy;
}

void symbol_table_init(void)
{
    current_scope = malloc(sizeof(Scope));

    if (current_scope == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }

    current_scope->symbols = NULL;
    current_scope->parent = NULL;
}

void symbol_table_enter_scope(void)
{
    Scope *new_scope = malloc(sizeof(Scope));

    if (new_scope == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }

    new_scope->symbols = NULL;
    new_scope->parent = current_scope;
    current_scope = new_scope;
}

void symbol_table_exit_scope(void)
{
    if (current_scope == NULL)
        return;

    Symbol *symbol = current_scope->symbols;

    while (symbol != NULL) {
        Symbol *next = symbol->next;

        free(symbol->name);
        free(symbol->type);
        free(symbol);

        symbol = next;
    }

    Scope *old_scope = current_scope;
    current_scope = current_scope->parent;

    free(old_scope);
}

int symbol_table_insert(const char *name, const char *type)
{
    if (current_scope == NULL)
        return 0;

    Symbol *current = current_scope->symbols;

    while (current != NULL) {
        if (strcmp(current->name, name) == 0)
            return 0;

        current = current->next;
    }

    Symbol *new_symbol = malloc(sizeof(Symbol));

    if (new_symbol == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }

    new_symbol->name = copy_text(name);
    new_symbol->type = copy_text(type);
    new_symbol->next = current_scope->symbols;

    current_scope->symbols = new_symbol;

    return 1;
}

const char *symbol_table_lookup(const char *name)
{
    Scope *scope = current_scope;

    while (scope != NULL) {
        Symbol *symbol = scope->symbols;

        while (symbol != NULL) {
            if (strcmp(symbol->name, name) == 0)
                return symbol->type;

            symbol = symbol->next;
        }

        scope = scope->parent;
    }

    return NULL;
}

void symbol_table_destroy(void)
{
    while (current_scope != NULL)
        symbol_table_exit_scope();
}
