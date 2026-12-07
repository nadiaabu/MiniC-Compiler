%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"
#include "ast.h"
#include "semantic.h"
#include "ir.h"
#include "qbe.h"
#include <unistd.h>
#include <sys/wait.h>


static ASTNode *ast_root = NULL;
static int current_token_line = 1;
static int current_token_column = 1;

int yylex(void);
void yyerror(const char *message);

static char *copy_text(const char *text)
{
    size_t length = strlen(text) + 1;
    char *copy = malloc(length);

    if (copy != NULL)
        memcpy(copy, text, length);

    return copy;
}

static ASTNode *new_node(const char *kind, const char *value)
{
    ASTNode *node = malloc(sizeof(ASTNode));

    if (node == NULL)
    {
        fprintf(stderr, "Memory allocation failed.\n");
        exit(EXIT_FAILURE);
    }

    node->kind = copy_text(kind);
    node->value = value ? copy_text(value) : NULL;
    node->line = current_token_line;
    node->column = current_token_column;
    node->first_child = NULL;
    node->next_sibling = NULL;

    return node;
}

static ASTNode *add_child(ASTNode *parent, ASTNode *child)
{
    ASTNode *current;

    if (parent == NULL || child == NULL)
        return parent;

    if (parent->first_child == NULL)
    {
        parent->first_child = child;
        return parent;
    }

    current = parent->first_child;

    while (current->next_sibling != NULL)
        current = current->next_sibling;

    current->next_sibling = child;

    return parent;
}

static void print_ast(ASTNode *node, int level)
{
    while (node != NULL)
    {
        for (int i = 0; i < level; i++)
            printf("  ");

        printf("%s", node->kind);

        if (node->value != NULL)
            printf(": %s", node->value);
        printf(" [%d:%d]\n", node->line, node->column);

        print_ast(node->first_child, level + 1);
        node = node->next_sibling;
    }
}

static int parameters_have_names(ASTNode *parameters)
{
    ASTNode *parameter_list;
    ASTNode *parameter;

    if (parameters == NULL || parameters->value != NULL)
        return 1;

    parameter_list = parameters->first_child;

    if (parameter_list == NULL)
        return 1;

    parameter = parameter_list->first_child;

    while (parameter != NULL)
    {
        if (parameter->first_child == NULL ||
            parameter->first_child->next_sibling == NULL)
        {
            return 0;
        }

        parameter = parameter->next_sibling;
    }

    return 1;
}
%}

%union
{
    struct ASTNode *node;
    char *text;
}

%token INT VOID IF ELSE WHILE FOR BREAK CONTINUE RETURN
%token PLUS MINUS MULTIPLY DIVIDE MODULO
%token LESS LESS_EQUAL GREATER GREATER_EQUAL
%token EQUAL NOT_EQUAL NOT AND OR ASSIGN
%token LPAREN RPAREN LBRACE RBRACE SEMICOLON COMMA
%token UNSUPPORTED INVALID

%token <text> IDENTIFIER INTEGER_LITERAL

%type <node> program external_list external
%type <node> return_type
%type <node> parameters parameter_list parameter
%type <node> block block_items block_item local_decl
%type <node> statement expr_stmt if_stmt while_stmt for_stmt
%type <node> for_init opt_expr opt_return
%type <node> assignment_expr logical_or logical_and equality
%type <node> relational additive multiplicative unary primary
%type <node> opt_args arg_list

%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE

%start program

%%

program
    : external_list
      {
          $$ = new_node("Program", NULL);
          add_child($$, $1);
          ast_root = $$;
      }
    ;

external_list
    : /* empty */
      {
          $$ = new_node("ExternalList", NULL);
      }
    | external_list external
      {
          add_child($1, $2);
          $$ = $1;
      }
    ;

external
    : return_type IDENTIFIER LPAREN parameters RPAREN SEMICOLON
      {
          $$ = new_node("FunctionDeclaration", $2);
          add_child($$, $1);
          add_child($$, $4);
      }
    | return_type IDENTIFIER LPAREN parameters RPAREN block
      {
          if (!parameters_have_names($4))
          {
              yyerror("Function definition parameters must have identifiers");
              YYERROR;
          }

          $$ = new_node("FunctionDefinition", $2);
          add_child($$, $1);
          add_child($$, $4);
          add_child($$, $6);
      }
    ;

return_type
    : INT
      {
          $$ = new_node("ReturnType", "int");
      }
    | VOID
      {
          $$ = new_node("ReturnType", "void");
      }
    ;

parameters
    : VOID
      {
          $$ = new_node("Parameters", "void");
      }
    | parameter_list
      {
          $$ = new_node("Parameters", NULL);
          add_child($$, $1);
      }
    ;

parameter_list
    : parameter
      {
          $$ = new_node("ParameterList", NULL);
          add_child($$, $1);
      }
    | parameter_list COMMA parameter
      {
          add_child($1, $3);
          $$ = $1;
      }
    ;
parameter
    : INT
      {
          $$ = new_node("Parameter", NULL);
          add_child($$, new_node("ParameterType", "int"));
      }
    | INT IDENTIFIER
      {
          $$ = new_node("Parameter", NULL);
          add_child($$, new_node("ParameterType", "int"));
          add_child($$, new_node("Identifier", $2));
      }
    ;
block
    : LBRACE block_items RBRACE
      {
          $$ = new_node("Block", NULL);
          add_child($$, $2);
      }
    ;

block_items
    : /* empty */
      {
          $$ = new_node("BlockItems", NULL);
      }
    | block_items block_item
      {
          add_child($1, $2);
          $$ = $1;
      }
    ;

block_item
    : local_decl
      {
          $$ = $1;
      }
    | statement
      {
          $$ = $1;
      }
    ;

local_decl
    : INT IDENTIFIER SEMICOLON
      {
          $$ = new_node("LocalDeclaration", $2);
      }
    | INT IDENTIFIER ASSIGN assignment_expr SEMICOLON
      {
          $$ = new_node("LocalDeclaration", $2);
          add_child($$, $4);
      }
    ;

statement
    : block
      {
          $$ = $1;
      }
    | expr_stmt
      {
          $$ = $1;
      }
    | if_stmt
      {
          $$ = $1;
      }
    | while_stmt
      {
          $$ = $1;
      }
    | for_stmt
      {
          $$ = $1;
      }
    | BREAK SEMICOLON
      {
          $$ = new_node("BreakStatement", NULL);
      }
    | CONTINUE SEMICOLON
      {
          $$ = new_node("ContinueStatement", NULL);
      }
    | RETURN opt_return SEMICOLON
      {
          $$ = new_node("ReturnStatement", NULL);
          add_child($$, $2);
      }
    ;

opt_return
    : /* empty */
      {
          $$ = NULL;
      }
    | assignment_expr
      {
          $$ = $1;
      }
    ;

expr_stmt
    : SEMICOLON
      {
          $$ = new_node("EmptyStatement", NULL);
      }
    | assignment_expr SEMICOLON
      {
          $$ = new_node("ExpressionStatement", NULL);
          add_child($$, $1);
      }
    ;

if_stmt
    : IF LPAREN assignment_expr RPAREN statement %prec LOWER_THAN_ELSE
      {
          $$ = new_node("IfStatement", NULL);
          add_child($$, $3);
          add_child($$, $5);
      }
    | IF LPAREN assignment_expr RPAREN statement ELSE statement
      {
          $$ = new_node("IfElseStatement", NULL);
          add_child($$, $3);
          add_child($$, $5);
          add_child($$, $7);
      }
    ;

while_stmt
    : WHILE LPAREN assignment_expr RPAREN statement
      {
          $$ = new_node("WhileStatement", NULL);
          add_child($$, $3);
          add_child($$, $5);
      }
    ;

for_stmt
    : FOR LPAREN for_init opt_expr SEMICOLON opt_expr RPAREN statement
      {
          $$ = new_node("ForStatement", NULL);
          add_child($$, $3);
          add_child($$, $4);
          add_child($$, $6);
          add_child($$, $8);
      }
    ;

for_init
    : local_decl
      {
          $$ = $1;
      }
    | opt_expr SEMICOLON
      {
          $$ = new_node("ForInitializer", NULL);
          add_child($$, $1);
      }
    ;

opt_expr
    : /* empty */
      {
          $$ = new_node("EmptyExpression", NULL);
      }
    | assignment_expr
      {
          $$ = $1;
      }
    ;

assignment_expr
    : logical_or
      {
          $$ = $1;
      }
    | logical_or ASSIGN assignment_expr
      {
          $$ = new_node("Assignment", "=");
          add_child($$, $1);
          add_child($$, $3);
      }
    ;

logical_or
    : logical_and
      {
          $$ = $1;
      }
    | logical_or OR logical_and
      {
          $$ = new_node("LogicalExpression", "||");
          add_child($$, $1);
          add_child($$, $3);
      }
    ;

logical_and
    : equality
      {
          $$ = $1;
      }
    | logical_and AND equality
      {
          $$ = new_node("LogicalExpression", "&&");
          add_child($$, $1);
          add_child($$, $3);
      }
    ;

equality
    : relational
      {
          $$ = $1;
      }
    | equality EQUAL relational
      {
          $$ = new_node("EqualityExpression", "==");
          add_child($$, $1);
          add_child($$, $3);
      }
    | equality NOT_EQUAL relational
      {
          $$ = new_node("EqualityExpression", "!=");
          add_child($$, $1);
          add_child($$, $3);
      }
    ;

relational
    : additive
      {
          $$ = $1;
      }
    | relational LESS additive
      {
          $$ = new_node("RelationalExpression", "<");
          add_child($$, $1);
          add_child($$, $3);
      }
    | relational LESS_EQUAL additive
      {
          $$ = new_node("RelationalExpression", "<=");
          add_child($$, $1);
          add_child($$, $3);
      }
    | relational GREATER additive
      {
          $$ = new_node("RelationalExpression", ">");
          add_child($$, $1);
          add_child($$, $3);
      }
    | relational GREATER_EQUAL additive
      {
          $$ = new_node("RelationalExpression", ">=");
          add_child($$, $1);
          add_child($$, $3);
      }
    ;

additive
    : multiplicative
      {
          $$ = $1;
      }
    | additive PLUS multiplicative
      {
          $$ = new_node("AdditiveExpression", "+");
          add_child($$, $1);
          add_child($$, $3);
      }
    | additive MINUS multiplicative
      {
          $$ = new_node("AdditiveExpression", "-");
          add_child($$, $1);
          add_child($$, $3);
      }
    ;

multiplicative
    : unary
      {
          $$ = $1;
      }
    | multiplicative MULTIPLY unary
      {
          $$ = new_node("MultiplicativeExpression", "*");
          add_child($$, $1);
          add_child($$, $3);
      }
    | multiplicative DIVIDE unary
      {
          $$ = new_node("MultiplicativeExpression", "/");
          add_child($$, $1);
          add_child($$, $3);
      }
    | multiplicative MODULO unary
      {
          $$ = new_node("MultiplicativeExpression", "%");
          add_child($$, $1);
          add_child($$, $3);
      }
    ;

unary
    : PLUS unary
      {
          $$ = new_node("UnaryExpression", "+");
          add_child($$, $2);
      }
    | MINUS unary
      {
          $$ = new_node("UnaryExpression", "-");
          add_child($$, $2);
      }
    | NOT unary
      {
          $$ = new_node("UnaryExpression", "!");
          add_child($$, $2);
      }
    | primary
      {
          $$ = $1;
      }
    ;

primary
    : INTEGER_LITERAL
      {
          $$ = new_node("IntegerLiteral", $1);
      }
    | IDENTIFIER
      {
          $$ = new_node("Identifier", $1);
      }
    | IDENTIFIER LPAREN opt_args RPAREN
      {
          $$ = new_node("FunctionCall", $1);
          add_child($$, $3);
      }
    | LPAREN assignment_expr RPAREN
      {
          $$ = new_node("ParenthesizedExpression", NULL);
          add_child($$, $2);
      }
    ;

opt_args
    : /* empty */
      {
          $$ = NULL;
      }
    | arg_list
      {
          $$ = $1;
      }
    ;

arg_list
    : assignment_expr
      {
          $$ = new_node("ArgumentList", NULL);
          add_child($$, $1);
      }
    | arg_list COMMA assignment_expr
      {
          add_child($1, $3);
          $$ = $1;
      }
    ;

%%

int yylex(void)
{
    Token token = lexer_next_token();
    current_token_line = token.line;
    current_token_column = token.column;

    switch (token.type)
    {
        case TOKEN_EOF: return 0;

        case TOKEN_INT: return INT;
        case TOKEN_VOID: return VOID;
        case TOKEN_IF: return IF;
        case TOKEN_ELSE: return ELSE;
        case TOKEN_WHILE: return WHILE;
        case TOKEN_FOR: return FOR;
        case TOKEN_BREAK: return BREAK;
        case TOKEN_CONTINUE: return CONTINUE;
        case TOKEN_RETURN: return RETURN;

        case TOKEN_IDENTIFIER:
            yylval.text = copy_text(token.lexeme);
            return IDENTIFIER;

        case TOKEN_INTEGER:
            yylval.text = copy_text(token.lexeme);
            return INTEGER_LITERAL;

        case TOKEN_PLUS: return PLUS;
        case TOKEN_MINUS: return MINUS;
        case TOKEN_MULTIPLY: return MULTIPLY;
        case TOKEN_DIVIDE: return DIVIDE;
        case TOKEN_MODULO: return MODULO;

        case TOKEN_LESS: return LESS;
        case TOKEN_LESS_EQUAL: return LESS_EQUAL;
        case TOKEN_GREATER: return GREATER;
        case TOKEN_GREATER_EQUAL: return GREATER_EQUAL;
        case TOKEN_EQUAL: return EQUAL;
        case TOKEN_NOT_EQUAL: return NOT_EQUAL;

        case TOKEN_NOT: return NOT;
        case TOKEN_AND: return AND;
        case TOKEN_OR: return OR;
        case TOKEN_ASSIGN: return ASSIGN;

        case TOKEN_LPAREN: return LPAREN;
        case TOKEN_RPAREN: return RPAREN;
        case TOKEN_LBRACE: return LBRACE;
        case TOKEN_RBRACE: return RBRACE;
        case TOKEN_SEMICOLON: return SEMICOLON;
        case TOKEN_COMMA: return COMMA;

        case TOKEN_UNSUPPORTED_OPERATOR:
            fprintf(stderr, "UNSUPPORTED_FEATURE: %s:%d:%d: unsupported operator '%s'\n",
                    token.source_path, token.line, token.column, token.lexeme);
            return UNSUPPORTED;

        case TOKEN_ERROR:
            fprintf(stderr, "LEXICAL_ERROR: %s:%d:%d: %s\n",
                    token.source_path, token.line, token.column, token.error_message);
            return INVALID;
    }

    return INVALID;
}

void yyerror(const char *message)
{
    fprintf(stderr, "SYNTAX_ERROR: %s\n", message);
}


static const char *token_name(TokenType t)
{
    switch (t) {
        case TOKEN_EOF: return "EOF"; case TOKEN_INT: return "INT";
        case TOKEN_VOID: return "VOID"; case TOKEN_IF: return "IF";
        case TOKEN_ELSE: return "ELSE"; case TOKEN_WHILE: return "WHILE";
        case TOKEN_FOR: return "FOR"; case TOKEN_BREAK: return "BREAK";
        case TOKEN_CONTINUE: return "CONTINUE"; case TOKEN_RETURN: return "RETURN";
        case TOKEN_IDENTIFIER: return "IDENTIFIER"; case TOKEN_INTEGER: return "INTEGER";
        case TOKEN_PLUS: return "PLUS"; case TOKEN_MINUS: return "MINUS";
        case TOKEN_MULTIPLY: return "MULTIPLY"; case TOKEN_DIVIDE: return "DIVIDE";
        case TOKEN_MODULO: return "MODULO"; case TOKEN_LESS: return "LESS";
        case TOKEN_LESS_EQUAL: return "LESS_EQUAL"; case TOKEN_GREATER: return "GREATER";
        case TOKEN_GREATER_EQUAL: return "GREATER_EQUAL"; case TOKEN_EQUAL: return "EQUAL";
        case TOKEN_NOT_EQUAL: return "NOT_EQUAL"; case TOKEN_NOT: return "NOT";
        case TOKEN_AND: return "AND"; case TOKEN_OR: return "OR";
        case TOKEN_ASSIGN: return "ASSIGN"; case TOKEN_LPAREN: return "LPAREN";
        case TOKEN_RPAREN: return "RPAREN"; case TOKEN_LBRACE: return "LBRACE";
        case TOKEN_RBRACE: return "RBRACE"; case TOKEN_SEMICOLON: return "SEMICOLON";
        case TOKEN_COMMA: return "COMMA"; case TOKEN_UNSUPPORTED_OPERATOR: return "UNSUPPORTED_OPERATOR";
        case TOKEN_ERROR: return "LEXICAL_ERROR";
    }
    return "UNKNOWN";
}

static int make_default_output(const char *input, char *output, size_t cap)
{
    size_t n = strlen(input);
    const char *dot = strrchr(input, '.');
    if (!dot || (strcmp(dot, ".cm") != 0 && strcmp(dot, ".c") != 0)) return 0;
    size_t stem = (size_t)(dot - input);
    if (stem + 3 >= cap) return 0;
    memcpy(output, input, stem);
    memcpy(output + stem, ".s", 3);
    (void)n;
    return 1;
}

static int run_qbe_backend(const char *ssa_path, const char *assembly_path)
{
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        char *const args[] = {"qbe", "-t", "amd64_sysv", "-o", (char *)assembly_path, (char *)ssa_path, NULL};
        execvp(args[0], args);
        perror("cminorcc: cannot execute qbe");
        _exit(127);
    }
    int status = 0;
    if (waitpid(pid, &status, 0) < 0) return -1;
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    return 128;
}

int main(int argc, char *argv[])
{
    enum { MODE_DEFAULT, MODE_CHECK, MODE_TOKENS, MODE_AST, MODE_SYMBOLS, MODE_IR, MODE_BACKEND_IR } mode = MODE_DEFAULT;
    int mode_set = 0;
    const char *source_file = NULL;
    const char *output_arg = NULL;
    int backend_qbe = 1;

    for (int i = 1; i < argc; ++i) {
        const char *a = argv[i];
        if (strcmp(a, "--help") == 0 || strcmp(a, "-h") == 0) {
            puts("C Minor Compiler\nUsage: cminorcc [options] source.cm [-o output]\n\n"
                 "  --check             Run syntax and semantic checks only\n"
                 "  --dump-tokens       Print lexical tokens\n"
                 "  --dump-ast          Print the abstract syntax tree\n"
                 "  --dump-symbols      Print symbol and function tables\n"
                 "  --dump-ir           Print student three-address-code IR\n"
                 "  --emit-backend-ir   Emit QBE IL (.ssa) to stdout or -o PATH\n"
                 "  --backend=qbe       Select QBE amd64 System V backend\n"
                 "  --capabilities      Describe implemented language/backend\n"
                 "  --version           Print compiler version\n"
                 "  -o PATH             Output assembly (.s), or backend IL with --emit-backend-ir");
            return 0;
        }
        if (strcmp(a, "--version") == 0) { puts("C Minor Compiler 1.0 (QBE backend)"); return 0; }
        if (strcmp(a, "--capabilities") == 0) {
            puts("C Minor Compiler Capabilities\n"
                 "Language: C Minor course subset (signed 32-bit int; void functions)\n"
                 "Target: Linux x86-64, System V AMD64 ABI, ELF/GNU assembly\n"
                 "Backend: QBE IL -> amd64_sysv assembly\n"
                 "Backend executable: qbe; use a QBE 1.3-compatible release (installed version is not queried)\n"
                 "Source: exactly one .cm or .c file; no preprocessing\n"
                 "Limits: 32768 input bytes; 4000 tokens; 16 block/expression nesting; 32 functions; 6 parameters; 64 locals per block; 2048 characters per line\n"
                 "Excluded: globals, pointers, arrays, structs, strings, floating point, bitwise operators, external library calls, separate translation units\n"
                 "Student IR: three-address code; backend IL: QBE\n"
                 "Options: --check --dump-tokens --dump-ast --dump-symbols --dump-ir --emit-backend-ir --help --version --backend=qbe\n"
                 "Optional optimization: not implemented");
            return 0;
        }
        if (strcmp(a, "--backend=qbe") == 0) { backend_qbe = 1; continue; }
        if (strcmp(a, "--backend=llvm") == 0) { fprintf(stderr, "COMMAND_ERROR: LLVM backend is not implemented; use --backend=qbe.\n"); return 2; }
        if (strcmp(a, "-o") == 0) {
            if (++i >= argc || output_arg) { fprintf(stderr, "COMMAND_ERROR: -o requires exactly one output path.\n"); return 2; }
            output_arg = argv[i]; continue;
        }
        int requested = -1;
        if (!strcmp(a, "--check")) requested = MODE_CHECK;
        else if (!strcmp(a, "--dump-tokens")) requested = MODE_TOKENS;
        else if (!strcmp(a, "--dump-ast")) requested = MODE_AST;
        else if (!strcmp(a, "--dump-symbols")) requested = MODE_SYMBOLS;
        else if (!strcmp(a, "--dump-ir")) requested = MODE_IR;
        else if (!strcmp(a, "--emit-backend-ir")) requested = MODE_BACKEND_IR;
        if (requested >= 0) {
            if (mode_set) { fprintf(stderr, "COMMAND_ERROR: stage options are mutually exclusive.\n"); return 2; }
            mode = requested; mode_set = 1; continue;
        }
        if (a[0] == '-') { fprintf(stderr, "COMMAND_ERROR: unknown option '%s'.\n", a); return 2; }
        if (source_file) { fprintf(stderr, "COMMAND_ERROR: exactly one source file is allowed.\n"); return 2; }
        source_file = a;
    }

    if (!source_file) { fprintf(stderr, "COMMAND_ERROR: missing source file. Use --help.\n"); return 2; }
    if (output_arg && mode != MODE_DEFAULT && mode != MODE_BACKEND_IR) {
        fprintf(stderr, "COMMAND_ERROR: -o is valid only for normal compilation or --emit-backend-ir.\n");
        return 2;
    }
    const char *ext = strrchr(source_file, '.');
    if (!ext || (strcmp(ext, ".cm") && strcmp(ext, ".c"))) { fprintf(stderr, "UNSUPPORTED_FEATURE: source must end in .cm or .c.\n"); return 1; }
    if (mode == MODE_DEFAULT && !backend_qbe) return 2;

    int lexer_status = lexer_init(source_file);
    if (lexer_status == 0) { fprintf(stderr, "IO_ERROR: cannot open source file '%s'.\n", source_file); return 1; }
    if (lexer_status == 2) { fprintf(stderr, "LIMIT_ERROR: source exceeds a documented size or line-length limit.\n"); return 1; }

    if (mode == MODE_TOKENS) {
        Token t;
        puts("========== TOKEN LIST ==========");
        do {
            t = lexer_next_token();
            if (t.type != TOKEN_EOF)
                printf("%s:%d:%d: %-22s %s\n", t.source_path, t.line, t.column, token_name(t.type), t.lexeme);
            if (t.type == TOKEN_ERROR)
                fprintf(stderr, "LEXICAL_ERROR: %s:%d:%d: %s\n", t.source_path, t.line, t.column, t.error_message);
        } while (t.type != TOKEN_EOF && t.type != TOKEN_ERROR);
        lexer_close();
        return t.type == TOKEN_ERROR ? 1 : 0;
    }

    int parse_result = yyparse();
    if (parse_result != 0) { fprintf(stderr, "SYNTAX_ERROR: parsing failed for '%s'.\n", source_file); lexer_close(); return 1; }
    if (mode == MODE_AST) { puts("========== ABSTRACT SYNTAX TREE =========="); print_ast(ast_root, 0); }

    if (!semantic_analyze_ex(ast_root, 0, 0)) { lexer_close(); return 1; }
    if (mode == MODE_SYMBOLS) semantic_dump_symbols();
    if (mode == MODE_CHECK) { puts("Source check successful!"); lexer_close(); return 0; }
    if (mode == MODE_AST || mode == MODE_SYMBOLS) { lexer_close(); return 0; }
    if (mode == MODE_IR) { ir_generate(ast_root); lexer_close(); return 0; }

    if (mode == MODE_BACKEND_IR) {
        FILE *f = stdout;
        if (output_arg) {
            f = fopen(output_arg, "w");
            if (!f) { fprintf(stderr, "IO_ERROR: cannot write '%s'.\n", output_arg); lexer_close(); return 1; }
        }
        int ok = qbe_generate(ast_root, f);
        if (output_arg) fclose(f);
        lexer_close();
        if (!ok) { fprintf(stderr, "BACKEND_ERROR: failed to generate QBE IL.\n"); return 1; }
        return 0;
    }

    char default_output[1024];
    const char *assembly_path = output_arg;
    if (!assembly_path) {
        if (!make_default_output(source_file, default_output, sizeof default_output)) { fprintf(stderr, "IO_ERROR: output path too long.\n"); lexer_close(); return 1; }
        assembly_path = default_output;
    }
    char ssa_template[] = "/tmp/cminorcc-XXXXXX";
    int ssa_fd = mkstemp(ssa_template);
    if (ssa_fd < 0) { perror("IO_ERROR: mkstemp"); lexer_close(); return 1; }
    FILE *ssa = fdopen(ssa_fd, "w");
    if (!ssa) { close(ssa_fd); unlink(ssa_template); lexer_close(); return 1; }
    int generated = qbe_generate(ast_root, ssa);
    if (fclose(ssa) != 0) generated = 0;
    if (!generated) { unlink(ssa_template); fprintf(stderr, "BACKEND_ERROR: QBE IL generation failed.\n"); lexer_close(); return 1; }

    char asm_template[1200];
    if (snprintf(asm_template, sizeof asm_template, "%s.tmp.XXXXXX", assembly_path) >= (int)sizeof asm_template) {
        unlink(ssa_template); lexer_close(); fprintf(stderr, "IO_ERROR: output path too long.\n"); return 1;
    }
    int asm_fd = mkstemp(asm_template);
    if (asm_fd < 0) { unlink(ssa_template); perror("IO_ERROR: create assembly temp"); lexer_close(); return 1; }
    close(asm_fd);
    int backend_status = run_qbe_backend(ssa_template, asm_template);
    unlink(ssa_template);
    if (backend_status != 0) {
        unlink(asm_template);
        fprintf(stderr, "BACKEND_ERROR: qbe failed (status %d); no assembly was installed.\n", backend_status);
        lexer_close(); return 1;
    }
    if (rename(asm_template, assembly_path) != 0) {
        perror("IO_ERROR: cannot install assembly output"); unlink(asm_template); lexer_close(); return 1;
    }
    printf("Assembly generated: %s\n", assembly_path);
    lexer_close();
    return 0;
}
