#ifndef TOKEN_H
#define TOKEN_H

#define MAX_LEXEME_LENGTH 256
#define MAX_SOURCE_PATH 512

typedef enum
{
    TOKEN_ERROR,
    TOKEN_EOF,

    TOKEN_INT,
    TOKEN_VOID,
    TOKEN_IF,
    TOKEN_ELSE,
    TOKEN_WHILE,
    TOKEN_FOR,
    TOKEN_BREAK,
    TOKEN_CONTINUE,
    TOKEN_RETURN,

    TOKEN_IDENTIFIER,
    TOKEN_INTEGER,

    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_MULTIPLY,
    TOKEN_DIVIDE,
    TOKEN_MODULO,

    TOKEN_LESS,
    TOKEN_LESS_EQUAL,
    TOKEN_GREATER,
    TOKEN_GREATER_EQUAL,
    TOKEN_EQUAL,
    TOKEN_NOT_EQUAL,

    TOKEN_NOT,
    TOKEN_AND,
    TOKEN_OR,
    TOKEN_ASSIGN,

    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_LBRACE,
    TOKEN_RBRACE,
    TOKEN_SEMICOLON,
    TOKEN_COMMA,

    TOKEN_UNSUPPORTED_OPERATOR

} TokenType;

typedef struct
{
    TokenType type;
    char lexeme[MAX_LEXEME_LENGTH];
    char source_path[MAX_SOURCE_PATH];
    char error_message[MAX_LEXEME_LENGTH];

    int line;
    int column;

} Token;

#endif