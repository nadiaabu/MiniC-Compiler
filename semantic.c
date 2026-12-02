
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "semantic.h"
#include "symbol_table.h"

static int semantic_errors = 0;

typedef struct FunctionInfo {
    char *name;
    char *return_type;
    char **parameter_types;
    int parameter_count;
    struct FunctionInfo *next;
} FunctionInfo;

static FunctionInfo *function_list = NULL;
static const char *current_return_type = NULL;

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

static int is_numeric(const char *type)
{
    return type != NULL &&
        (strcmp(type, "int") == 0 ||
         strcmp(type, "float") == 0 ||
         strcmp(type, "double") == 0 ||
         strcmp(type, "char") == 0);
}

static int is_compatible(const char *target, const char *source)
{
    if (target == NULL || source == NULL)
        return 1;

    if (strcmp(target, source) == 0)
        return 1;

    if (is_numeric(target) && is_numeric(source))
        return 1;

    return 0;
}

static void report_error(const char *message, const char *name)
{
    printf("Semantic Error: %s '%s'\n", message,
           name != NULL ? name : "");
    semantic_errors++;
}

static FunctionInfo *find_function(const char *name)
{
    FunctionInfo *function = function_list;

    while (function != NULL) {
        if (strcmp(function->name, name) == 0)
            return function;

        function = function->next;
    }

    return NULL;
}

static void register_function(ASTNode *node)
{
    ASTNode *type_node = node->children;
    ASTNode *name_node = type_node ? type_node->next : NULL;
    ASTNode *parameters = name_node ? name_node->next : NULL;

    if (type_node == NULL || name_node == NULL)
        return;

    if (find_function(name_node->value) != NULL) {
        report_error("Duplicate function definition",
                     name_node->value);
        return;
    }

    FunctionInfo *function = calloc(1, sizeof(FunctionInfo));

    if (function == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }

    function->name = copy_string(name_node->value);
    function->return_type = copy_string(type_node->value);

    ASTNode *parameter = parameters ? parameters->children : NULL;

    while (parameter != NULL) {
        function->parameter_count++;
        parameter = parameter->next;
    }

    if (function->parameter_count > 0) {
        function->parameter_types =
            calloc(function->parameter_count, sizeof(char *));

        if (function->parameter_types == NULL) {
            fprintf(stderr, "Memory allocation failed\n");
            exit(1);
        }
    }

    parameter = parameters ? parameters->children : NULL;

    int index = 0;

    while (parameter != NULL) {
        ASTNode *parameter_type = parameter->children;

        if (parameter_type != NULL) {
            function->parameter_types[index] =
                copy_string(parameter_type->value);
        }

        index++;
        parameter = parameter->next;
    }

    function->next = function_list;
    function_list = function;
}

static void register_all_functions(ASTNode *root)
{
    ASTNode *child = root ? root->children : NULL;

    while (child != NULL) {
        if (strcmp(child->kind, "FunctionDefinition") == 0)
            register_function(child);

        child = child->next;
    }
}

static void destroy_functions(void)
{
    FunctionInfo *function = function_list;

    while (function != NULL) {
        FunctionInfo *next = function->next;

        free(function->name);
        free(function->return_type);

        for (int i = 0; i < function->parameter_count; i++)
            free(function->parameter_types[i]);

        free(function->parameter_types);
        free(function);

        function = next;
    }

    function_list = NULL;
}

static const char *analyze_expression(ASTNode *node);

static void analyze_statement(ASTNode *node, int create_scope);

static const char *analyze_expression(ASTNode *node)
{
    if (node == NULL)
        return NULL;

    if (strcmp(node->kind, "Identifier") == 0) {
        const char *type = symbol_table_lookup(node->value);

        if (type == NULL) {
            report_error("Undeclared variable", node->value);
            return NULL;
        }

        return type;
    }

    if (strcmp(node->kind, "IntegerConstant") == 0)
        return "int";

    if (strcmp(node->kind, "FloatConstant") == 0)
        return "float";

    if (strcmp(node->kind, "CharConstant") == 0)
        return "char";

    if (strcmp(node->kind, "StringConstant") == 0)
        return "string";

    if (strcmp(node->kind, "BinaryExpression") == 0) {
        ASTNode *left = node->children;
        ASTNode *right = left ? left->next : NULL;

        const char *left_type = analyze_expression(left);
        const char *right_type = analyze_expression(right);

        if (strcmp(node->value, "&&") == 0 ||
            strcmp(node->value, "||") == 0 ||
            strcmp(node->value, "==") == 0 ||
            strcmp(node->value, "!=") == 0 ||
            strcmp(node->value, "<") == 0 ||
            strcmp(node->value, ">") == 0 ||
            strcmp(node->value, "<=") == 0 ||
            strcmp(node->value, ">=") == 0)
            return "int";

        if (left_type != NULL && right_type != NULL &&
            (!is_numeric(left_type) || !is_numeric(right_type))) {
            report_error("Invalid operands for operator", node->value);
            return NULL;
        }

        if (left_type && right_type) {
            if (strcmp(left_type, "double") == 0 ||
                strcmp(right_type, "double") == 0)
                return "double";

            if (strcmp(left_type, "float") == 0 ||
                strcmp(right_type, "float") == 0)
                return "float";

            return "int";
        }

        return NULL;
    }

    if (strcmp(node->kind, "Assignment") == 0) {
        ASTNode *identifier = node->children;
        ASTNode *value = identifier ? identifier->next : NULL;

        const char *target_type =
            identifier ? symbol_table_lookup(identifier->value) : NULL;

        if (target_type == NULL && identifier != NULL)
            report_error("Undeclared variable", identifier->value);

        const char *value_type = analyze_expression(value);

        if (target_type != NULL && value_type != NULL &&
            !is_compatible(target_type, value_type)) {
            report_error("Type mismatch in assignment to",
                         identifier->value);
        }

        return target_type;
    }

    if (strcmp(node->kind, "UnaryExpression") == 0) {
        const char *type = analyze_expression(node->children);

        if (type != NULL &&
            strcmp(node->value, "!") != 0 &&
            !is_numeric(type))
            report_error("Invalid unary operand for", node->value);

        return type;
    }

    if (strcmp(node->kind, "PrefixIncrement") == 0 ||
        strcmp(node->kind, "PrefixDecrement") == 0 ||
        strcmp(node->kind, "PostfixIncrement") == 0 ||
        strcmp(node->kind, "PostfixDecrement") == 0) {

        const char *type = analyze_expression(node->children);

        if (type != NULL && !is_numeric(type))
            report_error("Increment/decrement requires numeric variable",
                         node->children->value);

        return type;
    }

    if (strcmp(node->kind, "FunctionCall") == 0) {
        ASTNode *name = node->children;
        ASTNode *arguments = name ? name->next : NULL;

        if (name == NULL)
            return NULL;

        FunctionInfo *function = find_function(name->value);

        int argument_count = 0;
        ASTNode *argument = arguments ? arguments->children : NULL;

        while (argument != NULL) {
            argument_count++;
            argument = argument->next;
        }

        if (function == NULL) {
            report_error("Undeclared function", name->value);

            if (arguments != NULL)
                analyze_expression(arguments);

            return NULL;
        }

        if (argument_count != function->parameter_count) {
            report_error("Incorrect number of arguments in function call",
                         name->value);
        }

        argument = arguments ? arguments->children : NULL;

        int index = 0;

        while (argument != NULL) {
            const char *argument_type = analyze_expression(argument);

            if (index < function->parameter_count &&
                argument_type != NULL &&
                !is_compatible(function->parameter_types[index],
                               argument_type)) {
                report_error("Function argument type mismatch",
                             name->value);
            }

            index++;
            argument = argument->next;
        }

        return function->return_type;
    }

    if (strcmp(node->kind, "Arguments") == 0) {
        ASTNode *child = node->children;

        while (child != NULL) {
            analyze_expression(child);
            child = child->next;
        }

        return NULL;
    }

    if (strcmp(node->kind, "EmptyExpression") == 0)
        return NULL;

    ASTNode *child = node->children;

    while (child != NULL) {
        analyze_expression(child);
        child = child->next;
    }

    return NULL;
}

static void analyze_declaration(ASTNode *node)
{
    ASTNode *type_node = node->children;
    ASTNode *list_node = type_node ? type_node->next : NULL;

    if (type_node == NULL || list_node == NULL)
        return;

    const char *declared_type = type_node->value;
    ASTNode *variable = list_node->children;

    while (variable != NULL) {
        ASTNode *identifier = variable->children;
        ASTNode *initializer = identifier ? identifier->next : NULL;

        if (identifier != NULL) {
            if (!symbol_table_insert(identifier->value, declared_type)) {
                report_error("Duplicate variable declaration",
                             identifier->value);
            }

            if (initializer != NULL) {
                const char *value_type =
                    analyze_expression(initializer);

                if (value_type != NULL &&
                    !is_compatible(declared_type, value_type)) {
                    report_error("Type mismatch in initialization of",
                                 identifier->value);
                }
            }
        }

        variable = variable->next;
    }
}

static void analyze_parameters(ASTNode *node)
{
    ASTNode *parameter = node ? node->children : NULL;

    while (parameter != NULL) {
        ASTNode *type_node = parameter->children;
        ASTNode *identifier = type_node ? type_node->next : NULL;

        if (type_node != NULL && identifier != NULL) {
            if (!symbol_table_insert(identifier->value,
                                     type_node->value)) {
                report_error("Duplicate parameter declaration",
                             identifier->value);
            }
        }

        parameter = parameter->next;
    }
}

static void analyze_statement(ASTNode *node, int create_scope)
{
    if (node == NULL)
        return;

    if (strcmp(node->kind, "Program") == 0 ||
        strcmp(node->kind, "StatementList") == 0) {

        ASTNode *child = node->children;

        while (child != NULL) {
            analyze_statement(child, 1);
            child = child->next;
        }

        return;
    }

    if (strcmp(node->kind, "FunctionDefinition") == 0) {
        ASTNode *type_node = node->children;
        ASTNode *name_node = type_node ? type_node->next : NULL;
        ASTNode *parameters = name_node ? name_node->next : NULL;
        ASTNode *body = parameters ? parameters->next : NULL;

        if (type_node == NULL || name_node == NULL)
            return;

        const char *previous_return_type = current_return_type;
        current_return_type = type_node->value;

        symbol_table_enter_scope();

        analyze_parameters(parameters);
        analyze_statement(body, 0);

        symbol_table_exit_scope();

        current_return_type = previous_return_type;
        return;
    }

    if (strcmp(node->kind, "Declaration") == 0) {
        analyze_declaration(node);
        return;
    }

    if (strcmp(node->kind, "Block") == 0) {
        if (create_scope)
            symbol_table_enter_scope();

        analyze_statement(node->children, 0);

        if (create_scope)
            symbol_table_exit_scope();

        return;
    }

    if (strcmp(node->kind, "ExpressionStatement") == 0) {
        analyze_expression(node->children);
        return;
    }

    if (strcmp(node->kind, "ReturnStatement") == 0) {
        ASTNode *expression = node->children;

        const char *return_type = analyze_expression(expression);

        if (current_return_type != NULL) {
            if (strcmp(current_return_type, "void") == 0) {
                if (expression != NULL &&
                    strcmp(expression->kind, "EmptyExpression") != 0)
                    report_error("Void function cannot return a value",
                                 current_return_type);
            }
            else if (expression == NULL ||
                     strcmp(expression->kind, "EmptyExpression") == 0) {
                report_error("Missing return value in function",
                             current_return_type);
            }
            else if (return_type != NULL &&
                     !is_compatible(current_return_type, return_type)) {
                report_error("Return type mismatch in function",
                             current_return_type);
            }
        }

        return;
    }

    if (strcmp(node->kind, "IfStatement") == 0 ||
        strcmp(node->kind, "IfElseStatement") == 0) {

        ASTNode *condition = node->children;
        ASTNode *then_branch = condition ? condition->next : NULL;
        ASTNode *else_branch =
            then_branch ? then_branch->next : NULL;

        analyze_expression(condition);
        analyze_statement(then_branch, 1);

        if (else_branch != NULL)
            analyze_statement(else_branch, 1);

        return;
    }

    if (strcmp(node->kind, "WhileStatement") == 0) {
        ASTNode *condition = node->children;
        ASTNode *body = condition ? condition->next : NULL;

        analyze_expression(condition);
        analyze_statement(body, 1);
        return;
    }

    if (strcmp(node->kind, "ForStatement") == 0) {
        ASTNode *item = node->children;

        symbol_table_enter_scope();

        for (int i = 0; i < 3 && item != NULL; i++) {
            analyze_expression(item);
            item = item->next;
        }

        if (item != NULL)
            analyze_statement(item, 1);

        symbol_table_exit_scope();
        return;
    }

    analyze_expression(node);
}

int semantic_analyze(ASTNode *root)
{
    semantic_errors = 0;
    current_return_type = NULL;

    destroy_functions();

    symbol_table_init();

    register_all_functions(root);

    analyze_statement(root, 0);

    if (semantic_errors == 0)
        printf("\nSemantic Analysis Successful!\n");
    else
        printf("\nSemantic Analysis Failed! Errors: %d\n",
               semantic_errors);

    symbol_table_destroy();
    destroy_functions();

    return semantic_errors;
}
