
#ifndef FUNCTION_TABLE_H
#define FUNCTION_TABLE_H

#define MAX_FUNCTIONS 100

typedef struct
{
    char name[256];
    char return_type[32];
    int parameter_count;
    int is_defined;
} FunctionSymbol;

typedef struct
{
    FunctionSymbol functions[MAX_FUNCTIONS];
    int count;
} FunctionTable;

void function_table_init(FunctionTable *table);

int function_insert(
    FunctionTable *table,
    const char *name,
    const char *return_type,
    int parameter_count,
    int is_defined
);

FunctionSymbol *function_lookup(
    FunctionTable *table,
    const char *name
);

void function_table_print(const FunctionTable *table);

#endif
