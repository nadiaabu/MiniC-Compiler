
#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#define MAX_SYMBOLS 2048
#define MAX_NAME_LENGTH 256

typedef struct
{
    char name[MAX_NAME_LENGTH];
    char type[32];
    int scope_level;
    int line;
    int active;
} Symbol;

typedef struct
{
    Symbol symbols[MAX_SYMBOLS];
    int count;
    int current_scope;
} SymbolTable;

void symbol_table_init(SymbolTable *table);
void symbol_enter_scope(SymbolTable *table);
void symbol_exit_scope(SymbolTable *table);

int symbol_insert(
    SymbolTable *table,
    const char *name,
    const char *type,
    int line
);

Symbol *symbol_lookup(SymbolTable *table, const char *name);

void symbol_table_print(const SymbolTable *table);

#endif
