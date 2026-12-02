
#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

typedef struct Symbol {
    char *name;
    char *type;
    struct Symbol *next;
} Symbol;

typedef struct Scope {
    Symbol *symbols;
    struct Scope *parent;
} Scope;

void symbol_table_init(void);
void symbol_table_enter_scope(void);
void symbol_table_exit_scope(void);

int symbol_table_insert(const char *name, const char *type);
const char *symbol_table_lookup(const char *name);

void symbol_table_destroy(void);

#endif
