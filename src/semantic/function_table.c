
#include <stdio.h>
#include <string.h>

#include "function_table.h"

void function_table_init(FunctionTable *table)
{
    table->count = 0;
}

int function_insert(
    FunctionTable *table,
    const char *name,
    const char *return_type,
    int parameter_count,
    int is_defined)
{
    int i;

    for (i = 0; i < table->count; i++)
    {
        FunctionSymbol *function = &table->functions[i];

        if (strcmp(function->name, name) == 0)
        {
            if (strcmp(function->return_type, return_type) != 0 ||
                function->parameter_count != parameter_count)
                return 0;

            if (is_defined && function->is_defined)
                return 0;

            if (is_defined)
                function->is_defined = 1;

            return 1;
        }
    }

    if (table->count >= MAX_FUNCTIONS)
        return 0;

    FunctionSymbol *function = &table->functions[table->count++];

    snprintf(function->name, sizeof(function->name), "%s", name);
    snprintf(function->return_type, sizeof(function->return_type),
             "%s", return_type);

    function->parameter_count = parameter_count;
    function->is_defined = is_defined;

    return 1;
}

FunctionSymbol *function_lookup(
    FunctionTable *table,
    const char *name)
{
    int i;

    for (i = 0; i < table->count; i++)
    {
        if (strcmp(table->functions[i].name, name) == 0)
            return &table->functions[i];
    }

    return NULL;
}

void function_table_print(const FunctionTable *table)
{
    int i;

    printf("\n========== FUNCTION TABLE ==========\n");
    printf("%-20s %-12s %-12s %-10s\n",
           "Name", "Return Type", "Parameters", "Defined");

    for (i = 0; i < table->count; i++)
    {
        const FunctionSymbol *function = &table->functions[i];

        printf("%-20s %-12s %-12d %-10s\n",
               function->name,
               function->return_type,
               function->parameter_count,
               function->is_defined ? "Yes" : "No");
    }
}
