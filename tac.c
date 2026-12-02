
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tac.h"

static TAC *head = NULL;
static TAC *tail = NULL;

static int temp_count = 0;
static int label_count = 0;

#define MAX_LOOP_DEPTH 100

static char *break_labels[MAX_LOOP_DEPTH];
static char *continue_labels[MAX_LOOP_DEPTH];
static int loop_depth = 0;

static char *copy_text(const char *text)
{
    if (text == NULL)
        text = "";

    char *copy = malloc(strlen(text) + 1);

    if (copy == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }

    strcpy(copy, text);
    return copy;
}

static char *new_temp(void)
{
    char buffer[32];
    sprintf(buffer, "t%d", ++temp_count);
    return copy_text(buffer);
}

static char *new_label(void)
{
    char buffer[32];
    sprintf(buffer, "L%d", ++label_count);
    return copy_text(buffer);
}

static void emit(const char *result,
                 const char *arg1,
                 const char *op,
                 const char *arg2)
{
    TAC *instruction = malloc(sizeof(TAC));

    if (instruction == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }

    instruction->result = copy_text(result);
    instruction->arg1 = copy_text(arg1);
    instruction->op = copy_text(op);
    instruction->arg2 = copy_text(arg2);
    instruction->next = NULL;

    if (head == NULL)
        head = instruction;
    else
        tail->next = instruction;

    tail = instruction;
}

static ASTNode *child_at(ASTNode *node, int index)
{
    ASTNode *child = node ? node->children : NULL;

    while (child != NULL && index > 0) {
        child = child->next;
        index--;
    }

    return child;
}

static char *generate_expression(ASTNode *node);
static void generate_statement(ASTNode *node);
static void generate_statement_list(ASTNode *node);

static char *generate_expression(ASTNode *node)
{
    if (node == NULL)
        return copy_text("0");

    if (strcmp(node->kind, "Identifier") == 0 ||
        strcmp(node->kind, "IntegerConstant") == 0 ||
        strcmp(node->kind, "FloatConstant") == 0 ||
        strcmp(node->kind, "CharConstant") == 0 ||
        strcmp(node->kind, "StringConstant") == 0)
    {
        return copy_text(node->value);
    }

    if (strcmp(node->kind, "Assignment") == 0) {
        ASTNode *identifier = child_at(node, 0);
        ASTNode *expression = child_at(node, 1);

        if (identifier == NULL)
            return copy_text("0");

        char *right = generate_expression(expression);
        const char *op = node->value ? node->value : "=";

        if (strcmp(op, "=") == 0) {
            emit(identifier->value, right, "=", "");
        } else {
            char operator[2] = {op[0], '\0'};

            emit(identifier->value,
                 identifier->value,
                 operator,
                 right);
        }

        return copy_text(identifier->value);
    }

    if (strcmp(node->kind, "BinaryExpression") == 0) {
        char *left = generate_expression(child_at(node, 0));
        char *right = generate_expression(child_at(node, 1));
        char *result = new_temp();

        emit(result, left, node->value, right);
        return result;
    }

    if (strcmp(node->kind, "UnaryExpression") == 0) {
        char *operand = generate_expression(child_at(node, 0));
        char *result = new_temp();

        emit(result, node->value, "UNARY", operand);
        return result;
    }

    if (strcmp(node->kind, "FunctionCall") == 0) {
        ASTNode *function_name = child_at(node, 0);
        ASTNode *arguments = child_at(node, 1);
        ASTNode *argument = arguments ? arguments->children : NULL;

        int argument_count = 0;

        while (argument != NULL) {
            char *value = generate_expression(argument);
            emit("", value, "PARAM", "");
            argument_count++;
            argument = argument->next;
        }

        char *result = new_temp();
        char count_buffer[20];

        sprintf(count_buffer, "%d", argument_count);

        emit(result,
             function_name ? function_name->value : "",
             "CALL",
             count_buffer);

        return result;
    }

    if (strcmp(node->kind, "PostfixIncrement") == 0 ||
        strcmp(node->kind, "PostfixDecrement") == 0 ||
        strcmp(node->kind, "PrefixIncrement") == 0 ||
        strcmp(node->kind, "PrefixDecrement") == 0)
    {
        ASTNode *identifier = child_at(node, 0);

        if (identifier == NULL)
            return copy_text("0");

        const char *op =
            (strstr(node->kind, "Increment") != NULL) ? "+" : "-";

        emit(identifier->value,
             identifier->value,
             op,
             "1");

        return copy_text(identifier->value);
    }

    return copy_text("0");
}

static void generate_statement_list(ASTNode *node)
{
    ASTNode *item = node ? node->children : NULL;

    while (item != NULL) {
        generate_statement(item);
        item = item->next;
    }
}

static void generate_statement(ASTNode *node)
{
    if (node == NULL)
        return;

    if (strcmp(node->kind, "Program") == 0 ||
        strcmp(node->kind, "StatementList") == 0 ||
        strcmp(node->kind, "Block") == 0)
    {
        generate_statement_list(node);
        return;
    }

    if (strcmp(node->kind, "FunctionDefinition") == 0) {
        ASTNode *name = child_at(node, 1);

        emit("", name ? name->value : "", "FUNCTION", "");
        generate_statement(child_at(node, 3));
        emit("", "", "END_FUNCTION", "");

        return;
    }

    if (strcmp(node->kind, "Declaration") == 0) {
        ASTNode *list = child_at(node, 1);
        ASTNode *variable = list ? list->children : NULL;

        while (variable != NULL) {
            ASTNode *identifier = child_at(variable, 0);
            ASTNode *initializer = child_at(variable, 1);

            if (initializer != NULL && identifier != NULL) {
                char *value = generate_expression(initializer);
                emit(identifier->value, value, "=", "");
            }

            variable = variable->next;
        }

        return;
    }

    if (strcmp(node->kind, "ExpressionStatement") == 0) {
        generate_expression(child_at(node, 0));
        return;
    }

    if (strcmp(node->kind, "Assignment") == 0) {
        generate_expression(node);
        return;
    }

    if (strcmp(node->kind, "ReturnStatement") == 0) {
        ASTNode *expression = child_at(node, 0);

        if (expression == NULL ||
            strcmp(expression->kind, "EmptyExpression") == 0)
        {
            emit("", "", "RETURN", "");
        } else {
            char *value = generate_expression(expression);
            emit("", value, "RETURN", "");
        }

        return;
    }

    if (strcmp(node->kind, "IfStatement") == 0) {
        char *condition = generate_expression(child_at(node, 0));
        char *end_label = new_label();

        emit(end_label, condition, "IF_FALSE_GOTO", "");
        generate_statement(child_at(node, 1));
        emit(end_label, "", "LABEL", "");

        return;
    }

    if (strcmp(node->kind, "IfElseStatement") == 0) {
        char *condition = generate_expression(child_at(node, 0));
        char *else_label = new_label();
        char *end_label = new_label();

        emit(else_label, condition, "IF_FALSE_GOTO", "");
        generate_statement(child_at(node, 1));
        emit(end_label, "", "GOTO", "");
        emit(else_label, "", "LABEL", "");
        generate_statement(child_at(node, 2));
        emit(end_label, "", "LABEL", "");

        return;
    }

    if (strcmp(node->kind, "WhileStatement") == 0) {
        char *start_label = new_label();
        char *end_label = new_label();

        emit(start_label, "", "LABEL", "");

        char *condition = generate_expression(child_at(node, 0));
        emit(end_label, condition, "IF_FALSE_GOTO", "");

        if (loop_depth < MAX_LOOP_DEPTH) {
            break_labels[loop_depth] = end_label;
            continue_labels[loop_depth] = start_label;
            loop_depth++;
        }

        generate_statement(child_at(node, 1));

        if (loop_depth > 0)
            loop_depth--;

        emit(start_label, "", "GOTO", "");
        emit(end_label, "", "LABEL", "");

        return;
    }

    if (strcmp(node->kind, "ForStatement") == 0) {
        char *start_label = new_label();
        char *update_label = new_label();
        char *end_label = new_label();

        generate_statement(child_at(node, 0));
        emit(start_label, "", "LABEL", "");

        ASTNode *condition_node = child_at(node, 1);
        char *condition;

        if (condition_node == NULL ||
            strcmp(condition_node->kind, "EmptyExpression") == 0)
        {
            condition = copy_text("1");
        } else {
            condition = generate_expression(condition_node);
        }

        emit(end_label, condition, "IF_FALSE_GOTO", "");

        if (loop_depth < MAX_LOOP_DEPTH) {
            break_labels[loop_depth] = end_label;
            continue_labels[loop_depth] = update_label;
            loop_depth++;
        }

        generate_statement(child_at(node, 3));

        if (loop_depth > 0)
            loop_depth--;

        emit(update_label, "", "LABEL", "");
        generate_expression(child_at(node, 2));
        emit(start_label, "", "GOTO", "");
        emit(end_label, "", "LABEL", "");

        return;
    }

    if (strcmp(node->kind, "EmptyStatement") == 0 ||
        strcmp(node->kind, "EmptyExpression") == 0)
        return;

    if (strcmp(node->kind, "Break") == 0) {
        if (loop_depth > 0) {
            emit(break_labels[loop_depth - 1], "", "GOTO", "");
        }
        return;
    }

    if (strcmp(node->kind, "Continue") == 0) {
        if (loop_depth > 0) {
            emit(continue_labels[loop_depth - 1], "", "GOTO", "");
        }
        return;
    }

    generate_expression(node);
}

void tac_free(TAC *code)
{
    int is_current_list = (code == head);

    while (code != NULL) {
        TAC *next = code->next;

        free(code->result);
        free(code->arg1);
        free(code->op);
        free(code->arg2);
        free(code);

        code = next;
    }

    if (is_current_list) {
        head = NULL;
        tail = NULL;
    }
}

TAC *tac_generate(ASTNode *root)
{
    tac_free(head);

    head = NULL;
    tail = NULL;

    temp_count = 0;
    label_count = 0;
    loop_depth = 0;

    generate_statement(root);

    return head;
}

void tac_print(TAC *code)
{
    while (code != NULL) {
        if (strcmp(code->op, "FUNCTION") == 0) {
            printf("\nFUNCTION %s\n", code->arg1);
        }
        else if (strcmp(code->op, "END_FUNCTION") == 0) {
            printf("END FUNCTION\n");
        }
        else if (strcmp(code->op, "LABEL") == 0) {
            printf("%s:\n", code->result);
        }
        else if (strcmp(code->op, "GOTO") == 0) {
            printf("GOTO %s\n", code->result);
        }
        else if (strcmp(code->op, "IF_FALSE_GOTO") == 0) {
            printf("IF_FALSE %s GOTO %s\n",
                   code->arg1, code->result);
        }
        else if (strcmp(code->op, "RETURN") == 0) {
            if (strlen(code->arg1) > 0)
                printf("RETURN %s\n", code->arg1);
            else
                printf("RETURN\n");
        }
        else if (strcmp(code->op, "PARAM") == 0) {
            printf("PARAM %s\n", code->arg1);
        }
        else if (strcmp(code->op, "CALL") == 0) {
            printf("%s = CALL %s, %s\n",
                   code->result, code->arg1, code->arg2);
        }
        else if (strcmp(code->op, "UNARY") == 0) {
            printf("%s = %s%s\n",
                   code->result, code->arg1, code->arg2);
        }
        else if (strcmp(code->op, "=") == 0) {
            printf("%s = %s\n",
                   code->result, code->arg1);
        }
        else {
            printf("%s = %s %s %s\n",
                   code->result,
                   code->arg1,
                   code->op,
                   code->arg2);
        }

        code = code->next;
    }
}

TAC *tac_optimize(TAC *code)
{
    TAC *current = code;

    while (current != NULL)
    {
        if (current->arg1 != NULL &&
            current->arg2 != NULL &&
            current->op != NULL)
        {
            char *end1;
            char *end2;

            double a = strtod(current->arg1, &end1);
            double b = strtod(current->arg2, &end2);

            if (end1 != current->arg1 &&
                *end1 == '\0' &&
                end2 != current->arg2 &&
                *end2 == '\0')
            {
                double result;
                int valid = 1;

                if (strcmp(current->op, "+") == 0)
                    result = a + b;
                else if (strcmp(current->op, "-") == 0)
                    result = a - b;
                else if (strcmp(current->op, "*") == 0)
                    result = a * b;
                else if (strcmp(current->op, "/") == 0 && b != 0)
                    result = a / b;
                else if (strcmp(current->op, "%") == 0 &&
                         b != 0 &&
                         a == (long)a &&
                         b == (long)b)
                    result = (long)a % (long)b;
                else
                    valid = 0;

                if (valid)
                {
                    char buffer[64];

                    snprintf(buffer, sizeof(buffer), "%.10g", result);

                    char *new_value = malloc(strlen(buffer) + 1);

                    if (new_value != NULL)
                    {
                        strcpy(new_value, buffer);

                        free(current->arg1);
                        free(current->arg2);
                        free(current->op);

                        current->arg1 = new_value;
                        current->arg2 = copy_text("");
                        current->op = copy_text("=");

                        if (current->arg2 == NULL ||
                            current->op == NULL)
                            return code;
                    }
                }
            }
        }

        current = current->next;
    }

    return code;
}