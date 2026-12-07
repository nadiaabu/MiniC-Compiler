
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ir.h"

static FILE *ir_output;
#define printf(...) fprintf(ir_output, __VA_ARGS__)

#define MAX_LOOP_DEPTH 32
#define MAX_IR_VARS 2048
#define MAX_SCOPE_DEPTH 128

static int temp_count = 0;
static int label_count = 0;

static struct
{
    char *break_label;
    char *continue_label;
} loop_stack[MAX_LOOP_DEPTH];

static int loop_depth = 0;
static int ir_var_count = 0;
static int next_ir_var_id = 0;
static int scope_depth = 0;
static int scope_marks[MAX_SCOPE_DEPTH];

typedef struct
{
    const char *source_name;
    char ir_name[320];
} IRVariable;

static IRVariable ir_variables[MAX_IR_VARS];

static ASTNode *child(ASTNode *node, int index)
{
    ASTNode *current = node ? node->first_child : NULL;

    while (current && index > 0)
    {
        current = current->next_sibling;
        index--;
    }

    return current;
}

static char *new_name(const char *prefix, int number)
{
    char *name = malloc(32);

    if (!name)
        exit(EXIT_FAILURE);

    snprintf(name, 32, "%s%d", prefix, number);
    return name;
}

static char *new_temp(void)
{
    return new_name("t", ++temp_count);
}

static char *new_label(void)
{
    return new_name("L", ++label_count);
}

static int is_kind(ASTNode *node, const char *kind)
{
    return node && node->kind &&
           strcmp(node->kind, kind) == 0;
}

static void push_ir_scope(void)
{
    if (scope_depth < MAX_SCOPE_DEPTH)
        scope_marks[scope_depth++] = ir_var_count;
}

static void pop_ir_scope(void)
{
    if (scope_depth > 0)
        ir_var_count = scope_marks[--scope_depth];
}

static const char *add_ir_variable(const char *name)
{
    if (!name || ir_var_count >= MAX_IR_VARS)
        return name ? name : "unknown";
    IRVariable *v = &ir_variables[ir_var_count++];
    v->source_name = name;
    snprintf(v->ir_name, sizeof(v->ir_name), "%s_%d", name, next_ir_var_id++);
    return v->ir_name;
}

static const char *find_ir_variable(const char *name)
{
    for (int i = ir_var_count - 1; i >= 0; --i)
        if (strcmp(ir_variables[i].source_name, name) == 0)
            return ir_variables[i].ir_name;
    return name ? name : "unknown";
}

static char *generate_expression(ASTNode *node);
static void generate_statement(ASTNode *node);

static char *generate_expression(ASTNode *node)
{
    if (!node)
        return "0";

    if (is_kind(node, "IntegerLiteral"))
        return node->value ? node->value : "0";

    if (is_kind(node, "Identifier"))
        return (char *)find_ir_variable(node->value);

    if (is_kind(node, "ParenthesizedExpression"))
        return generate_expression(child(node, 0));

    if (is_kind(node, "Assignment"))
    {
        ASTNode *left = child(node, 0);
        ASTNode *right = child(node, 1);

        char *value = generate_expression(right);

        while (is_kind(left, "ParenthesizedExpression"))
            left = child(left, 0);
        if (left && left->value)
        {
            const char *target = find_ir_variable(left->value);
            printf("  %s = %s\n", target, value);
            return (char *)target;
        }

        return value;
    }

    if (is_kind(node, "FunctionCall"))
    {
        ASTNode *args = child(node, 0);
        int count = 0;

        if (args)
        {
            ASTNode *arg = args->first_child;

            while (arg)
            {
                char *value = generate_expression(arg);
                printf("  param %s\n", value);
                count++;
                arg = arg->next_sibling;
            }
        }

        char *temp = new_temp();

        printf("  %s = call %s, %d\n",
               temp,
               node->value ? node->value : "unknown",
               count);

        return temp;
    }

    if (is_kind(node, "LogicalExpression"))
    {
        char *result = new_temp();
        char *short_label = new_label();
        char *end_label = new_label();
        char *left = generate_expression(child(node, 0));

        if (node->value && strcmp(node->value, "&&") == 0)
        {
            printf("  ifFalse %s goto %s\n", left, short_label);
            char *right = generate_expression(child(node, 1));
            printf("  ifFalse %s goto %s\n", right, short_label);
            printf("  %s = 1\n", result);
            printf("  goto %s\n", end_label);
            printf("%s:\n", short_label);
            printf("  %s = 0\n", result);
        }
        else
        {
            char *right_label = new_label();
            printf("  ifFalse %s goto %s\n", left, right_label);
            printf("  %s = 1\n", result);
            printf("  goto %s\n", end_label);
            printf("%s:\n", right_label);
            char *right = generate_expression(child(node, 1));
            printf("  ifFalse %s goto %s\n", right, short_label);
            printf("  %s = 1\n", result);
            printf("  goto %s\n", end_label);
            printf("%s:\n", short_label);
            printf("  %s = 0\n", result);
        }
        printf("%s:\n", end_label);
        return result;
    }

    if (is_kind(node, "UnaryExpression"))
    {
        char *value = generate_expression(child(node, 0));
        char *temp = new_temp();

        printf("  %s = %s%s\n",
               temp,
               node->value ? node->value : "",
               value);

        return temp;
    }

    ASTNode *left = child(node, 0);
    ASTNode *right = child(node, 1);

    if (left && right)
    {
        char *a = generate_expression(left);
        char *b = generate_expression(right);
        char *temp = new_temp();

        printf("  %s = %s %s %s\n",
               temp,
               a,
               node->value ? node->value : "?",
               b);

        return temp;
    }

    return node->value ? node->value : "0";
}

static void generate_block_items(ASTNode *node)
{
    if (!node)
        return;

    ASTNode *item = node->first_child;

    while (item)
    {
        generate_statement(item);
        item = item->next_sibling;
    }
}

static void generate_loop_body(ASTNode *body,
                               char *break_label,
                               char *continue_label)
{
    if (loop_depth >= MAX_LOOP_DEPTH)
    {
        fprintf(stderr, "IR Error: Maximum loop nesting exceeded.\n");
        return;
    }

    loop_stack[loop_depth].break_label = break_label;
    loop_stack[loop_depth].continue_label = continue_label;
    loop_depth++;

    generate_statement(body);

    loop_depth--;
}

static void generate_statement(ASTNode *node)
{
    if (!node)
        return;

    if (is_kind(node, "Block"))
    {
        push_ir_scope();
        generate_block_items(child(node, 0));
        pop_ir_scope();
        return;
    }

    if (is_kind(node, "BlockItems") || is_kind(node, "StatementList"))
    {
        generate_block_items(node);
        return;
    }

    if (is_kind(node, "LocalDeclaration"))
    {
        const char *ir_name = add_ir_variable(node->value);
        printf("  var %s\n", ir_name);

        ASTNode *initializer = child(node, 0);

        if (initializer && !is_kind(initializer, "EmptyExpression"))
        {
            char *value = generate_expression(initializer);
            printf("  %s = %s\n", ir_name, value);
        }
        return;
    }

    if (is_kind(node, "ForInitializer"))
    {
        ASTNode *expression = child(node, 0);

        if (expression && !is_kind(expression, "EmptyExpression"))
            generate_expression(expression);

        return;
    }

    if (is_kind(node, "ExpressionStatement"))
    {
        ASTNode *expression = child(node, 0);

        if (expression)
            generate_expression(expression);

        return;
    }

    if (is_kind(node, "ReturnStatement"))
    {
        ASTNode *expression = child(node, 0);

        if (expression)
            printf("  return %s\n",
                   generate_expression(expression));
        else
            printf("  return\n");

        return;
    }

    if (is_kind(node, "IfStatement") ||
        is_kind(node, "IfElseStatement"))
    {
        ASTNode *condition = child(node, 0);
        ASTNode *then_branch = child(node, 1);
        ASTNode *else_branch = child(node, 2);

        char *else_label = new_label();
        char *end_label = new_label();

        char *condition_value = generate_expression(condition);

        printf("  ifFalse %s goto %s\n",
               condition_value, else_label);

        generate_statement(then_branch);

        if (is_kind(node, "IfElseStatement"))
        {
            printf("  goto %s\n", end_label);
            printf("%s:\n", else_label);

            generate_statement(else_branch);

            printf("%s:\n", end_label);
        }
        else
        {
            printf("%s:\n", else_label);
        }

        return;
    }

    if (is_kind(node, "WhileStatement"))
    {
        ASTNode *condition = child(node, 0);
        ASTNode *body = child(node, 1);

        char *start_label = new_label();
        char *end_label = new_label();

        printf("%s:\n", start_label);

        char *condition_value = generate_expression(condition);

        printf("  ifFalse %s goto %s\n",
               condition_value, end_label);

        generate_loop_body(body, end_label, start_label);

        printf("  goto %s\n", start_label);
        printf("%s:\n", end_label);

        return;
    }

    if (is_kind(node, "ForStatement"))
    {
        ASTNode *init = child(node, 0);
        ASTNode *condition = child(node, 1);
        ASTNode *step = child(node, 2);
        ASTNode *body = child(node, 3);

        char *start_label = new_label();
        char *increment_label = new_label();
        char *end_label = new_label();

        push_ir_scope();
        generate_statement(init);

        printf("%s:\n", start_label);

        if (condition && !is_kind(condition, "EmptyExpression"))
        {
            char *condition_value = generate_expression(condition);
            printf("  ifFalse %s goto %s\n", condition_value, end_label);
        }

        generate_loop_body(body, end_label, increment_label);

        printf("%s:\n", increment_label);

        if (step && !is_kind(step, "EmptyExpression"))
            generate_expression(step);

        printf("  goto %s\n", start_label);
        printf("%s:\n", end_label);
        pop_ir_scope();
        return;
    }

    if (is_kind(node, "BreakStatement"))
    {
        if (loop_depth > 0)
            printf("  goto %s\n",
                   loop_stack[loop_depth - 1].break_label);

        return;
    }

    if (is_kind(node, "ContinueStatement"))
    {
        if (loop_depth > 0)
            printf("  goto %s\n",
                   loop_stack[loop_depth - 1].continue_label);

        return;
    }

    ASTNode *current = node->first_child;

    while (current)
    {
        generate_statement(current);
        current = current->next_sibling;
    }
}

static void generate_function(ASTNode *node)
{
    if (!node || !node->value)
        return;

    temp_count = 0;
    loop_depth = 0;
    ir_var_count = 0;
    next_ir_var_id = 0;
    scope_depth = 0;
    push_ir_scope();

    ASTNode *return_type = child(node, 0);
    printf("function %s %s\n",
           return_type && return_type->value ? return_type->value : "int",
           node->value);

    ASTNode *parameters = child(node, 1);

    if (parameters && !parameters->value)
    {
        ASTNode *parameter_list = parameters->first_child;
        parameter_list = parameter_list ? parameter_list->first_child : NULL;

        while (parameter_list)
        {
            if (is_kind(parameter_list, "Parameter"))
            {
                ASTNode *identifier = child(parameter_list, 1);

                if (identifier && identifier->value)
                {
                    const char *ir_name = add_ir_variable(identifier->value);
                    printf("  param %s -> %s\n", identifier->value, ir_name);
                }
            }

            parameter_list = parameter_list->next_sibling;
        }
    }

    generate_statement(child(node, 2));

    printf("end %s\n", node->value);
    pop_ir_scope();
}

int ir_generate_to_file(ASTNode *root, FILE *out)
{
    if (!root || !out)
        return 0;

    ir_output = out;
    temp_count = 0;
    label_count = 0;
    loop_depth = 0;
    ir_var_count = 0;
    next_ir_var_id = 0;
    scope_depth = 0;

    printf("\n========== THREE ADDRESS CODE IR =========="
           "\n");

    ASTNode *external_list = root->first_child;
    if (is_kind(external_list, "ExternalList"))
    {
        ASTNode *external = external_list->first_child;
        while (external)
        {
            if (is_kind(external, "FunctionDefinition"))
                generate_function(external);
            external = external->next_sibling;
        }
    }

    printf("\n========== END OF IR ==========\n");
    return !ferror(out);
}

void ir_generate(ASTNode *root)
{
    (void)ir_generate_to_file(root, stdout);
}
