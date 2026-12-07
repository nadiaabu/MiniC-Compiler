
#include <stdio.h>
#include "function_table.h"

int main(void)
{
    FunctionTable table;

    function_table_init(&table);

    printf("Test 1: Insert function declaration\n");
    printf("%s\n",
           function_insert(&table, "add", "int", 2, 0)
               ? "PASS" : "FAIL");

    printf("\nTest 2: Lookup function\n");
    printf("%s\n",
           function_lookup(&table, "add") != NULL
               ? "PASS" : "FAIL");

    printf("\nTest 3: Update function definition\n");
    printf("%s\n",
           function_insert(&table, "add", "int", 2, 1)
               ? "PASS" : "FAIL");

    printf("\nTest 4: Reject duplicate definition\n");
    printf("%s\n",
           !function_insert(&table, "add", "int", 2, 1)
               ? "PASS" : "FAIL");

    printf("\nTest 5: Reject mismatched parameters\n");
    printf("%s\n",
           !function_insert(&table, "add", "int", 3, 1)
               ? "PASS" : "FAIL");

    function_table_print(&table);

    return 0;
}
