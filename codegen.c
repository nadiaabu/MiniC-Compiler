
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "codegen.h"

static ASTNode *child_at(ASTNode *node, int index)
{
    if (node == NULL)
        return NULL;

    ASTNode *child = node->children;

    while (child != NULL && index > 0)
    {
        child = child->next;
        index--;
    }

    return child;
}

static void indent(FILE *file, int level)
{
    for (int i = 0; i < level; i++)
        fprintf(file, "    ");
}

static int fold_integer_expression(ASTNode *node, long long *result)
{
    if (node == NULL)
        return 0;

    if (strcmp(node->kind, "IntegerConstant") == 0)
    {
        char *end;
        long long value = strtoll(node->value, &end, 10);

        if (end == node->value || *end != '\0')
            return 0;

        *result = value;
        return 1;
    }

    if (strcmp(node->kind, "BinaryExpression") != 0)
        return 0;

    ASTNode *left = child_at(node, 0);
    ASTNode *right = child_at(node, 1);

    long long a, b;

    if (!fold_integer_expression(left, &a) ||
        !fold_integer_expression(right, &b))
        return 0;

    if (strcmp(node->value, "+") == 0)
        *result = a + b;
    else if (strcmp(node->value, "-") == 0)
        *result = a - b;
    else if (strcmp(node->value, "*") == 0)
        *result = a * b;
    else if (strcmp(node->value, "/") == 0 && b != 0)
        *result = a / b;
    else if (strcmp(node->value, "%") == 0 && b != 0)
        *result = a % b;
    else
        return 0;

    return 1;
}

static void generate_expression(FILE *file, ASTNode *node)
{
    if (node == NULL)
        return;

    long long folded_result;

    if (fold_integer_expression(node, &folded_result))
    {
        fprintf(file, "%lld", folded_result);
        return;
    }

    if (strcmp(node->kind, "Identifier") == 0 ||
        strcmp(node->kind, "FunctionName") == 0 ||
        strcmp(node->kind, "IntegerConstant") == 0 ||
        strcmp(node->kind, "FloatConstant") == 0 ||
        strcmp(node->kind, "CharConstant") == 0 ||
        strcmp(node->kind, "StringConstant") == 0)
    {
        fprintf(file, "%s", node->value ? node->value : "");
    }
    else if (strcmp(node->kind, "BinaryExpression") == 0)
    {
        fprintf(file, "(");
        generate_expression(file, child_at(node, 0));
        fprintf(file, " %s ", node->value);
        generate_expression(file, child_at(node, 1));
        fprintf(file, ")");
    }
    else if (strcmp(node->kind, "Assignment") == 0)
    {
        generate_expression(file, child_at(node, 0));
        fprintf(file, " %s ", node->value);
        generate_expression(file, child_at(node, 1));
    }
    else if (strcmp(node->kind, "UnaryExpression") == 0)
    {
        fprintf(file, "%s", node->value);
        generate_expression(file, child_at(node, 0));
    }
    else if (strcmp(node->kind, "PrefixIncrement") == 0)
    {
        fprintf(file, "++");
        generate_expression(file, child_at(node, 0));
    }
    else if (strcmp(node->kind, "PrefixDecrement") == 0)
    {
        fprintf(file, "--");
        generate_expression(file, child_at(node, 0));
    }
    else if (strcmp(node->kind, "PostfixIncrement") == 0)
    {
        generate_expression(file, child_at(node, 0));
        fprintf(file, "++");
    }
    else if (strcmp(node->kind, "PostfixDecrement") == 0)
    {
        generate_expression(file, child_at(node, 0));
        fprintf(file, "--");
    }
    else if (strcmp(node->kind, "FunctionCall") == 0)
    {
        generate_expression(file, child_at(node, 0));
        fprintf(file, "(");

        ASTNode *arguments = child_at(node, 1);
        ASTNode *arg = arguments ? arguments->children : NULL;

        while (arg != NULL)
        {
            generate_expression(file, arg);

            if (arg->next != NULL)
                fprintf(file, ", ");

            arg = arg->next;
        }

        fprintf(file, ")");
    }
}

static void generate_statement(FILE *file, ASTNode *node, int level);

static void generate_declaration(FILE *file, ASTNode *node, int level)
{
    ASTNode *type = child_at(node, 0);
    ASTNode *list = child_at(node, 1);

    if (type == NULL)
        return;

    indent(file, level);
    fprintf(file, "%s ", type->value);

    ASTNode *variable = list ? list->children : NULL;

    while (variable != NULL)
    {
        ASTNode *identifier = child_at(variable, 0);
        ASTNode *initializer = child_at(variable, 1);

        if (identifier != NULL)
            fprintf(file, "%s", identifier->value);

        if (initializer != NULL)
        {
            fprintf(file, " = ");
            generate_expression(file, initializer);
        }

        if (variable->next != NULL)
            fprintf(file, ", ");

        variable = variable->next;
    }

    fprintf(file, ";\n");
}

static void generate_parameters(FILE *file, ASTNode *parameters)
{
    ASTNode *parameter = parameters ? parameters->children : NULL;

    while (parameter != NULL)
    {
        ASTNode *type = child_at(parameter, 0);
        ASTNode *identifier = child_at(parameter, 1);

        if (type != NULL && identifier != NULL)
            fprintf(file, "%s %s", type->value, identifier->value);

        if (parameter->next != NULL)
            fprintf(file, ", ");

        parameter = parameter->next;
    }
}

static void generate_statement(FILE *file, ASTNode *node, int level)
{
    if (node == NULL)
        return;

    if (strcmp(node->kind, "Program") == 0 ||
        strcmp(node->kind, "StatementList") == 0)
    {
        ASTNode *child = node->children;

        while (child != NULL)
        {
            generate_statement(file, child, level);
            child = child->next;
        }
    }
    else if (strcmp(node->kind, "FunctionDefinition") == 0)
    {
        ASTNode *type = child_at(node, 0);
        ASTNode *name = child_at(node, 1);
        ASTNode *parameters = child_at(node, 2);
        ASTNode *body = child_at(node, 3);

        if (type == NULL || name == NULL)
            return;

        fprintf(file, "%s %s(",
                type->value, name->value);

        generate_parameters(file, parameters);

        fprintf(file, ")\n");

        generate_statement(file, body, level);
        fprintf(file, "\n");
    }
    else if (strcmp(node->kind, "Block") == 0)
    {
        indent(file, level);
        fprintf(file, "{\n");

        generate_statement(file, child_at(node, 0), level + 1);

        indent(file, level);
        fprintf(file, "}\n");
    }
    else if (strcmp(node->kind, "Declaration") == 0)
    {
        generate_declaration(file, node, level);
    }
    else if (strcmp(node->kind, "ExpressionStatement") == 0)
    {
        indent(file, level);
        generate_expression(file, child_at(node, 0));
        fprintf(file, ";\n");
    }
    else if (strcmp(node->kind, "EmptyStatement") == 0)
    {
        indent(file, level);
        fprintf(file, ";\n");
    }
    else if (strcmp(node->kind, "IfStatement") == 0)
    {
        indent(file, level);
        fprintf(file, "if (");
        generate_expression(file, child_at(node, 0));
        fprintf(file, ")\n");

        generate_statement(file, child_at(node, 1), level);
    }
    else if (strcmp(node->kind, "IfElseStatement") == 0)
    {
        indent(file, level);
        fprintf(file, "if (");
        generate_expression(file, child_at(node, 0));
        fprintf(file, ")\n");

        generate_statement(file, child_at(node, 1), level);

        indent(file, level);
        fprintf(file, "else\n");

        generate_statement(file, child_at(node, 2), level);
    }
    else if (strcmp(node->kind, "WhileStatement") == 0)
    {
        indent(file, level);
        fprintf(file, "while (");
        generate_expression(file, child_at(node, 0));
        fprintf(file, ")\n");

        generate_statement(file, child_at(node, 1), level);
    }
    else if (strcmp(node->kind, "ForStatement") == 0)
    {
        indent(file, level);
        fprintf(file, "for (");

        ASTNode *init = child_at(node, 0);
        ASTNode *condition = child_at(node, 1);
        ASTNode *update = child_at(node, 2);

        if (init != NULL &&
            strcmp(init->kind, "EmptyExpression") != 0)
            generate_expression(file, init);

        fprintf(file, "; ");

        if (condition != NULL &&
            strcmp(condition->kind, "EmptyExpression") != 0)
            generate_expression(file, condition);

        fprintf(file, "; ");

        if (update != NULL &&
            strcmp(update->kind, "EmptyExpression") != 0)
            generate_expression(file, update);

        fprintf(file, ")\n");

        generate_statement(file, child_at(node, 3), level);
    }
    else if (strcmp(node->kind, "ReturnStatement") == 0)
    {
        indent(file, level);
        fprintf(file, "return");

        ASTNode *expression = child_at(node, 0);

        if (expression != NULL &&
            strcmp(expression->kind, "EmptyExpression") != 0)
        {
            fprintf(file, " ");
            generate_expression(file, expression);
        }

        fprintf(file, ";\n");
    }
    else if (strcmp(node->kind, "Break") == 0)
    {
        indent(file, level);
        fprintf(file, "break;\n");
    }
    else if (strcmp(node->kind, "Continue") == 0)
    {
        indent(file, level);
        fprintf(file, "continue;\n");
    }
}

int generate_c_code(ASTNode *root, const char *filename)
{
    if (root == NULL || filename == NULL)
        return 1;

    FILE *file = fopen(filename, "w");

    if (file == NULL)
    {
        perror("Could not create generated C file");
        return 1;
    }

    fprintf(file, "#include <stdio.h>\n\n");

    generate_statement(file, root, 0);

    if (fclose(file) != 0)
    {
        perror("Could not save generated C file");
        return 1;
    }

    return 0;
}
