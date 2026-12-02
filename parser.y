
%{
#include <stdio.h>
#include <stdlib.h>
#include "ast.h"
#include "semantic.h"
#include "tac.h"
#include "codegen.h"

int yylex(void);
void yyerror(const char *s);

int syntax_error_count = 0;
extern int error_count;
ASTNode *ast_root = NULL;

static ASTNode *make_node(const char *kind, const char *value)
{
    return ast_create(kind, value);
}

static ASTNode *make_leaf(const char *kind, char *value)
{
    ASTNode *node = ast_create(kind, value);
    free(value);
    return node;
}

static ASTNode *make_binary(const char *op, ASTNode *left, ASTNode *right)
{
    ASTNode *node = make_node("BinaryExpression", op);
    ast_add_child(node, left);
    ast_add_child(node, right);
    return node;
}
%}

%union {
    char *str;
    void *node;
}

%token INT FLOAT DOUBLE CHAR VOID
%token IF ELSE WHILE FOR
%token RETURN BREAK CONTINUE

%token <str> IDENTIFIER
%token <str> INT_CONSTANT FLOAT_CONSTANT
%token <str> CHAR_CONSTANT STRING_CONSTANT

%token PLUS MINUS MULTIPLY DIVIDE MODULO
%token ASSIGN EQ NE LE GE LT GT
%token AND OR NOT
%token INCREMENT DECREMENT
%token PLUS_ASSIGN MINUS_ASSIGN
%token MULT_ASSIGN DIV_ASSIGN

%token SEMICOLON COMMA
%token LPAREN RPAREN
%token LBRACE RBRACE

%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE

%type <node> program
%type <node> external_list external
%type <node> function_definition
%type <node> parameter_list_opt parameter_list parameter
%type <node> type
%type <node> declaration declarator_list declarator
%type <node> compound_statement
%type <node> statement_list_opt statement_list statement
%type <node> expression_statement
%type <node> if_statement while_statement for_statement
%type <node> expression_opt return_statement
%type <node> expression assignment_expression
%type <node> logical_or_expression logical_and_expression
%type <node> equality_expression relational_expression
%type <node> additive_expression multiplicative_expression
%type <node> unary_expression postfix_expression
%type <node> primary_expression
%type <node> argument_list_opt argument_list

%type <str> assignment_operator

%start program

%%

program:
    external_list
    {
        ast_root = $1;
        $$ = $1;
    }
    ;

external_list:
    external
    {
        $$ = make_node("Program", NULL);
        ast_add_child($$, $1);
    }
    |
    external_list external
    {
        ast_add_child($1, $2);
        $$ = $1;
    }
    ;

external:
    declaration
    {
        $$ = $1;
    }
    |
    function_definition
    {
        $$ = $1;
    }
    ;

function_definition:
    type IDENTIFIER LPAREN parameter_list_opt RPAREN compound_statement
    {
        $$ = make_node("FunctionDefinition", NULL);
        ast_add_child($$, $1);
        ast_add_child($$, make_leaf("FunctionName", $2));
        ast_add_child($$, $4);
        ast_add_child($$, $6);
    }
    ;

parameter_list_opt:
    parameter_list
    {
        $$ = $1;
    }
    |
    {
        $$ = make_node("Parameters", NULL);
    }
    ;

parameter_list:
    parameter
    {
        $$ = make_node("Parameters", NULL);
        ast_add_child($$, $1);
    }
    |
    parameter_list COMMA parameter
    {
        ast_add_child($1, $3);
        $$ = $1;
    }
    ;

parameter:
    type IDENTIFIER
    {
        $$ = make_node("Parameter", NULL);
        ast_add_child($$, $1);
        ast_add_child($$, make_leaf("Identifier", $2));
    }
    ;

type:
    INT
    {
        $$ = make_node("Type", "int");
    }
    |
    FLOAT
    {
        $$ = make_node("Type", "float");
    }
    |
    DOUBLE
    {
        $$ = make_node("Type", "double");
    }
    |
    CHAR
    {
        $$ = make_node("Type", "char");
    }
    |
    VOID
    {
        $$ = make_node("Type", "void");
    }
    ;

declaration:
    type declarator_list SEMICOLON
    {
        $$ = make_node("Declaration", NULL);
        ast_add_child($$, $1);
        ast_add_child($$, $2);
    }
    ;

declarator_list:
    declarator
    {
        $$ = make_node("DeclaratorList", NULL);
        ast_add_child($$, $1);
    }
    |
    declarator_list COMMA declarator
    {
        ast_add_child($1, $3);
        $$ = $1;
    }
    ;

declarator:
    IDENTIFIER
    {
        $$ = make_node("VariableDeclaration", NULL);
        ast_add_child($$, make_leaf("Identifier", $1));
    }
    |
    IDENTIFIER ASSIGN assignment_expression
    {
        $$ = make_node("VariableDeclaration", NULL);
        ast_add_child($$, make_leaf("Identifier", $1));
        ast_add_child($$, $3);
    }
    ;

compound_statement:
    LBRACE statement_list_opt RBRACE
    {
        $$ = make_node("Block", NULL);
        ast_add_child($$, $2);
    }
    ;

statement_list_opt:
    statement_list
    {
        $$ = $1;
    }
    |
    {
        $$ = make_node("StatementList", NULL);
    }
    ;

statement_list:
    statement
    {
        $$ = make_node("StatementList", NULL);
        ast_add_child($$, $1);
    }
    |
    statement_list statement
    {
        ast_add_child($1, $2);
        $$ = $1;
    }
    ;

statement:
    declaration
    {
        $$ = $1;
    }
    |
    expression_statement
    {
        $$ = $1;
    }
    |
    compound_statement
    {
        $$ = $1;
    }
    |
    if_statement
    {
        $$ = $1;
    }
    |
    while_statement
    {
        $$ = $1;
    }
    |
    for_statement
    {
        $$ = $1;
    }
    |
    return_statement
    {
        $$ = $1;
    }
    |
    BREAK SEMICOLON
    {
        $$ = make_node("Break", NULL);
    }
    |
    CONTINUE SEMICOLON
    {
        $$ = make_node("Continue", NULL);
    }
    ;

expression_statement:
    expression SEMICOLON
    {
        $$ = make_node("ExpressionStatement", NULL);
        ast_add_child($$, $1);
    }
    |
    SEMICOLON
    {
        $$ = make_node("EmptyStatement", NULL);
    }
    ;

if_statement:
    IF LPAREN expression RPAREN statement %prec LOWER_THAN_ELSE
    {
        $$ = make_node("IfStatement", NULL);
        ast_add_child($$, $3);
        ast_add_child($$, $5);
    }
    |
    IF LPAREN expression RPAREN statement ELSE statement
    {
        $$ = make_node("IfElseStatement", NULL);
        ast_add_child($$, $3);
        ast_add_child($$, $5);
        ast_add_child($$, $7);
    }
    ;

while_statement:
    WHILE LPAREN expression RPAREN statement
    {
        $$ = make_node("WhileStatement", NULL);
        ast_add_child($$, $3);
        ast_add_child($$, $5);
    }
    ;

for_statement:
    FOR LPAREN expression_opt SEMICOLON
    expression_opt SEMICOLON
    expression_opt RPAREN statement
    {
        $$ = make_node("ForStatement", NULL);
        ast_add_child($$, $3);
        ast_add_child($$, $5);
        ast_add_child($$, $7);
        ast_add_child($$, $9);
    }
    ;

expression_opt:
    expression
    {
        $$ = $1;
    }
    |
    {
        $$ = make_node("EmptyExpression", NULL);
    }
    ;

return_statement:
    RETURN expression_opt SEMICOLON
    {
        $$ = make_node("ReturnStatement", NULL);
        ast_add_child($$, $2);
    }
    ;

expression:
    assignment_expression
    {
        $$ = $1;
    }
    ;

assignment_expression:
    logical_or_expression
    {
        $$ = $1;
    }
    |
    IDENTIFIER assignment_operator assignment_expression
    {
        $$ = make_node("Assignment", $2);
        ast_add_child($$, make_leaf("Identifier", $1));
        ast_add_child($$, $3);
    }
    ;

assignment_operator:
    ASSIGN
    {
        $$ = "=";
    }
    |
    PLUS_ASSIGN
    {
        $$ = "+=";
    }
    |
    MINUS_ASSIGN
    {
        $$ = "-=";
    }
    |
    MULT_ASSIGN
    {
        $$ = "*=";
    }
    |
    DIV_ASSIGN
    {
        $$ = "/=";
    }
    ;

logical_or_expression:
    logical_and_expression
    {
        $$ = $1;
    }
    |
    logical_or_expression OR logical_and_expression
    {
        $$ = make_binary("||", $1, $3);
    }
    ;

logical_and_expression:
    equality_expression
    {
        $$ = $1;
    }
    |
    logical_and_expression AND equality_expression
    {
        $$ = make_binary("&&", $1, $3);
    }
    ;

equality_expression:
    relational_expression
    {
        $$ = $1;
    }
    |
    equality_expression EQ relational_expression
    {
        $$ = make_binary("==", $1, $3);
    }
    |
    equality_expression NE relational_expression
    {
        $$ = make_binary("!=", $1, $3);
    }
    ;

relational_expression:
    additive_expression
    {
        $$ = $1;
    }
    |
    relational_expression LT additive_expression
    {
        $$ = make_binary("<", $1, $3);
    }
    |
    relational_expression GT additive_expression
    {
        $$ = make_binary(">", $1, $3);
    }
    |
    relational_expression LE additive_expression
    {
        $$ = make_binary("<=", $1, $3);
    }
    |
    relational_expression GE additive_expression
    {
        $$ = make_binary(">=", $1, $3);
    }
    ;

additive_expression:
    multiplicative_expression
    {
        $$ = $1;
    }
    |
    additive_expression PLUS multiplicative_expression
    {
        $$ = make_binary("+", $1, $3);
    }
    |
    additive_expression MINUS multiplicative_expression
    {
        $$ = make_binary("-", $1, $3);
    }
    ;

multiplicative_expression:
    unary_expression
    {
        $$ = $1;
    }
    |
    multiplicative_expression MULTIPLY unary_expression
    {
        $$ = make_binary("*", $1, $3);
    }
    |
    multiplicative_expression DIVIDE unary_expression
    {
        $$ = make_binary("/", $1, $3);
    }
    |
    multiplicative_expression MODULO unary_expression
    {
        $$ = make_binary("%", $1, $3);
    }
    ;

unary_expression:
    postfix_expression
    {
        $$ = $1;
    }
    |
    PLUS unary_expression
    {
        $$ = make_node("UnaryExpression", "+");
        ast_add_child($$, $2);
    }
    |
    MINUS unary_expression
    {
        $$ = make_node("UnaryExpression", "-");
        ast_add_child($$, $2);
    }
    |
    NOT unary_expression
    {
        $$ = make_node("UnaryExpression", "!");
        ast_add_child($$, $2);
    }
    |
    INCREMENT IDENTIFIER
    {
        $$ = make_node("PrefixIncrement", NULL);
        ast_add_child($$, make_leaf("Identifier", $2));
    }
    |
    DECREMENT IDENTIFIER
    {
        $$ = make_node("PrefixDecrement", NULL);
        ast_add_child($$, make_leaf("Identifier", $2));
    }
    ;

postfix_expression:
    primary_expression
    {
        $$ = $1;
    }
    |
    IDENTIFIER INCREMENT
    {
        $$ = make_node("PostfixIncrement", NULL);
        ast_add_child($$, make_leaf("Identifier", $1));
    }
    |
    IDENTIFIER DECREMENT
    {
        $$ = make_node("PostfixDecrement", NULL);
        ast_add_child($$, make_leaf("Identifier", $1));
    }
    |
    IDENTIFIER LPAREN argument_list_opt RPAREN
    {
        $$ = make_node("FunctionCall", NULL);
        ast_add_child($$, make_leaf("FunctionName", $1));
        ast_add_child($$, $3);
    }
    ;

primary_expression:
    IDENTIFIER
    {
        $$ = make_leaf("Identifier", $1);
    }
    |
    INT_CONSTANT
    {
        $$ = make_leaf("IntegerConstant", $1);
    }
    |
    FLOAT_CONSTANT
    {
        $$ = make_leaf("FloatConstant", $1);
    }
    |
    CHAR_CONSTANT
    {
        $$ = make_leaf("CharConstant", $1);
    }
    |
    STRING_CONSTANT
    {
        $$ = make_leaf("StringConstant", $1);
    }
    |
    LPAREN expression RPAREN
    {
        $$ = $2;
    }
    ;

argument_list_opt:
    argument_list
    {
        $$ = $1;
    }
    |
    {
        $$ = make_node("Arguments", NULL);
    }
    ;

argument_list:
    assignment_expression
    {
        $$ = make_node("Arguments", NULL);
        ast_add_child($$, $1);
    }
    |
    argument_list COMMA assignment_expression
    {
        ast_add_child($1, $3);
        $$ = $1;
    }
    ;

%%

void yyerror(const char *s)
{
    fprintf(stderr, "Syntax Error: %s\n", s);
    syntax_error_count++;
}


int main(void)
{
    printf("========== MINI C COMPILER ==========\n");
    printf("========== SYNTAX ANALYSIS ==========\n\n");

    int result = yyparse();

    if (result == 0 &&
        syntax_error_count == 0 &&
        error_count == 0)
    {
        printf("\nSyntax Analysis Successful!\n");

        printf("\n========== ABSTRACT SYNTAX TREE ==========\n");
        ast_print(ast_root, 0);

        printf("\n========== SEMANTIC ANALYSIS ==========\n");
        int semantic_result = semantic_analyze(ast_root);

        if (semantic_result == 0)
        {
            printf("\n========== THREE ADDRESS CODE ==========\n");

            TAC *tac_code = tac_generate(ast_root);

            tac_code = tac_optimize(tac_code);

            tac_print(tac_code);

            tac_free(tac_code);

printf("\n========== C CODE GENERATION ==========\n");

if (generate_c_code(ast_root, "generated.c") == 0)
{
    printf("C Code Generated Successfully!\n");
    printf("Generated file: generated.c\n");
}
else
{
    printf("C Code Generation Failed!\n");
}
        }

        ast_free(ast_root);

        return semantic_result == 0 ? 0 : 1;
    }

    printf("\nSyntax Analysis Failed!\n");

    ast_free(ast_root);

    return 1;
}