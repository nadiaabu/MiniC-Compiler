/* A Bison parser, made by GNU Bison 2.3.  */

/* Skeleton implementation for Bison's Yacc-like parsers in C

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

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output.  */
#define YYBISON 1

/* Bison version.  */
#define YYBISON_VERSION "2.3"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Using locations.  */
#define YYLSP_NEEDED 0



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




/* Copy the first part of user declarations.  */
#line 1 "src/parser.y"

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


/* Enabling traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif

/* Enabling verbose error messages.  */
#ifdef YYERROR_VERBOSE
# undef YYERROR_VERBOSE
# define YYERROR_VERBOSE 1
#else
# define YYERROR_VERBOSE 0
#endif

/* Enabling the token table.  */
#ifndef YYTOKEN_TABLE
# define YYTOKEN_TABLE 0
#endif

#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
typedef union YYSTYPE
#line 119 "src/parser.y"
{
    struct ASTNode *node;
    char *text;
}
/* Line 193 of yacc.c.  */
#line 292 "parser.tab.c"
	YYSTYPE;
# define yystype YYSTYPE /* obsolescent; will be withdrawn */
# define YYSTYPE_IS_DECLARED 1
# define YYSTYPE_IS_TRIVIAL 1
#endif



/* Copy the second part of user declarations.  */


/* Line 216 of yacc.c.  */
#line 305 "parser.tab.c"

#ifdef short
# undef short
#endif

#ifdef YYTYPE_UINT8
typedef YYTYPE_UINT8 yytype_uint8;
#else
typedef unsigned char yytype_uint8;
#endif

#ifdef YYTYPE_INT8
typedef YYTYPE_INT8 yytype_int8;
#elif (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
typedef signed char yytype_int8;
#else
typedef short int yytype_int8;
#endif

#ifdef YYTYPE_UINT16
typedef YYTYPE_UINT16 yytype_uint16;
#else
typedef unsigned short int yytype_uint16;
#endif

#ifdef YYTYPE_INT16
typedef YYTYPE_INT16 yytype_int16;
#else
typedef short int yytype_int16;
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif ! defined YYSIZE_T && (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned int
# endif
#endif

#define YYSIZE_MAXIMUM ((YYSIZE_T) -1)

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(msgid) dgettext ("bison-runtime", msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(msgid) msgid
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YYUSE(e) ((void) (e))
#else
# define YYUSE(e) /* empty */
#endif

/* Identity function, used to suppress warnings about constant conditions.  */
#ifndef lint
# define YYID(n) (n)
#else
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static int
YYID (int i)
#else
static int
YYID (i)
    int i;
#endif
{
  return i;
}
#endif

#if ! defined yyoverflow || YYERROR_VERBOSE

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined _STDLIB_H && (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#     ifndef _STDLIB_H
#      define _STDLIB_H 1
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's `empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (YYID (0))
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined _STDLIB_H \
       && ! ((defined YYMALLOC || defined malloc) \
	     && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef _STDLIB_H
#    define _STDLIB_H 1
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined _STDLIB_H && (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined _STDLIB_H && (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* ! defined yyoverflow || YYERROR_VERBOSE */


#if (! defined yyoverflow \
     && (! defined __cplusplus \
	 || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yytype_int16 yyss;
  YYSTYPE yyvs;
  };

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (sizeof (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (sizeof (yytype_int16) + sizeof (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

/* Copy COUNT objects from FROM to TO.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(To, From, Count) \
      __builtin_memcpy (To, From, (Count) * sizeof (*(From)))
#  else
#   define YYCOPY(To, From, Count)		\
      do					\
	{					\
	  YYSIZE_T yyi;				\
	  for (yyi = 0; yyi < (Count); yyi++)	\
	    (To)[yyi] = (From)[yyi];		\
	}					\
      while (YYID (0))
#  endif
# endif

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack)					\
    do									\
      {									\
	YYSIZE_T yynewbytes;						\
	YYCOPY (&yyptr->Stack, Stack, yysize);				\
	Stack = &yyptr->Stack;						\
	yynewbytes = yystacksize * sizeof (*Stack) + YYSTACK_GAP_MAXIMUM; \
	yyptr += yynewbytes / sizeof (*yyptr);				\
      }									\
    while (YYID (0))

#endif

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  3
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   128

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  38
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  31
/* YYNRULES -- Number of rules.  */
#define YYNRULES  74
/* YYNRULES -- Number of states.  */
#define YYNSTATES  127

/* YYTRANSLATE(YYLEX) -- Bison symbol number corresponding to YYLEX.  */
#define YYUNDEFTOK  2
#define YYMAXUTOK   292

#define YYTRANSLATE(YYX)						\
  ((unsigned int) (YYX) <= YYMAXUTOK ? yytranslate[YYX] : YYUNDEFTOK)

/* YYTRANSLATE[YYLEX] -- Bison symbol number corresponding to YYLEX.  */
static const yytype_uint8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37
};

#if YYDEBUG
/* YYPRHS[YYN] -- Index of the first RHS symbol of rule number YYN in
   YYRHS.  */
static const yytype_uint8 yyprhs[] =
{
       0,     0,     3,     5,     6,     9,    16,    23,    25,    27,
      29,    31,    33,    37,    39,    42,    46,    47,    50,    52,
      54,    58,    64,    66,    68,    70,    72,    74,    77,    80,
      84,    85,    87,    89,    92,    98,   106,   112,   121,   123,
     126,   127,   129,   131,   135,   137,   141,   143,   147,   149,
     153,   157,   159,   163,   167,   171,   175,   177,   181,   185,
     187,   191,   195,   199,   202,   205,   208,   210,   212,   214,
     219,   223,   224,   226,   228
};

/* YYRHS -- A `-1'-separated list of the rules' RHS.  */
static const yytype_int8 yyrhs[] =
{
      39,     0,    -1,    40,    -1,    -1,    40,    41,    -1,    42,
      35,    27,    43,    28,    31,    -1,    42,    35,    27,    43,
      28,    46,    -1,     3,    -1,     4,    -1,     4,    -1,    44,
      -1,    45,    -1,    44,    32,    45,    -1,     3,    -1,     3,
      35,    -1,    29,    47,    30,    -1,    -1,    47,    48,    -1,
      49,    -1,    50,    -1,     3,    35,    31,    -1,     3,    35,
      26,    58,    31,    -1,    46,    -1,    52,    -1,    53,    -1,
      54,    -1,    55,    -1,     9,    31,    -1,    10,    31,    -1,
      11,    51,    31,    -1,    -1,    58,    -1,    31,    -1,    58,
      31,    -1,     5,    27,    58,    28,    50,    -1,     5,    27,
      58,    28,    50,     6,    50,    -1,     7,    27,    58,    28,
      50,    -1,     8,    27,    56,    57,    31,    57,    28,    50,
      -1,    49,    -1,    57,    31,    -1,    -1,    58,    -1,    59,
      -1,    59,    26,    58,    -1,    60,    -1,    59,    25,    60,
      -1,    61,    -1,    60,    24,    61,    -1,    62,    -1,    61,
      21,    62,    -1,    61,    22,    62,    -1,    63,    -1,    62,
      17,    63,    -1,    62,    18,    63,    -1,    62,    19,    63,
      -1,    62,    20,    63,    -1,    64,    -1,    63,    12,    64,
      -1,    63,    13,    64,    -1,    65,    -1,    64,    14,    65,
      -1,    64,    15,    65,    -1,    64,    16,    65,    -1,    12,
      65,    -1,    13,    65,    -1,    23,    65,    -1,    66,    -1,
      36,    -1,    35,    -1,    35,    27,    67,    28,    -1,    27,
      58,    28,    -1,    -1,    68,    -1,    58,    -1,    68,    32,
      58,    -1
};

/* YYRLINE[YYN] -- source line where rule number YYN was defined.  */
static const yytype_uint16 yyrline[] =
{
       0,   151,   151,   161,   164,   172,   178,   194,   198,   205,
     209,   217,   222,   229,   234,   242,   251,   254,   262,   266,
     273,   277,   285,   289,   293,   297,   301,   305,   309,   313,
     322,   325,   332,   336,   344,   350,   360,   369,   380,   384,
     393,   396,   403,   407,   416,   420,   429,   433,   442,   446,
     452,   461,   465,   471,   477,   483,   492,   496,   502,   511,
     515,   521,   527,   536,   541,   546,   551,   558,   562,   566,
     571,   580,   583,   590,   595
};
#endif

#if YYDEBUG || YYERROR_VERBOSE || YYTOKEN_TABLE
/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "$end", "error", "$undefined", "INT", "VOID", "IF", "ELSE", "WHILE",
  "FOR", "BREAK", "CONTINUE", "RETURN", "PLUS", "MINUS", "MULTIPLY",
  "DIVIDE", "MODULO", "LESS", "LESS_EQUAL", "GREATER", "GREATER_EQUAL",
  "EQUAL", "NOT_EQUAL", "NOT", "AND", "OR", "ASSIGN", "LPAREN", "RPAREN",
  "LBRACE", "RBRACE", "SEMICOLON", "COMMA", "UNSUPPORTED", "INVALID",
  "IDENTIFIER", "INTEGER_LITERAL", "LOWER_THAN_ELSE", "$accept", "program",
  "external_list", "external", "return_type", "parameters",
  "parameter_list", "parameter", "block", "block_items", "block_item",
  "local_decl", "statement", "opt_return", "expr_stmt", "if_stmt",
  "while_stmt", "for_stmt", "for_init", "opt_expr", "assignment_expr",
  "logical_or", "logical_and", "equality", "relational", "additive",
  "multiplicative", "unary", "primary", "opt_args", "arg_list", 0
};
#endif

# ifdef YYPRINT
/* YYTOKNUM[YYLEX-NUM] -- Internal token number corresponding to
   token YYLEX-NUM.  */
static const yytype_uint16 yytoknum[] =
{
       0,   256,   257,   258,   259,   260,   261,   262,   263,   264,
     265,   266,   267,   268,   269,   270,   271,   272,   273,   274,
     275,   276,   277,   278,   279,   280,   281,   282,   283,   284,
     285,   286,   287,   288,   289,   290,   291,   292
};
# endif

/* YYR1[YYN] -- Symbol number of symbol that rule YYN derives.  */
static const yytype_uint8 yyr1[] =
{
       0,    38,    39,    40,    40,    41,    41,    42,    42,    43,
      43,    44,    44,    45,    45,    46,    47,    47,    48,    48,
      49,    49,    50,    50,    50,    50,    50,    50,    50,    50,
      51,    51,    52,    52,    53,    53,    54,    55,    56,    56,
      57,    57,    58,    58,    59,    59,    60,    60,    61,    61,
      61,    62,    62,    62,    62,    62,    63,    63,    63,    64,
      64,    64,    64,    65,    65,    65,    65,    66,    66,    66,
      66,    67,    67,    68,    68
};

/* YYR2[YYN] -- Number of symbols composing right hand side of rule YYN.  */
static const yytype_uint8 yyr2[] =
{
       0,     2,     1,     0,     2,     6,     6,     1,     1,     1,
       1,     1,     3,     1,     2,     3,     0,     2,     1,     1,
       3,     5,     1,     1,     1,     1,     1,     2,     2,     3,
       0,     1,     1,     2,     5,     7,     5,     8,     1,     2,
       0,     1,     1,     3,     1,     3,     1,     3,     1,     3,
       3,     1,     3,     3,     3,     3,     1,     3,     3,     1,
       3,     3,     3,     2,     2,     2,     1,     1,     1,     4,
       3,     0,     1,     1,     3
};

/* YYDEFACT[STATE-NAME] -- Default rule to reduce with in state
   STATE-NUM when YYTABLE doesn't specify something else to do.  Zero
   means the default is an error.  */
static const yytype_uint8 yydefact[] =
{
       3,     0,     2,     1,     7,     8,     4,     0,     0,     0,
      13,     9,     0,    10,    11,    14,     0,     0,    16,     5,
       6,    12,     0,     0,     0,     0,     0,     0,     0,    30,
       0,     0,     0,     0,    15,    32,    68,    67,    22,    17,
      18,    19,    23,    24,    25,    26,     0,    42,    44,    46,
      48,    51,    56,    59,    66,     0,     0,     0,    40,    27,
      28,     0,    31,    63,    64,    65,     0,    71,    33,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    20,     0,     0,    38,    40,     0,
      41,    29,    70,    73,     0,    72,    45,    43,    47,    49,
      50,    52,    53,    54,    55,    57,    58,    60,    61,    62,
       0,     0,     0,     0,    39,    69,     0,    21,    34,    36,
      40,    74,     0,     0,    35,     0,    37
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int8 yydefgoto[] =
{
      -1,     1,     2,     6,     7,    12,    13,    14,    38,    22,
      39,    40,    41,    61,    42,    43,    44,    45,    88,    89,
      46,    47,    48,    49,    50,    51,    52,    53,    54,    94,
      95
};

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
#define YYPACT_NINF -88
static const yytype_int8 yypact[] =
{
     -88,     2,    27,   -88,   -88,   -88,   -88,    -3,    10,    31,
       4,   -88,    19,    18,   -88,   -88,   -12,    55,   -88,   -88,
     -88,   -88,    13,    62,    35,    63,    68,    70,    71,    76,
      76,    76,    76,    76,   -88,   -88,    79,   -88,   -88,   -88,
     -88,   -88,   -88,   -88,   -88,   -88,    77,    20,    83,    43,
      -8,    60,    -1,   -88,   -88,   -23,    76,    76,    48,   -88,
     -88,    78,   -88,   -88,   -88,   -88,    82,    76,   -88,    76,
      76,    76,    76,    76,    76,    76,    76,    76,    76,    76,
      76,    76,    76,    76,   -88,    85,    86,   -88,    76,    84,
     -88,   -88,   -88,   -88,    88,    87,    83,   -88,    43,    -8,
      -8,    60,    60,    60,    60,    -1,    -1,   -88,   -88,   -88,
      89,    69,    69,    90,   -88,   -88,    76,   -88,   111,   -88,
      76,   -88,    69,    94,   -88,    69,   -88
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int8 yypgoto[] =
{
     -88,   -88,   -88,   -88,   -88,   -88,   -88,   101,   107,   -88,
     -88,    66,   -59,   -88,   -88,   -88,   -88,   -88,   -88,   -87,
     -29,   -88,    56,    57,    21,    -7,     7,   -25,   -88,   -88,
     -88
};

/* YYTABLE[YYPACT[STATE-NUM]].  What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule which
   number is the opposite.  If zero, do what YYDEFACT says.
   If YYTABLE_NINF, syntax error.  */
#define YYTABLE_NINF -1
static const yytype_uint8 yytable[] =
{
      62,   113,     3,    83,    66,    63,    64,    65,    84,    74,
      75,    76,    77,    80,    81,    82,    23,    18,    24,    19,
      25,    26,    27,    28,    29,    30,    31,    85,    86,    90,
       4,     5,     8,   123,    10,    11,    32,     9,    93,    15,
      33,    97,    18,    34,    35,    69,    70,    16,    36,    37,
      17,    23,   118,   119,   110,   107,   108,   109,    10,    90,
      30,    31,    56,   124,    72,    73,   126,   101,   102,   103,
     104,    32,    78,    79,    24,    33,    25,    26,    27,    28,
      29,    30,    31,    36,    37,   105,   106,   121,    30,    31,
      57,    90,    32,    99,   100,    58,    33,    55,    18,    32,
      35,    59,    60,    33,    36,    37,    67,    71,    68,    91,
      92,    36,    37,   111,   112,   114,   115,   122,    21,   116,
     117,   120,   125,    20,    87,    96,     0,     0,    98
};

static const yytype_int8 yycheck[] =
{
      29,    88,     0,    26,    33,    30,    31,    32,    31,    17,
      18,    19,    20,    14,    15,    16,     3,    29,     5,    31,
       7,     8,     9,    10,    11,    12,    13,    56,    57,    58,
       3,     4,    35,   120,     3,     4,    23,    27,    67,    35,
      27,    70,    29,    30,    31,    25,    26,    28,    35,    36,
      32,     3,   111,   112,    83,    80,    81,    82,     3,    88,
      12,    13,    27,   122,    21,    22,   125,    74,    75,    76,
      77,    23,    12,    13,     5,    27,     7,     8,     9,    10,
      11,    12,    13,    35,    36,    78,    79,   116,    12,    13,
      27,   120,    23,    72,    73,    27,    27,    35,    29,    23,
      31,    31,    31,    27,    35,    36,    27,    24,    31,    31,
      28,    35,    36,    28,    28,    31,    28,     6,    17,    32,
      31,    31,    28,    16,    58,    69,    -1,    -1,    71
};

/* YYSTOS[STATE-NUM] -- The (internal number of the) accessing
   symbol of state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,    39,    40,     0,     3,     4,    41,    42,    35,    27,
       3,     4,    43,    44,    45,    35,    28,    32,    29,    31,
      46,    45,    47,     3,     5,     7,     8,     9,    10,    11,
      12,    13,    23,    27,    30,    31,    35,    36,    46,    48,
      49,    50,    52,    53,    54,    55,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    35,    27,    27,    27,    31,
      31,    51,    58,    65,    65,    65,    58,    27,    31,    25,
      26,    24,    21,    22,    17,    18,    19,    20,    12,    13,
      14,    15,    16,    26,    31,    58,    58,    49,    56,    57,
      58,    31,    28,    58,    67,    68,    60,    58,    61,    62,
      62,    63,    63,    63,    63,    64,    64,    65,    65,    65,
      58,    28,    28,    57,    31,    28,    32,    31,    50,    50,
      31,    58,     6,    57,    50,    28,    50
};

#define yyerrok		(yyerrstatus = 0)
#define yyclearin	(yychar = YYEMPTY)
#define YYEMPTY		(-2)
#define YYEOF		0

#define YYACCEPT	goto yyacceptlab
#define YYABORT		goto yyabortlab
#define YYERROR		goto yyerrorlab


/* Like YYERROR except do call yyerror.  This remains here temporarily
   to ease the transition to the new meaning of YYERROR, for GCC.
   Once GCC version 2 has supplanted version 1, this can go.  */

#define YYFAIL		goto yyerrlab

#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)					\
do								\
  if (yychar == YYEMPTY && yylen == 1)				\
    {								\
      yychar = (Token);						\
      yylval = (Value);						\
      yytoken = YYTRANSLATE (yychar);				\
      YYPOPSTACK (1);						\
      goto yybackup;						\
    }								\
  else								\
    {								\
      yyerror (YY_("syntax error: cannot back up")); \
      YYERROR;							\
    }								\
while (YYID (0))


#define YYTERROR	1
#define YYERRCODE	256


/* YYLLOC_DEFAULT -- Set CURRENT to span from RHS[1] to RHS[N].
   If N is 0, then set CURRENT to the empty location which ends
   the previous symbol: RHS[0] (always defined).  */

#define YYRHSLOC(Rhs, K) ((Rhs)[K])
#ifndef YYLLOC_DEFAULT
# define YYLLOC_DEFAULT(Current, Rhs, N)				\
    do									\
      if (YYID (N))                                                    \
	{								\
	  (Current).first_line   = YYRHSLOC (Rhs, 1).first_line;	\
	  (Current).first_column = YYRHSLOC (Rhs, 1).first_column;	\
	  (Current).last_line    = YYRHSLOC (Rhs, N).last_line;		\
	  (Current).last_column  = YYRHSLOC (Rhs, N).last_column;	\
	}								\
      else								\
	{								\
	  (Current).first_line   = (Current).last_line   =		\
	    YYRHSLOC (Rhs, 0).last_line;				\
	  (Current).first_column = (Current).last_column =		\
	    YYRHSLOC (Rhs, 0).last_column;				\
	}								\
    while (YYID (0))
#endif


/* YY_LOCATION_PRINT -- Print the location on the stream.
   This macro was not mandated originally: define only if we know
   we won't break user code: when these are the locations we know.  */

#ifndef YY_LOCATION_PRINT
# if defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL
#  define YY_LOCATION_PRINT(File, Loc)			\
     fprintf (File, "%d.%d-%d.%d",			\
	      (Loc).first_line, (Loc).first_column,	\
	      (Loc).last_line,  (Loc).last_column)
# else
#  define YY_LOCATION_PRINT(File, Loc) ((void) 0)
# endif
#endif


/* YYLEX -- calling `yylex' with the right arguments.  */

#ifdef YYLEX_PARAM
# define YYLEX yylex (YYLEX_PARAM)
#else
# define YYLEX yylex ()
#endif

/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)			\
do {						\
  if (yydebug)					\
    YYFPRINTF Args;				\
} while (YYID (0))

# define YY_SYMBOL_PRINT(Title, Type, Value, Location)			  \
do {									  \
  if (yydebug)								  \
    {									  \
      YYFPRINTF (stderr, "%s ", Title);					  \
      yy_symbol_print (stderr,						  \
		  Type, Value); \
      YYFPRINTF (stderr, "\n");						  \
    }									  \
} while (YYID (0))


/*--------------------------------.
| Print this symbol on YYOUTPUT.  |
`--------------------------------*/

/*ARGSUSED*/
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yy_symbol_value_print (FILE *yyoutput, int yytype, YYSTYPE const * const yyvaluep)
#else
static void
yy_symbol_value_print (yyoutput, yytype, yyvaluep)
    FILE *yyoutput;
    int yytype;
    YYSTYPE const * const yyvaluep;
#endif
{
  if (!yyvaluep)
    return;
# ifdef YYPRINT
  if (yytype < YYNTOKENS)
    YYPRINT (yyoutput, yytoknum[yytype], *yyvaluep);
# else
  YYUSE (yyoutput);
# endif
  switch (yytype)
    {
      default:
	break;
    }
}


/*--------------------------------.
| Print this symbol on YYOUTPUT.  |
`--------------------------------*/

#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yy_symbol_print (FILE *yyoutput, int yytype, YYSTYPE const * const yyvaluep)
#else
static void
yy_symbol_print (yyoutput, yytype, yyvaluep)
    FILE *yyoutput;
    int yytype;
    YYSTYPE const * const yyvaluep;
#endif
{
  if (yytype < YYNTOKENS)
    YYFPRINTF (yyoutput, "token %s (", yytname[yytype]);
  else
    YYFPRINTF (yyoutput, "nterm %s (", yytname[yytype]);

  yy_symbol_value_print (yyoutput, yytype, yyvaluep);
  YYFPRINTF (yyoutput, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yy_stack_print (yytype_int16 *bottom, yytype_int16 *top)
#else
static void
yy_stack_print (bottom, top)
    yytype_int16 *bottom;
    yytype_int16 *top;
#endif
{
  YYFPRINTF (stderr, "Stack now");
  for (; bottom <= top; ++bottom)
    YYFPRINTF (stderr, " %d", *bottom);
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)				\
do {								\
  if (yydebug)							\
    yy_stack_print ((Bottom), (Top));				\
} while (YYID (0))


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yy_reduce_print (YYSTYPE *yyvsp, int yyrule)
#else
static void
yy_reduce_print (yyvsp, yyrule)
    YYSTYPE *yyvsp;
    int yyrule;
#endif
{
  int yynrhs = yyr2[yyrule];
  int yyi;
  unsigned long int yylno = yyrline[yyrule];
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %lu):\n",
	     yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      fprintf (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr, yyrhs[yyprhs[yyrule] + yyi],
		       &(yyvsp[(yyi + 1) - (yynrhs)])
		       		       );
      fprintf (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)		\
do {					\
  if (yydebug)				\
    yy_reduce_print (yyvsp, Rule); \
} while (YYID (0))

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args)
# define YY_SYMBOL_PRINT(Title, Type, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef	YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif



#if YYERROR_VERBOSE

# ifndef yystrlen
#  if defined __GLIBC__ && defined _STRING_H
#   define yystrlen strlen
#  else
/* Return the length of YYSTR.  */
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static YYSIZE_T
yystrlen (const char *yystr)
#else
static YYSIZE_T
yystrlen (yystr)
    const char *yystr;
#endif
{
  YYSIZE_T yylen;
  for (yylen = 0; yystr[yylen]; yylen++)
    continue;
  return yylen;
}
#  endif
# endif

# ifndef yystpcpy
#  if defined __GLIBC__ && defined _STRING_H && defined _GNU_SOURCE
#   define yystpcpy stpcpy
#  else
/* Copy YYSRC to YYDEST, returning the address of the terminating '\0' in
   YYDEST.  */
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static char *
yystpcpy (char *yydest, const char *yysrc)
#else
static char *
yystpcpy (yydest, yysrc)
    char *yydest;
    const char *yysrc;
#endif
{
  char *yyd = yydest;
  const char *yys = yysrc;

  while ((*yyd++ = *yys++) != '\0')
    continue;

  return yyd - 1;
}
#  endif
# endif

# ifndef yytnamerr
/* Copy to YYRES the contents of YYSTR after stripping away unnecessary
   quotes and backslashes, so that it's suitable for yyerror.  The
   heuristic is that double-quoting is unnecessary unless the string
   contains an apostrophe, a comma, or backslash (other than
   backslash-backslash).  YYSTR is taken from yytname.  If YYRES is
   null, do not copy; instead, return the length of what the result
   would have been.  */
static YYSIZE_T
yytnamerr (char *yyres, const char *yystr)
{
  if (*yystr == '"')
    {
      YYSIZE_T yyn = 0;
      char const *yyp = yystr;

      for (;;)
	switch (*++yyp)
	  {
	  case '\'':
	  case ',':
	    goto do_not_strip_quotes;

	  case '\\':
	    if (*++yyp != '\\')
	      goto do_not_strip_quotes;
	    /* Fall through.  */
	  default:
	    if (yyres)
	      yyres[yyn] = *yyp;
	    yyn++;
	    break;

	  case '"':
	    if (yyres)
	      yyres[yyn] = '\0';
	    return yyn;
	  }
    do_not_strip_quotes: ;
    }

  if (! yyres)
    return yystrlen (yystr);

  return yystpcpy (yyres, yystr) - yyres;
}
# endif

/* Copy into YYRESULT an error message about the unexpected token
   YYCHAR while in state YYSTATE.  Return the number of bytes copied,
   including the terminating null byte.  If YYRESULT is null, do not
   copy anything; just return the number of bytes that would be
   copied.  As a special case, return 0 if an ordinary "syntax error"
   message will do.  Return YYSIZE_MAXIMUM if overflow occurs during
   size calculation.  */
static YYSIZE_T
yysyntax_error (char *yyresult, int yystate, int yychar)
{
  int yyn = yypact[yystate];

  if (! (YYPACT_NINF < yyn && yyn <= YYLAST))
    return 0;
  else
    {
      int yytype = YYTRANSLATE (yychar);
      YYSIZE_T yysize0 = yytnamerr (0, yytname[yytype]);
      YYSIZE_T yysize = yysize0;
      YYSIZE_T yysize1;
      int yysize_overflow = 0;
      enum { YYERROR_VERBOSE_ARGS_MAXIMUM = 5 };
      char const *yyarg[YYERROR_VERBOSE_ARGS_MAXIMUM];
      int yyx;

# if 0
      /* This is so xgettext sees the translatable formats that are
	 constructed on the fly.  */
      YY_("syntax error, unexpected %s");
      YY_("syntax error, unexpected %s, expecting %s");
      YY_("syntax error, unexpected %s, expecting %s or %s");
      YY_("syntax error, unexpected %s, expecting %s or %s or %s");
      YY_("syntax error, unexpected %s, expecting %s or %s or %s or %s");
# endif
      char *yyfmt;
      char const *yyf;
      static char const yyunexpected[] = "syntax error, unexpected %s";
      static char const yyexpecting[] = ", expecting %s";
      static char const yyor[] = " or %s";
      char yyformat[sizeof yyunexpected
		    + sizeof yyexpecting - 1
		    + ((YYERROR_VERBOSE_ARGS_MAXIMUM - 2)
		       * (sizeof yyor - 1))];
      char const *yyprefix = yyexpecting;

      /* Start YYX at -YYN if negative to avoid negative indexes in
	 YYCHECK.  */
      int yyxbegin = yyn < 0 ? -yyn : 0;

      /* Stay within bounds of both yycheck and yytname.  */
      int yychecklim = YYLAST - yyn + 1;
      int yyxend = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
      int yycount = 1;

      yyarg[0] = yytname[yytype];
      yyfmt = yystpcpy (yyformat, yyunexpected);

      for (yyx = yyxbegin; yyx < yyxend; ++yyx)
	if (yycheck[yyx + yyn] == yyx && yyx != YYTERROR)
	  {
	    if (yycount == YYERROR_VERBOSE_ARGS_MAXIMUM)
	      {
		yycount = 1;
		yysize = yysize0;
		yyformat[sizeof yyunexpected - 1] = '\0';
		break;
	      }
	    yyarg[yycount++] = yytname[yyx];
	    yysize1 = yysize + yytnamerr (0, yytname[yyx]);
	    yysize_overflow |= (yysize1 < yysize);
	    yysize = yysize1;
	    yyfmt = yystpcpy (yyfmt, yyprefix);
	    yyprefix = yyor;
	  }

      yyf = YY_(yyformat);
      yysize1 = yysize + yystrlen (yyf);
      yysize_overflow |= (yysize1 < yysize);
      yysize = yysize1;

      if (yysize_overflow)
	return YYSIZE_MAXIMUM;

      if (yyresult)
	{
	  /* Avoid sprintf, as that infringes on the user's name space.
	     Don't have undefined behavior even if the translation
	     produced a string with the wrong number of "%s"s.  */
	  char *yyp = yyresult;
	  int yyi = 0;
	  while ((*yyp = *yyf) != '\0')
	    {
	      if (*yyp == '%' && yyf[1] == 's' && yyi < yycount)
		{
		  yyp += yytnamerr (yyp, yyarg[yyi++]);
		  yyf += 2;
		}
	      else
		{
		  yyp++;
		  yyf++;
		}
	    }
	}
      return yysize;
    }
}
#endif /* YYERROR_VERBOSE */


/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

/*ARGSUSED*/
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yydestruct (const char *yymsg, int yytype, YYSTYPE *yyvaluep)
#else
static void
yydestruct (yymsg, yytype, yyvaluep)
    const char *yymsg;
    int yytype;
    YYSTYPE *yyvaluep;
#endif
{
  YYUSE (yyvaluep);

  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yytype, yyvaluep, yylocationp);

  switch (yytype)
    {

      default:
	break;
    }
}


/* Prevent warnings from -Wmissing-prototypes.  */

#ifdef YYPARSE_PARAM
#if defined __STDC__ || defined __cplusplus
int yyparse (void *YYPARSE_PARAM);
#else
int yyparse ();
#endif
#else /* ! YYPARSE_PARAM */
#if defined __STDC__ || defined __cplusplus
int yyparse (void);
#else
int yyparse ();
#endif
#endif /* ! YYPARSE_PARAM */



/* The look-ahead symbol.  */
int yychar;

/* The semantic value of the look-ahead symbol.  */
YYSTYPE yylval;

/* Number of syntax errors so far.  */
int yynerrs;



/*----------.
| yyparse.  |
`----------*/

#ifdef YYPARSE_PARAM
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
int
yyparse (void *YYPARSE_PARAM)
#else
int
yyparse (YYPARSE_PARAM)
    void *YYPARSE_PARAM;
#endif
#else /* ! YYPARSE_PARAM */
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
int
yyparse (void)
#else
int
yyparse ()

#endif
#endif
{
  
  int yystate;
  int yyn;
  int yyresult;
  /* Number of tokens to shift before error messages enabled.  */
  int yyerrstatus;
  /* Look-ahead token as an internal (translated) token number.  */
  int yytoken = 0;
#if YYERROR_VERBOSE
  /* Buffer for error messages, and its allocated size.  */
  char yymsgbuf[128];
  char *yymsg = yymsgbuf;
  YYSIZE_T yymsg_alloc = sizeof yymsgbuf;
#endif

  /* Three stacks and their tools:
     `yyss': related to states,
     `yyvs': related to semantic values,
     `yyls': related to locations.

     Refer to the stacks thru separate pointers, to allow yyoverflow
     to reallocate them elsewhere.  */

  /* The state stack.  */
  yytype_int16 yyssa[YYINITDEPTH];
  yytype_int16 *yyss = yyssa;
  yytype_int16 *yyssp;

  /* The semantic value stack.  */
  YYSTYPE yyvsa[YYINITDEPTH];
  YYSTYPE *yyvs = yyvsa;
  YYSTYPE *yyvsp;



#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  YYSIZE_T yystacksize = YYINITDEPTH;

  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;


  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yystate = 0;
  yyerrstatus = 0;
  yynerrs = 0;
  yychar = YYEMPTY;		/* Cause a token to be read.  */

  /* Initialize stack pointers.
     Waste one element of value and location stack
     so that they stay on the same level as the state stack.
     The wasted elements are never initialized.  */

  yyssp = yyss;
  yyvsp = yyvs;

  goto yysetstate;

/*------------------------------------------------------------.
| yynewstate -- Push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
 yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;

 yysetstate:
  *yyssp = yystate;

  if (yyss + yystacksize - 1 <= yyssp)
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYSIZE_T yysize = yyssp - yyss + 1;

#ifdef yyoverflow
      {
	/* Give user a chance to reallocate the stack.  Use copies of
	   these so that the &'s don't force the real ones into
	   memory.  */
	YYSTYPE *yyvs1 = yyvs;
	yytype_int16 *yyss1 = yyss;


	/* Each stack pointer address is followed by the size of the
	   data in use in that stack, in bytes.  This used to be a
	   conditional around just the two extra args, but that might
	   be undefined if yyoverflow is a macro.  */
	yyoverflow (YY_("memory exhausted"),
		    &yyss1, yysize * sizeof (*yyssp),
		    &yyvs1, yysize * sizeof (*yyvsp),

		    &yystacksize);

	yyss = yyss1;
	yyvs = yyvs1;
      }
#else /* no yyoverflow */
# ifndef YYSTACK_RELOCATE
      goto yyexhaustedlab;
# else
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
	goto yyexhaustedlab;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
	yystacksize = YYMAXDEPTH;

      {
	yytype_int16 *yyss1 = yyss;
	union yyalloc *yyptr =
	  (union yyalloc *) YYSTACK_ALLOC (YYSTACK_BYTES (yystacksize));
	if (! yyptr)
	  goto yyexhaustedlab;
	YYSTACK_RELOCATE (yyss);
	YYSTACK_RELOCATE (yyvs);

#  undef YYSTACK_RELOCATE
	if (yyss1 != yyssa)
	  YYSTACK_FREE (yyss1);
      }
# endif
#endif /* no yyoverflow */

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;


      YYDPRINTF ((stderr, "Stack size increased to %lu\n",
		  (unsigned long int) yystacksize));

      if (yyss + yystacksize - 1 <= yyssp)
	YYABORT;
    }

  YYDPRINTF ((stderr, "Entering state %d\n", yystate));

  goto yybackup;

/*-----------.
| yybackup.  |
`-----------*/
yybackup:

  /* Do appropriate processing given the current state.  Read a
     look-ahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to look-ahead token.  */
  yyn = yypact[yystate];
  if (yyn == YYPACT_NINF)
    goto yydefault;

  /* Not known => get a look-ahead token if don't already have one.  */

  /* YYCHAR is either YYEMPTY or YYEOF or a valid look-ahead symbol.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token: "));
      yychar = YYLEX;
    }

  if (yychar <= YYEOF)
    {
      yychar = yytoken = YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yyn == 0 || yyn == YYTABLE_NINF)
	goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  if (yyn == YYFINAL)
    YYACCEPT;

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the look-ahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);

  /* Discard the shifted token unless it is eof.  */
  if (yychar != YYEOF)
    yychar = YYEMPTY;

  yystate = yyn;
  *++yyvsp = yylval;

  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- Do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     `$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
        case 2:
#line 152 "src/parser.y"
    {
          (yyval.node) = new_node("Program", NULL);
          add_child((yyval.node), (yyvsp[(1) - (1)].node));
          ast_root = (yyval.node);
      ;}
    break;

  case 3:
#line 161 "src/parser.y"
    {
          (yyval.node) = new_node("ExternalList", NULL);
      ;}
    break;

  case 4:
#line 165 "src/parser.y"
    {
          add_child((yyvsp[(1) - (2)].node), (yyvsp[(2) - (2)].node));
          (yyval.node) = (yyvsp[(1) - (2)].node);
      ;}
    break;

  case 5:
#line 173 "src/parser.y"
    {
          (yyval.node) = new_node("FunctionDeclaration", (yyvsp[(2) - (6)].text));
          add_child((yyval.node), (yyvsp[(1) - (6)].node));
          add_child((yyval.node), (yyvsp[(4) - (6)].node));
      ;}
    break;

  case 6:
#line 179 "src/parser.y"
    {
          if (!parameters_have_names((yyvsp[(4) - (6)].node)))
          {
              yyerror("Function definition parameters must have identifiers");
              YYERROR;
          }

          (yyval.node) = new_node("FunctionDefinition", (yyvsp[(2) - (6)].text));
          add_child((yyval.node), (yyvsp[(1) - (6)].node));
          add_child((yyval.node), (yyvsp[(4) - (6)].node));
          add_child((yyval.node), (yyvsp[(6) - (6)].node));
      ;}
    break;

  case 7:
#line 195 "src/parser.y"
    {
          (yyval.node) = new_node("ReturnType", "int");
      ;}
    break;

  case 8:
#line 199 "src/parser.y"
    {
          (yyval.node) = new_node("ReturnType", "void");
      ;}
    break;

  case 9:
#line 206 "src/parser.y"
    {
          (yyval.node) = new_node("Parameters", "void");
      ;}
    break;

  case 10:
#line 210 "src/parser.y"
    {
          (yyval.node) = new_node("Parameters", NULL);
          add_child((yyval.node), (yyvsp[(1) - (1)].node));
      ;}
    break;

  case 11:
#line 218 "src/parser.y"
    {
          (yyval.node) = new_node("ParameterList", NULL);
          add_child((yyval.node), (yyvsp[(1) - (1)].node));
      ;}
    break;

  case 12:
#line 223 "src/parser.y"
    {
          add_child((yyvsp[(1) - (3)].node), (yyvsp[(3) - (3)].node));
          (yyval.node) = (yyvsp[(1) - (3)].node);
      ;}
    break;

  case 13:
#line 230 "src/parser.y"
    {
          (yyval.node) = new_node("Parameter", NULL);
          add_child((yyval.node), new_node("ParameterType", "int"));
      ;}
    break;

  case 14:
#line 235 "src/parser.y"
    {
          (yyval.node) = new_node("Parameter", NULL);
          add_child((yyval.node), new_node("ParameterType", "int"));
          add_child((yyval.node), new_node("Identifier", (yyvsp[(2) - (2)].text)));
      ;}
    break;

  case 15:
#line 243 "src/parser.y"
    {
          (yyval.node) = new_node("Block", NULL);
          add_child((yyval.node), (yyvsp[(2) - (3)].node));
      ;}
    break;

  case 16:
#line 251 "src/parser.y"
    {
          (yyval.node) = new_node("BlockItems", NULL);
      ;}
    break;

  case 17:
#line 255 "src/parser.y"
    {
          add_child((yyvsp[(1) - (2)].node), (yyvsp[(2) - (2)].node));
          (yyval.node) = (yyvsp[(1) - (2)].node);
      ;}
    break;

  case 18:
#line 263 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 19:
#line 267 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 20:
#line 274 "src/parser.y"
    {
          (yyval.node) = new_node("LocalDeclaration", (yyvsp[(2) - (3)].text));
      ;}
    break;

  case 21:
#line 278 "src/parser.y"
    {
          (yyval.node) = new_node("LocalDeclaration", (yyvsp[(2) - (5)].text));
          add_child((yyval.node), (yyvsp[(4) - (5)].node));
      ;}
    break;

  case 22:
#line 286 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 23:
#line 290 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 24:
#line 294 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 25:
#line 298 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 26:
#line 302 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 27:
#line 306 "src/parser.y"
    {
          (yyval.node) = new_node("BreakStatement", NULL);
      ;}
    break;

  case 28:
#line 310 "src/parser.y"
    {
          (yyval.node) = new_node("ContinueStatement", NULL);
      ;}
    break;

  case 29:
#line 314 "src/parser.y"
    {
          (yyval.node) = new_node("ReturnStatement", NULL);
          add_child((yyval.node), (yyvsp[(2) - (3)].node));
      ;}
    break;

  case 30:
#line 322 "src/parser.y"
    {
          (yyval.node) = NULL;
      ;}
    break;

  case 31:
#line 326 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 32:
#line 333 "src/parser.y"
    {
          (yyval.node) = new_node("EmptyStatement", NULL);
      ;}
    break;

  case 33:
#line 337 "src/parser.y"
    {
          (yyval.node) = new_node("ExpressionStatement", NULL);
          add_child((yyval.node), (yyvsp[(1) - (2)].node));
      ;}
    break;

  case 34:
#line 345 "src/parser.y"
    {
          (yyval.node) = new_node("IfStatement", NULL);
          add_child((yyval.node), (yyvsp[(3) - (5)].node));
          add_child((yyval.node), (yyvsp[(5) - (5)].node));
      ;}
    break;

  case 35:
#line 351 "src/parser.y"
    {
          (yyval.node) = new_node("IfElseStatement", NULL);
          add_child((yyval.node), (yyvsp[(3) - (7)].node));
          add_child((yyval.node), (yyvsp[(5) - (7)].node));
          add_child((yyval.node), (yyvsp[(7) - (7)].node));
      ;}
    break;

  case 36:
#line 361 "src/parser.y"
    {
          (yyval.node) = new_node("WhileStatement", NULL);
          add_child((yyval.node), (yyvsp[(3) - (5)].node));
          add_child((yyval.node), (yyvsp[(5) - (5)].node));
      ;}
    break;

  case 37:
#line 370 "src/parser.y"
    {
          (yyval.node) = new_node("ForStatement", NULL);
          add_child((yyval.node), (yyvsp[(3) - (8)].node));
          add_child((yyval.node), (yyvsp[(4) - (8)].node));
          add_child((yyval.node), (yyvsp[(6) - (8)].node));
          add_child((yyval.node), (yyvsp[(8) - (8)].node));
      ;}
    break;

  case 38:
#line 381 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 39:
#line 385 "src/parser.y"
    {
          (yyval.node) = new_node("ForInitializer", NULL);
          add_child((yyval.node), (yyvsp[(1) - (2)].node));
      ;}
    break;

  case 40:
#line 393 "src/parser.y"
    {
          (yyval.node) = new_node("EmptyExpression", NULL);
      ;}
    break;

  case 41:
#line 397 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 42:
#line 404 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 43:
#line 408 "src/parser.y"
    {
          (yyval.node) = new_node("Assignment", "=");
          add_child((yyval.node), (yyvsp[(1) - (3)].node));
          add_child((yyval.node), (yyvsp[(3) - (3)].node));
      ;}
    break;

  case 44:
#line 417 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 45:
#line 421 "src/parser.y"
    {
          (yyval.node) = new_node("LogicalExpression", "||");
          add_child((yyval.node), (yyvsp[(1) - (3)].node));
          add_child((yyval.node), (yyvsp[(3) - (3)].node));
      ;}
    break;

  case 46:
#line 430 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 47:
#line 434 "src/parser.y"
    {
          (yyval.node) = new_node("LogicalExpression", "&&");
          add_child((yyval.node), (yyvsp[(1) - (3)].node));
          add_child((yyval.node), (yyvsp[(3) - (3)].node));
      ;}
    break;

  case 48:
#line 443 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 49:
#line 447 "src/parser.y"
    {
          (yyval.node) = new_node("EqualityExpression", "==");
          add_child((yyval.node), (yyvsp[(1) - (3)].node));
          add_child((yyval.node), (yyvsp[(3) - (3)].node));
      ;}
    break;

  case 50:
#line 453 "src/parser.y"
    {
          (yyval.node) = new_node("EqualityExpression", "!=");
          add_child((yyval.node), (yyvsp[(1) - (3)].node));
          add_child((yyval.node), (yyvsp[(3) - (3)].node));
      ;}
    break;

  case 51:
#line 462 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 52:
#line 466 "src/parser.y"
    {
          (yyval.node) = new_node("RelationalExpression", "<");
          add_child((yyval.node), (yyvsp[(1) - (3)].node));
          add_child((yyval.node), (yyvsp[(3) - (3)].node));
      ;}
    break;

  case 53:
#line 472 "src/parser.y"
    {
          (yyval.node) = new_node("RelationalExpression", "<=");
          add_child((yyval.node), (yyvsp[(1) - (3)].node));
          add_child((yyval.node), (yyvsp[(3) - (3)].node));
      ;}
    break;

  case 54:
#line 478 "src/parser.y"
    {
          (yyval.node) = new_node("RelationalExpression", ">");
          add_child((yyval.node), (yyvsp[(1) - (3)].node));
          add_child((yyval.node), (yyvsp[(3) - (3)].node));
      ;}
    break;

  case 55:
#line 484 "src/parser.y"
    {
          (yyval.node) = new_node("RelationalExpression", ">=");
          add_child((yyval.node), (yyvsp[(1) - (3)].node));
          add_child((yyval.node), (yyvsp[(3) - (3)].node));
      ;}
    break;

  case 56:
#line 493 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 57:
#line 497 "src/parser.y"
    {
          (yyval.node) = new_node("AdditiveExpression", "+");
          add_child((yyval.node), (yyvsp[(1) - (3)].node));
          add_child((yyval.node), (yyvsp[(3) - (3)].node));
      ;}
    break;

  case 58:
#line 503 "src/parser.y"
    {
          (yyval.node) = new_node("AdditiveExpression", "-");
          add_child((yyval.node), (yyvsp[(1) - (3)].node));
          add_child((yyval.node), (yyvsp[(3) - (3)].node));
      ;}
    break;

  case 59:
#line 512 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 60:
#line 516 "src/parser.y"
    {
          (yyval.node) = new_node("MultiplicativeExpression", "*");
          add_child((yyval.node), (yyvsp[(1) - (3)].node));
          add_child((yyval.node), (yyvsp[(3) - (3)].node));
      ;}
    break;

  case 61:
#line 522 "src/parser.y"
    {
          (yyval.node) = new_node("MultiplicativeExpression", "/");
          add_child((yyval.node), (yyvsp[(1) - (3)].node));
          add_child((yyval.node), (yyvsp[(3) - (3)].node));
      ;}
    break;

  case 62:
#line 528 "src/parser.y"
    {
          (yyval.node) = new_node("MultiplicativeExpression", "%");
          add_child((yyval.node), (yyvsp[(1) - (3)].node));
          add_child((yyval.node), (yyvsp[(3) - (3)].node));
      ;}
    break;

  case 63:
#line 537 "src/parser.y"
    {
          (yyval.node) = new_node("UnaryExpression", "+");
          add_child((yyval.node), (yyvsp[(2) - (2)].node));
      ;}
    break;

  case 64:
#line 542 "src/parser.y"
    {
          (yyval.node) = new_node("UnaryExpression", "-");
          add_child((yyval.node), (yyvsp[(2) - (2)].node));
      ;}
    break;

  case 65:
#line 547 "src/parser.y"
    {
          (yyval.node) = new_node("UnaryExpression", "!");
          add_child((yyval.node), (yyvsp[(2) - (2)].node));
      ;}
    break;

  case 66:
#line 552 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 67:
#line 559 "src/parser.y"
    {
          (yyval.node) = new_node("IntegerLiteral", (yyvsp[(1) - (1)].text));
      ;}
    break;

  case 68:
#line 563 "src/parser.y"
    {
          (yyval.node) = new_node("Identifier", (yyvsp[(1) - (1)].text));
      ;}
    break;

  case 69:
#line 567 "src/parser.y"
    {
          (yyval.node) = new_node("FunctionCall", (yyvsp[(1) - (4)].text));
          add_child((yyval.node), (yyvsp[(3) - (4)].node));
      ;}
    break;

  case 70:
#line 572 "src/parser.y"
    {
          (yyval.node) = new_node("ParenthesizedExpression", NULL);
          add_child((yyval.node), (yyvsp[(2) - (3)].node));
      ;}
    break;

  case 71:
#line 580 "src/parser.y"
    {
          (yyval.node) = NULL;
      ;}
    break;

  case 72:
#line 584 "src/parser.y"
    {
          (yyval.node) = (yyvsp[(1) - (1)].node);
      ;}
    break;

  case 73:
#line 591 "src/parser.y"
    {
          (yyval.node) = new_node("ArgumentList", NULL);
          add_child((yyval.node), (yyvsp[(1) - (1)].node));
      ;}
    break;

  case 74:
#line 596 "src/parser.y"
    {
          add_child((yyvsp[(1) - (3)].node), (yyvsp[(3) - (3)].node));
          (yyval.node) = (yyvsp[(1) - (3)].node);
      ;}
    break;


/* Line 1267 of yacc.c.  */
#line 2201 "parser.tab.c"
      default: break;
    }
  YY_SYMBOL_PRINT ("-> $$ =", yyr1[yyn], &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);

  *++yyvsp = yyval;


  /* Now `shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */

  yyn = yyr1[yyn];

  yystate = yypgoto[yyn - YYNTOKENS] + *yyssp;
  if (0 <= yystate && yystate <= YYLAST && yycheck[yystate] == *yyssp)
    yystate = yytable[yystate];
  else
    yystate = yydefgoto[yyn - YYNTOKENS];

  goto yynewstate;


/*------------------------------------.
| yyerrlab -- here on detecting error |
`------------------------------------*/
yyerrlab:
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
#if ! YYERROR_VERBOSE
      yyerror (YY_("syntax error"));
#else
      {
	YYSIZE_T yysize = yysyntax_error (0, yystate, yychar);
	if (yymsg_alloc < yysize && yymsg_alloc < YYSTACK_ALLOC_MAXIMUM)
	  {
	    YYSIZE_T yyalloc = 2 * yysize;
	    if (! (yysize <= yyalloc && yyalloc <= YYSTACK_ALLOC_MAXIMUM))
	      yyalloc = YYSTACK_ALLOC_MAXIMUM;
	    if (yymsg != yymsgbuf)
	      YYSTACK_FREE (yymsg);
	    yymsg = (char *) YYSTACK_ALLOC (yyalloc);
	    if (yymsg)
	      yymsg_alloc = yyalloc;
	    else
	      {
		yymsg = yymsgbuf;
		yymsg_alloc = sizeof yymsgbuf;
	      }
	  }

	if (0 < yysize && yysize <= yymsg_alloc)
	  {
	    (void) yysyntax_error (yymsg, yystate, yychar);
	    yyerror (yymsg);
	  }
	else
	  {
	    yyerror (YY_("syntax error"));
	    if (yysize != 0)
	      goto yyexhaustedlab;
	  }
      }
#endif
    }



  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse look-ahead token after an
	 error, discard it.  */

      if (yychar <= YYEOF)
	{
	  /* Return failure if at end of input.  */
	  if (yychar == YYEOF)
	    YYABORT;
	}
      else
	{
	  yydestruct ("Error: discarding",
		      yytoken, &yylval);
	  yychar = YYEMPTY;
	}
    }

  /* Else will try to reuse look-ahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:

  /* Pacify compilers like GCC when the user code never invokes
     YYERROR and the label yyerrorlab therefore never appears in user
     code.  */
  if (/*CONSTCOND*/ 0)
     goto yyerrorlab;

  /* Do not reclaim the symbols of the rule which action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;	/* Each real token shifted decrements this.  */

  for (;;)
    {
      yyn = yypact[yystate];
      if (yyn != YYPACT_NINF)
	{
	  yyn += YYTERROR;
	  if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYTERROR)
	    {
	      yyn = yytable[yyn];
	      if (0 < yyn)
		break;
	    }
	}

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
	YYABORT;


      yydestruct ("Error: popping",
		  yystos[yystate], yyvsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  if (yyn == YYFINAL)
    YYACCEPT;

  *++yyvsp = yylval;


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", yystos[yyn], yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturn;

/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturn;

#ifndef yyoverflow
/*-------------------------------------------------.
| yyexhaustedlab -- memory exhaustion comes here.  |
`-------------------------------------------------*/
yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  /* Fall through.  */
#endif

yyreturn:
  if (yychar != YYEOF && yychar != YYEMPTY)
     yydestruct ("Cleanup: discarding lookahead",
		 yytoken, &yylval);
  /* Do not reclaim the symbols of the rule which action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
		  yystos[*yyssp], yyvsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif
#if YYERROR_VERBOSE
  if (yymsg != yymsgbuf)
    YYSTACK_FREE (yymsg);
#endif
  /* Make sure YYID is used.  */
  return YYID (yyresult);
}


#line 602 "src/parser.y"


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
