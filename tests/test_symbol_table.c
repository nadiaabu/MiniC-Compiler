
#include <stdio.h>
#include "symbol_table.h"

int main(void)
{
    SymbolTable table;

    symbol_table_init(&table);

    printf("Test 1: Insert variable\n");
    printf("%s\n",
           symbol_insert(&table, "x", "int", 1)
               ? "PASS" : "FAIL");

    printf("\nTest 2: Duplicate variable in same scope\n");
    printf("%s\n",
           !symbol_insert(&table, "x", "int", 2)
               ? "PASS" : "FAIL");

    printf("\nTest 3: Enter inner scope\n");
    symbol_enter_scope(&table);

    printf("%s\n",
           symbol_insert(&table, "x", "int", 3)
               ? "PASS" : "FAIL");

    printf("\nTest 4: Lookup variable\n");
    printf("%s\n",
           symbol_lookup(&table, "x") != NULL
               ? "PASS" : "FAIL");

    printf("\nTest 5: Exit inner scope\n");
    symbol_exit_scope(&table);

    printf("%s\n",
           symbol_lookup(&table, "x") != NULL
               ? "PASS" : "FAIL");

    symbol_table_print(&table);

    return 0;
}
