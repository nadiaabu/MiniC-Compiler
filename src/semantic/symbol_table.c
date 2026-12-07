
#include <stdio.h>
#include <string.h>
#include "symbol_table.h"

void symbol_table_init(SymbolTable *table)
{
    table->count = 0;
    table->current_scope = 0;
}

void symbol_enter_scope(SymbolTable *table)
{
    table->current_scope++;
}

void symbol_exit_scope(SymbolTable *table)
{
    int i;

    if (table->current_scope == 0)
        return;

    for (i = table->count - 1; i >= 0; i--)
    {
        if (table->symbols[i].scope_level == table->current_scope)
            table->symbols[i].active = 0;
    }

    table->current_scope--;
}

int symbol_insert(
    SymbolTable *table,
    const char *name,
    const char *type,
    int line)
{
    int i;

    for (i = table->count - 1; i >= 0; i--)
    {
        Symbol *symbol = &table->symbols[i];

        if (symbol->active &&
            symbol->scope_level == table->current_scope &&
            strcmp(symbol->name, name) == 0)
        {
            return 0;
        }
    }

    if (table->count >= MAX_SYMBOLS)
        return 0;

    Symbol *symbol = &table->symbols[table->count++];

    snprintf(symbol->name, MAX_NAME_LENGTH, "%s", name);
    snprintf(symbol->type, sizeof(symbol->type), "%s", type);

    symbol->scope_level = table->current_scope;
    symbol->line = line;
    symbol->active = 1;

    return 1;
}

Symbol *symbol_lookup(SymbolTable *table, const char *name)
{
    int i;

    for (i = table->count - 1; i >= 0; i--)
    {
        Symbol *symbol = &table->symbols[i];

        if (symbol->active &&
            strcmp(symbol->name, name) == 0)
        {
            return symbol;
        }
    }

    return NULL;
}


void symbol_table_print(const SymbolTable *table)
{
    int i;

    printf("\n========== SYMBOL TABLE ==========\n");
    printf("%-20s %-12s %-10s %-10s\n",
           "Name", "Type", "Scope", "Line");

    for (i = 0; i < table->count; i++)
    {
        const Symbol *symbol = &table->symbols[i];

        printf("%-20s %-12s %-10d %-10d\n",
               symbol->name,
               symbol->type,
               symbol->scope_level,
               symbol->line);
    }
}
