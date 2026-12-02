
%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.tab.h"

int error_count = 0;
int comment_line = 0;

static char *copy_lexeme(const char *text)
{
    char *copy = malloc(strlen(text) + 1);

    if (copy == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }

    strcpy(copy, text);
    return copy;
}
%}

%option noyywrap yylineno

%x COMMENT

DIGIT           [0-9]
LETTER          [a-zA-Z_]
ID              {LETTER}({LETTER}|{DIGIT})*
INTEGER         {DIGIT}+
FLOAT_LITERAL   {DIGIT}+"."{DIGIT}+
STRING          \"([^\\\"\n]|\\.)*\"
CHARACTER       \'([^\\\'\n]|\\.)\'

%%

"//".*                  { }

"/*"                    {
                            comment_line = yylineno;
                            BEGIN(COMMENT);
                        }

<COMMENT>"*/"           { BEGIN(INITIAL); }
<COMMENT>\n             { }
<COMMENT>.              { }

<COMMENT><<EOF>>        {
                            fprintf(stderr,
                            "Line %d: Unclosed comment\n",
                            comment_line);
                            error_count++;
                            return 0;
                        }


"int"                   { return INT; }
"float"                 { return FLOAT; }
"double"                { return DOUBLE; }
"char"                  { return CHAR; }
"void"                  { return VOID; }

"if"                    { return IF; }
"else"                  { return ELSE; }
"while"                 { return WHILE; }
"for"                   { return FOR; }
"return"                { return RETURN; }
"break"                 { return BREAK; }
"continue"              { return CONTINUE; }


"=="                    { return EQ; }
"!="                    { return NE; }
"<="                    { return LE; }
">="                    { return GE; }

"&&"                    { return AND; }
"||"                    { return OR; }

"++"                    { return INCREMENT; }
"--"                    { return DECREMENT; }

"+="                    { return PLUS_ASSIGN; }
"-="                    { return MINUS_ASSIGN; }
"*="                    { return MULT_ASSIGN; }
"/="                    { return DIV_ASSIGN; }


"+"                     { return PLUS; }
"-"                     { return MINUS; }
"*"                     { return MULTIPLY; }
"/"                     { return DIVIDE; }
"%"                     { return MODULO; }
"="                     { return ASSIGN; }
"<"                     { return LT; }
">"                     { return GT; }
"!"                     { return NOT; }


";"                     { return SEMICOLON; }
","                     { return COMMA; }
"("                     { return LPAREN; }
")"                     { return RPAREN; }
"{"                     { return LBRACE; }
"}"                     { return RBRACE; }


{DIGIT}+{LETTER}({LETTER}|{DIGIT})* {
                            fprintf(stderr,
                            "Line %d: Invalid token: %s\n",
                            yylineno, yytext);
                            error_count++;
                        }


{FLOAT_LITERAL}         {
                            yylval.str = copy_lexeme(yytext);
                            return FLOAT_CONSTANT;
                        }

{INTEGER}               {
                            yylval.str = copy_lexeme(yytext);
                            return INT_CONSTANT;
                        }

{STRING}                {
                            yylval.str = copy_lexeme(yytext);
                            return STRING_CONSTANT;
                        }

{CHARACTER}             {
                            yylval.str = copy_lexeme(yytext);
                            return CHAR_CONSTANT;
                        }


{ID}                    {
                            yylval.str = copy_lexeme(yytext);
                            return IDENTIFIER;
                        }


[ \t\r\n]+              { }


.                       {
                            fprintf(stderr,
                            "Line %d: Invalid token: %s\n",
                            yylineno, yytext);
                            error_count++;
                        }

%%
