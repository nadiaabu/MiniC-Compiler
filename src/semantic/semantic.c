
#include <stdio.h>
#include <string.h>

#include "semantic.h"
#include "function_table.h"

static int error_count = 0;
static int loop_depth = 0;
static SymbolTable last_symbols;
static FunctionTable last_functions;
static int have_last_tables = 0;

static void report_error(const char *message, const char *name)
{
    fprintf(stderr, "Semantic Error: %s '%s'\n", message, name);
    error_count++;
}

static int count_parameters(ASTNode *parameters)
{
    ASTNode *parameter;
    int count = 0;

    if (parameters == NULL || parameters->value != NULL)
        return 0;

    if (parameters->first_child == NULL)
        return 0;

    parameter = parameters->first_child->first_child;

    while (parameter != NULL)
    {
        count++;
        parameter = parameter->next_sibling;
    }

    return count;
}

static int count_arguments(ASTNode *arguments)
{
    ASTNode *argument;
    int count = 0;

    if (arguments == NULL)
        return 0;

    argument = arguments->first_child;

    while (argument != NULL)
    {
        count++;
        argument = argument->next_sibling;
    }

    return count;
}

static void register_functions(
    ASTNode *root,
    FunctionTable *functions)
{
    ASTNode *external_list;
    ASTNode *external;

    if (root == NULL)
        return;

    external_list = root->first_child;

    if (external_list == NULL)
        return;

    external = external_list->first_child;

    while (external != NULL)
    {
        if (strcmp(external->kind, "FunctionDefinition") == 0 ||
            strcmp(external->kind, "FunctionDeclaration") == 0)
        {
            ASTNode *return_type = external->first_child;
            ASTNode *parameters = return_type
                                      ? return_type->next_sibling
                                      : NULL;

            int is_defined =
                strcmp(external->kind, "FunctionDefinition") == 0;

            if (return_type != NULL && parameters != NULL)
            {
                if (count_parameters(parameters) > 6)
                {
                    report_error("Function exceeds six parameters", external->value);
                    external = external->next_sibling;
                    continue;
                }
                if (!function_insert(
                        functions,
                        external->value,
                        return_type->value,
                        count_parameters(parameters),
                        is_defined))
                {
                    report_error(
                        "Conflicting or duplicate function",
                        external->value);
                }
            }
        }

        external = external->next_sibling;
    }
}

static int declared_before(ASTNode *external_list, const char *name,
                           ASTNode *current_function)
{
    for (ASTNode *e = external_list ? external_list->first_child : NULL;
         e && e != current_function; e = e->next_sibling)
    {
        if ((strcmp(e->kind, "FunctionDeclaration") == 0 ||
             strcmp(e->kind, "FunctionDefinition") == 0) &&
            e->value && strcmp(e->value, name) == 0)
            return 1;
    }
    return current_function && current_function->value &&
           strcmp(current_function->value, name) == 0;
}

static void check_call_order_in_node(ASTNode *node, ASTNode *external_list,
                                     ASTNode *current_function,
                                     FunctionTable *functions)
{
    if (!node) return;
    if (strcmp(node->kind, "FunctionCall") == 0 &&
        function_lookup(functions, node->value) != NULL &&
        !declared_before(external_list, node->value, current_function))
        report_error("Function used before declaration", node->value);
    for (ASTNode *c = node->first_child; c; c = c->next_sibling)
        check_call_order_in_node(c, external_list, current_function, functions);
}

static void check_function_call_order(ASTNode *external_list,
                                      FunctionTable *functions)
{
    for (ASTNode *e = external_list ? external_list->first_child : NULL;
         e; e = e->next_sibling)
    {
        if (strcmp(e->kind, "FunctionDefinition") == 0)
        {
            ASTNode *return_type = e->first_child;
            ASTNode *parameters = return_type ? return_type->next_sibling : NULL;
            ASTNode *body = parameters ? parameters->next_sibling : NULL;
            check_call_order_in_node(body, external_list, e, functions);
        }
    }
}

static void check_function_definitions(FunctionTable *functions)
{
    int i;

    for (i = 0; i < functions->count; i++)
    {
        FunctionSymbol *function = &functions->functions[i];

        if (!function->is_defined)
        {
            report_error(
                "Function declared but not defined",
                function->name);
        }
    }
}

static void check_main_function(FunctionTable *functions)
{
    FunctionSymbol *main_function =
        function_lookup(functions, "main");

    if (main_function == NULL)
    {
        report_error("Missing required function", "main");
        return;
    }

    if (strcmp(main_function->return_type, "int") != 0 ||
        main_function->parameter_count != 0 ||
        !main_function->is_defined)
    {
        report_error("Invalid main function signature", "main");
    }
}

static int has_required_final_return(ASTNode *function_body)
{
    ASTNode *items = function_body && function_body->first_child
                         ? function_body->first_child : NULL;
    ASTNode *last = items ? items->first_child : NULL;
    if (!last) return 0;
    while (last->next_sibling) last = last->next_sibling;
    return strcmp(last->kind, "ReturnStatement") == 0 &&
           last->first_child != NULL;
}


static void check_return_expression_type(
    ASTNode *node,
    const char *expected_type,
    FunctionTable *functions)
{
    if (node == NULL)
        return;

    if (strcmp(node->kind, "FunctionCall") == 0)
    {
        FunctionSymbol *function =
            function_lookup(functions, node->value);

        if (function != NULL &&
            strcmp(function->return_type, expected_type) != 0)
        {
            report_error(
                "Return type mismatch in function call",
                node->value);
        }

        return;
    }

    if (strcmp(node->kind, "IntegerLiteral") == 0 ||
        strcmp(node->kind, "Identifier") == 0)
    {
        return;
    }

    ASTNode *child = node->first_child;

    while (child != NULL)
    {
        check_return_expression_type(
            child,
            expected_type,
            functions);

        child = child->next_sibling;
    }
}

static void check_return_types(
    ASTNode *node,
    const char *return_type,
    FunctionTable *functions)
{
    while (node != NULL)
    {
        if (strcmp(node->kind, "ReturnStatement") == 0)
        {
            ASTNode *expression = node->first_child;

            if (strcmp(return_type, "int") == 0 &&
                expression == NULL)
            {
                report_error(
                    "Missing return value in function",
                    return_type);
            }
            else if (strcmp(return_type, "void") == 0 &&
                     expression != NULL)
            {
                report_error(
                    "Void function cannot return a value",
                    return_type);
            }
            else if (strcmp(return_type, "int") == 0 &&
                     expression != NULL)
            {
                check_return_expression_type(
                    expression,
                    return_type,
                    functions);
            }
        }

        check_return_types(
            node->first_child,
            return_type,
            functions);

        node = node->next_sibling;
    }
}

static void check_value_context(ASTNode *node, FunctionTable *functions)
{
    if (!node) return;
    if (strcmp(node->kind, "FunctionCall") == 0)
    {
        FunctionSymbol *function = function_lookup(functions, node->value);
        if (function && strcmp(function->return_type, "void") == 0)
            report_error("Void function result used as a value", node->value);
        ASTNode *args = node->first_child;
        for (ASTNode *arg = args ? args->first_child : NULL; arg; arg = arg->next_sibling)
            check_value_context(arg, functions);
        return;
    }
    for (ASTNode *c = node->first_child; c; c = c->next_sibling)
        check_value_context(c, functions);
}

static ASTNode *unwrap_parentheses(ASTNode *node)
{
    while (node && strcmp(node->kind, "ParenthesizedExpression") == 0)
        node = node->first_child;
    return node;
}

static int is_modifiable_lvalue(ASTNode *node)
{
    node = unwrap_parentheses(node);
    return node && strcmp(node->kind, "Identifier") == 0;
}

static void check_expression(
    ASTNode *node,
    SymbolTable *symbols,
    FunctionTable *functions)
{
    ASTNode *child;

    if (node == NULL)
        return;

    if (strcmp(node->kind, "Identifier") == 0)
    {
        if (symbol_lookup(symbols, node->value) == NULL)
            report_error("Undeclared variable", node->value);

        return;
    }

    if (strcmp(node->kind, "Assignment") == 0)
    {
        ASTNode *left = node->first_child;
        ASTNode *right = left ? left->next_sibling : NULL;

        if (!is_modifiable_lvalue(left))
        {
            report_error("Invalid assignment target", "assignment");
        }

        check_expression(left, symbols, functions);
        check_expression(right, symbols, functions);
        return;
    }

    if (strcmp(node->kind, "FunctionCall") == 0)
    {
        FunctionSymbol *function =
            function_lookup(functions, node->value);

        ASTNode *arguments = node->first_child;

        if (function == NULL)
        {
            report_error("Undeclared function", node->value);
        }
        else if (function->parameter_count !=
                 count_arguments(arguments))
        {
            report_error("Incorrect argument count", node->value);
        }

        check_expression(arguments, symbols, functions);
        return;
    }

    child = node->first_child;

    while (child != NULL)
    {
        check_expression(child, symbols, functions);
        child = child->next_sibling;
    }
}

static void analyze_node(
    ASTNode *node,
    SymbolTable *symbols,
    FunctionTable *functions)
{
    while (node != NULL)
    {
        if (strcmp(node->kind, "FunctionDefinition") == 0)
        {
            ASTNode *return_type = node->first_child;
            ASTNode *parameters = return_type
                                      ? return_type->next_sibling
                                      : NULL;
            ASTNode *body = parameters
                                ? parameters->next_sibling
                                : NULL;

            symbol_enter_scope(symbols);

            if (parameters != NULL &&
                parameters->value == NULL &&
                parameters->first_child != NULL)
            {
                ASTNode *parameter =
                    parameters->first_child->first_child;

                while (parameter != NULL)
                {
                    ASTNode *type_node = parameter->first_child;
                    ASTNode *identifier = type_node
                                              ? type_node->next_sibling
                                              : NULL;

                    if (identifier != NULL &&
                        !symbol_insert(
                            symbols,
                            identifier->value,
                            "int",
                            identifier->line))
                    {
                        report_error(
                            "Duplicate parameter",
                            identifier->value);
                    }

                    parameter = parameter->next_sibling;
                }
            }

            analyze_node(body, symbols, functions);
            symbol_exit_scope(symbols);
        }
        else if (strcmp(node->kind, "FunctionDeclaration") == 0)
        {
        }
        else if (strcmp(node->kind, "Block") == 0)
        {
            ASTNode *items = node->first_child;
            int local_count = 0;
            for (ASTNode *item = items ? items->first_child : NULL; item; item = item->next_sibling)
                if (strcmp(item->kind, "LocalDeclaration") == 0) local_count++;
            if (local_count > 64)
                report_error("Block exceeds 64 local declarations", "local limit");
            symbol_enter_scope(symbols);
            analyze_node(node->first_child, symbols, functions);
            symbol_exit_scope(symbols);
        }
        else if (strcmp(node->kind, "BreakStatement") == 0)
        {
            if (loop_depth == 0)
                report_error("Break statement outside loop", "break");
        }
        else if (strcmp(node->kind, "ContinueStatement") == 0)
        {
            if (loop_depth == 0)
                report_error("Continue statement outside loop", "continue");
        }
        else if (strcmp(node->kind, "LocalDeclaration") == 0)
        {
            if (!symbol_insert(
                    symbols,
                    node->value,
                    "int",
                    node->line))
            {
                report_error(
                    "Duplicate variable declaration",
                    node->value);
            }

            check_value_context(node->first_child, functions);
            check_expression(node->first_child, symbols, functions);
        }
        else if (strcmp(node->kind, "Assignment") == 0)
        {
            ASTNode *left = node->first_child;
            ASTNode *right = left ? left->next_sibling : NULL;

            if (!is_modifiable_lvalue(left))
            {
                report_error("Invalid assignment target", "assignment");
            }

            check_expression(left, symbols, functions);
            check_value_context(right, functions);
            check_expression(right, symbols, functions);
        }
        else if (strcmp(node->kind, "ExpressionStatement") == 0)
        {
            ASTNode *expression = node->first_child;
            if (expression && strcmp(expression->kind, "FunctionCall") != 0)
                check_value_context(expression, functions);
            else if (expression && expression->first_child)
                check_value_context(expression->first_child, functions);
            check_expression(expression, symbols, functions);
        }
        else if (strcmp(node->kind, "IfStatement") == 0 ||
                 strcmp(node->kind, "IfElseStatement") == 0)
        {
            check_value_context(node->first_child, functions);
            analyze_node(node->first_child, symbols, functions);
        }
        else if (strcmp(node->kind, "WhileStatement") == 0)
        {
            check_value_context(node->first_child, functions);
            loop_depth++;
            analyze_node(node->first_child, symbols, functions);
            loop_depth--;
        }
        else if (strcmp(node->kind, "ForStatement") == 0)
        {
            symbol_enter_scope(symbols);
            loop_depth++;
            ASTNode *init = node->first_child;
            ASTNode *condition = init ? init->next_sibling : NULL;
            ASTNode *step = condition ? condition->next_sibling : NULL;
            ASTNode *body = step ? step->next_sibling : NULL;
            if (condition) check_value_context(condition, functions);
            if (step) check_value_context(step, functions);
            if (init && strcmp(init->kind, "ForInitializer") == 0)
                check_value_context(init->first_child, functions);
            analyze_node(init, symbols, functions);
            analyze_node(condition, symbols, functions);
            analyze_node(step, symbols, functions);
            analyze_node(body, symbols, functions);
            loop_depth--;
            symbol_exit_scope(symbols);
        }
        else if (strcmp(node->kind, "Identifier") == 0 ||
                 strcmp(node->kind, "IntegerLiteral") == 0 ||
                 strstr(node->kind, "Expression") != NULL ||
                 strcmp(node->kind, "FunctionCall") == 0)
        {
            check_expression(node, symbols, functions);
        }
        else
        {
            analyze_node(node->first_child, symbols, functions);
        }

        node = node->next_sibling;
    }
}

int semantic_analyze_ex(ASTNode *root, int print_tables, int print_summary)
{
    SymbolTable symbols;
    FunctionTable functions;
    ASTNode *external_list;
    ASTNode *external;

    error_count = 0;
    loop_depth = 0;

    symbol_table_init(&symbols);
    function_table_init(&functions);

    if (root == NULL)
    {
        fprintf(stderr, "Semantic Error: Empty AST\n");
        return 0;
    }

    register_functions(root, &functions);
    if (functions.count > 32)
        report_error("Source exceeds 32 function declarations/definitions", "function limit");
    check_function_definitions(&functions);
    check_function_call_order(external_list = root->first_child, &functions);
    check_main_function(&functions);

    external_list = root->first_child;
    external = external_list
                   ? external_list->first_child
                   : NULL;

    while (external != NULL)
    {
        if (strcmp(external->kind, "FunctionDefinition") == 0)
        {
            ASTNode *return_type = external->first_child;
            ASTNode *parameters = return_type
                                      ? return_type->next_sibling
                                      : NULL;
            ASTNode *body = parameters
                                ? parameters->next_sibling
                                : NULL;

            if (return_type != NULL)
            {
                if (strcmp(return_type->value, "int") == 0 &&
                    !has_required_final_return(body))
                {
                    report_error(
                        "Int function must end with a top-level return expression",
                        external->value);
                }

                check_return_types(
                    body,
                    return_type->value,
                    &functions);
            }
        }

        external = external->next_sibling;
    }

    analyze_node(root, &symbols, &functions);

    last_symbols = symbols;
    last_functions = functions;
    have_last_tables = 1;

    if (print_tables)
    {
        symbol_table_print(&symbols);
        function_table_print(&functions);
    }

    if (error_count > 0)
    {
        if (print_summary)
            fprintf(stderr, "Semantic Analysis Failed: %d error(s)\n", error_count);
        return 0;
    }

    if (print_summary)
        printf("Semantic Analysis Successful!\n");
    return 1;
}

int semantic_analyze(ASTNode *root)
{
    return semantic_analyze_ex(root, 1, 1);
}

void semantic_dump_symbols(void)
{
    if (!have_last_tables)
    {
        fprintf(stderr, "No semantic symbol data is available.\n");
        return;
    }
    symbol_table_print(&last_symbols);
    function_table_print(&last_functions);
}
