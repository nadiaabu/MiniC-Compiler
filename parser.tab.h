/* A Bison parser, made by GNU Bison 2.3.  */

/* Skeleton interface for Bison's Yacc-like parsers in C

   Copyright (C) 1984, 1989, 1990, 2000, 2001, 2002, 2003, 2004, 2005, 2006
   Free Software Foundation, Inc.

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 2, or (at your option)
   any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; if not, write to the Free Software
   Foundation, Inc., 51 Franklin Street, Fifth Floor,
   Boston, MA 02110-1301, USA.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* Tokens.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
   /* Put the tokens into the symbol table, so that GDB and other debuggers
      know about them.  */
   enum yytokentype {
     INT = 258,
     VOID = 259,
     IF = 260,
     ELSE = 261,
     WHILE = 262,
     FOR = 263,
     BREAK = 264,
     CONTINUE = 265,
     RETURN = 266,
     PLUS = 267,
     MINUS = 268,
     MULTIPLY = 269,
     DIVIDE = 270,
     MODULO = 271,
     LESS = 272,
     LESS_EQUAL = 273,
     GREATER = 274,
     GREATER_EQUAL = 275,
     EQUAL = 276,
     NOT_EQUAL = 277,
     NOT = 278,
     AND = 279,
     OR = 280,
     ASSIGN = 281,
     LPAREN = 282,
     RPAREN = 283,
     LBRACE = 284,
     RBRACE = 285,
     SEMICOLON = 286,
     COMMA = 287,
     UNSUPPORTED = 288,
     INVALID = 289,
     IDENTIFIER = 290,
     INTEGER_LITERAL = 291,
     LOWER_THAN_ELSE = 292
   };
#endif
/* Tokens.  */
#define INT 258
#define VOID 259
#define IF 260
#define ELSE 261
#define WHILE 262
#define FOR 263
#define BREAK 264
#define CONTINUE 265
#define RETURN 266
#define PLUS 267
#define MINUS 268
#define MULTIPLY 269
#define DIVIDE 270
#define MODULO 271
#define LESS 272
#define LESS_EQUAL 273
#define GREATER 274
#define GREATER_EQUAL 275
#define EQUAL 276
#define NOT_EQUAL 277
#define NOT 278
#define AND 279
#define OR 280
#define ASSIGN 281
#define LPAREN 282
#define RPAREN 283
#define LBRACE 284
#define RBRACE 285
#define SEMICOLON 286
#define COMMA 287
#define UNSUPPORTED 288
#define INVALID 289
#define IDENTIFIER 290
#define INTEGER_LITERAL 291
#define LOWER_THAN_ELSE 292




#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
typedef union YYSTYPE
#line 119 "src/parser.y"
{
    struct ASTNode *node;
    char *text;
}
/* Line 1529 of yacc.c.  */
#line 128 "parser.tab.h"
	YYSTYPE;
# define yystype YYSTYPE /* obsolescent; will be withdrawn */
# define YYSTYPE_IS_DECLARED 1
# define YYSTYPE_IS_TRIVIAL 1
#endif

extern YYSTYPE yylval;

