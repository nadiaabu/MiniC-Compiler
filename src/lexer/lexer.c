#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include "token.h"
#include "lexer.h"

static char *source = NULL;
static size_t source_length = 0;
static size_t position = 0;

static int current_line = 1;
static int current_column = 1;
static int line_has_item = 0;
static unsigned int emitted_tokens = 0;
static int brace_depth = 0;
static int paren_depth = 0;
#define MAX_SOURCE_BYTES 32768
#define MAX_SOURCE_TOKENS 4000
#define MAX_SOURCE_NESTING 16
#define MAX_SOURCE_LINE 2048

static char source_name[MAX_SOURCE_PATH];

/* Current character: -1 means end of file */
static int peek(void)
{
    if (position >= source_length)
        return -1;

    return (unsigned char)source[position];
}

static int peek_next(void)
{
    if (position + 1 >= source_length)
        return -1;

    return (unsigned char)source[position + 1];
}

static int is_letter(int c)
{
    return (c >= 'A' && c <= 'Z') ||
           (c >= 'a' && c <= 'z') ||
           c == '_';
}

static int is_digit(int c)
{
    return c >= '0' && c <= '9';
}

static int is_alphanumeric(int c)
{
    return is_letter(c) || is_digit(c);
}

/* Advance source position */
static void advance(void)
{
    if (position >= source_length)
        return;

    if (source[position] == '\r')
    {
        position++;

        if (position < source_length &&
            source[position] == '\n')
        {
            position++;
        }

        current_line++;
        current_column = 1;
        line_has_item = 0;
    }
    else if (source[position] == '\n')
    {
        position++;
        current_line++;
        current_column = 1;
        line_has_item = 0;
    }
    else
    {
        position++;
        current_column++;
    }
}

/* Create token */
static Token make_token(TokenType type,
                        size_t start,
                        size_t end,
                        int line,
                        int column,
                        const char *message)
{
    Token token;
    size_t length = end - start;

    memset(&token, 0, sizeof(token));

    token.type = type;
    token.line = line;
    token.column = column;

    snprintf(token.source_path,
             sizeof(token.source_path),
             "%s", source_name);

    if (length >= sizeof(token.lexeme))
        length = sizeof(token.lexeme) - 1;

    if (source != NULL && length > 0)
    {
        memcpy(token.lexeme, source + start, length);
        token.lexeme[length] = '\0';
    }

    if (message != NULL)
    {
        snprintf(token.error_message,
                 sizeof(token.error_message),
                 "%s", message);
    }

    return token;
}

static Token make_error(size_t start,
                        size_t end,
                        int line,
                        int column,
                        const char *message)
{
    return make_token(TOKEN_ERROR,
                      start, end,
                      line, column,
                      message);
}

/* C23 reserved words not supported by MiniC */
static int is_reserved_word(const char *word)
{
    static const char *reserved[] = {
        "alignas", "alignof", "auto",
        "bool", "case", "char", "const",
        "constexpr", "default", "do",
        "double", "enum", "extern",
        "false", "float", "goto",
        "inline", "long", "nullptr",
        "register", "restrict", "short",
        "signed", "sizeof", "static",
        "static_assert", "struct", "switch",
        "thread_local", "true", "typeof",
        "typeof_unqual", "union", "unsigned",
        "volatile",

        "_Alignas", "_Alignof", "_Atomic",
        "_BitInt", "_Bool", "_Complex",
        "_Decimal32", "_Decimal64",
        "_Decimal128", "_Generic",
        "_Imaginary", "_Noreturn",
        "_Static_assert", "_Thread_local"
    };

    size_t count = sizeof(reserved) / sizeof(reserved[0]);

    for (size_t i = 0; i < count; i++)
    {
        if (strcmp(word, reserved[i]) == 0)
            return 1;
    }

    return 0;
}

/* Identify keywords and identifiers */
static Token scan_identifier(void)
{
    size_t start = position;
    int line = current_line;
    int column = current_column;

    while (is_alphanumeric(peek()))
        advance();

    size_t end = position;
    size_t length = end - start;

    line_has_item = 1;

    if (length >= MAX_LEXEME_LENGTH)
    {
        return make_error(start, end, line, column,
                          "Identifier is too long");
    }

    char word[MAX_LEXEME_LENGTH];

    memcpy(word, source + start, length);
    word[length] = '\0';

    struct Keyword
    {
        const char *name;
        TokenType type;
    };

    static const struct Keyword keywords[] = {
        {"int", TOKEN_INT},
        {"void", TOKEN_VOID},
        {"if", TOKEN_IF},
        {"else", TOKEN_ELSE},
        {"while", TOKEN_WHILE},
        {"for", TOKEN_FOR},
        {"break", TOKEN_BREAK},
        {"continue", TOKEN_CONTINUE},
        {"return", TOKEN_RETURN}
    };

    size_t count = sizeof(keywords) / sizeof(keywords[0]);

    for (size_t i = 0; i < count; i++)
    {
        if (strcmp(word, keywords[i].name) == 0)
        {
            return make_token(keywords[i].type,
                              start, end, line, column, NULL);
        }
    }

    if (is_reserved_word(word))
    {
        return make_error(start, end, line, column,
                          "Reserved C23 word is not allowed");
    }

    return make_token(TOKEN_IDENTIFIER,
                      start, end, line, column, NULL);
}

/* Identify integer literals */
static Token scan_number(void)
{
    size_t start = position;
    int line = current_line;
    int column = current_column;

    /*
       Consume the complete malformed numeric-looking sequence.
       This prevents invalid forms from becoming multiple tokens.
    */
    while (is_alphanumeric(peek()) ||
           peek() == '.')
    {
        advance();

        if ((source[position - 1] == 'e' ||
             source[position - 1] == 'E') &&
            (peek() == '+' || peek() == '-'))
        {
            advance();
        }
    }

    size_t end = position;
    size_t length = end - start;

    line_has_item = 1;

    if (length >= MAX_LEXEME_LENGTH)
    {
        return make_error(start, end, line, column,
                          "Integer literal is too long");
    }

    char number[MAX_LEXEME_LENGTH];

    memcpy(number, source + start, length);
    number[length] = '\0';

    if (number[0] == '0' && length > 1)
    {
        return make_error(start, end, line, column,
                          "Leading-zero integer is not supported");
    }

    for (size_t i = 0; i < length; i++)
    {
        if (!is_digit((unsigned char)number[i]))
        {
            return make_error(start, end, line, column,
                              "Invalid integer literal");
        }
    }

    unsigned int value = 0;

    for (size_t i = 0; i < length; i++)
    {
        unsigned int digit =
            (unsigned int)(number[i] - '0');

        if (value > (2147483647U - digit) / 10U)
        {
            return make_error(start, end, line, column,
                              "Integer exceeds 2147483647");
        }

        value = value * 10U + digit;
    }

    return make_token(TOKEN_INTEGER,
                      start, end, line, column, NULL);
}

/* Skip whitespace and comments */
static int skip_ignored(Token *error_token)
{
    while (position < source_length)
    {
        int c = peek();
        int next = peek_next();

        /* ASCII whitespace */
        if (c == ' ' || c == '\t' ||
            c == '\v' || c == '\f' ||
            c == '\n' || c == '\r')
        {
            advance();
            continue;
        }

        /* Single-line comment */
        if (c == '/' && next == '/')
        {
            advance();
            advance();

            while (position < source_length &&
                   peek() != '\n' &&
                   peek() != '\r')
            {
                advance();
            }

            continue;
        }

        /* Multi-line comment */
        if (c == '/' && next == '*')
        {
            size_t start = position;
            int line = current_line;
            int column = current_column;

            advance();
            advance();

            int closed = 0;

            while (position < source_length)
            {
                if (peek() == '*' && peek_next() == '/')
                {
                    advance();
                    advance();
                    closed = 1;
                    break;
                }

                advance();
            }

            if (!closed)
            {
                *error_token = make_error(
                    start, position, line, column,
                    "Unterminated block comment"
                );

                return 1;
            }

            continue;
        }

        break;
    }

    return 0;
}

/* Initialize lexer and read source file */
int lexer_init(const char *source_path)
{
    if (source_path == NULL)
        return 0;

    FILE *file = fopen(source_path, "rb");

    if (file == NULL)
        return 0;

    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        return 0;
    }

    long file_size = ftell(file);

    if (file_size < 0)
    {
        fclose(file);
        return 0;
    }
    if (file_size > MAX_SOURCE_BYTES)
    {
        fclose(file);
        return 2;
    }

    rewind(file);

    char *new_source = malloc((size_t)file_size + 1);

    if (new_source == NULL)
    {
        fclose(file);
        return 0;
    }

    size_t bytes_read = fread(
        new_source, 1, (size_t)file_size, file
    );

    if (ferror(file))
    {
        free(new_source);
        fclose(file);
        return 0;
    }

    fclose(file);

    int line_length = 0;
    for (size_t i = 0; i < bytes_read; ++i)
    {
        if (new_source[i] == '\n' || new_source[i] == '\r')
            line_length = 0;
        else if (++line_length > MAX_SOURCE_LINE)
        {
            free(new_source);
            return 2;
        }
    }

    new_source[bytes_read] = '\0';

    free(source);

    source = new_source;
    source_length = bytes_read;
    position = 0;

    current_line = 1;
    current_column = 1;
    line_has_item = 0;
    emitted_tokens = 0;
    brace_depth = 0;
    paren_depth = 0;

    snprintf(source_name,
             sizeof(source_name),
             "%s", source_path);

    return 1;
}

/* Return next token */
static Token lexer_next_token_impl(void)
{
    if (source == NULL)
    {
        Token token;
        memset(&token, 0, sizeof(token));

        token.type = TOKEN_ERROR;

        snprintf(token.error_message,
                 sizeof(token.error_message),
                 "%s", "Lexer is not initialized");

        return token;
    }

    Token ignored_error;

    if (skip_ignored(&ignored_error))
        return ignored_error;

    if (position >= source_length)
    {
        return make_token(
            TOKEN_EOF,
            position, position,
            current_line, current_column,
            NULL
        );
    }

    size_t start = position;
    int line = current_line;
    int column = current_column;

    int c = peek();
    int next = peek_next();

    /* Unsupported line splicing */
    if (c == '\\' && (next == '\n' || next == '\r'))
    {
        advance();
        advance();

        return make_error(
            start, position, line, column,
            "UNSUPPORTED_LINE_SPLICING"
        );
    }

    /* Non-ASCII character */
    if (c > 127)
    {
        advance();
        line_has_item = 1;

        return make_error(
            start, position, line, column,
            "Non-ASCII source character is not supported"
        );
    }

    /* Preprocessing directives */
    if (c == '#' || (c == '%' && next == ':'))
    {
        int was_first_item = !line_has_item;

        if (c == '#')
        {
            advance();
        }
        else
        {
            advance();
            advance();
        }

        line_has_item = 1;

        if (was_first_item)
        {
            return make_error(
                start, position, line, column,
                "UNSUPPORTED_PREPROCESSING_DIRECTIVE"
            );
        }

        return make_error(
            start, position, line, column,
            "Unknown or unsupported character"
        );
    }

    /* Identifiers and keywords */
    if (is_letter(c))
        return scan_identifier();

    /* Integer literals */
    if (is_digit(c))
        return scan_number();

    /* String and character literals */
    if (c == '"' || c == '\'')
    {
        int quote = c;
        advance();

        int closed = 0;

        while (position < source_length)
        {
            if (peek() == '\\')
            {
                advance();

                if (position < source_length)
                    advance();

                continue;
            }

            if (peek() == quote)
            {
                advance();
                closed = 1;
                break;
            }

            if (peek() == '\n' || peek() == '\r')
                break;

            advance();
        }

        line_has_item = 1;

        if (!closed)
        {
            return make_error(
                start, position, line, column,
                "Unterminated string or character literal"
            );
        }

        return make_error(
            start, position, line, column,
            "String and character literals are not supported"
        );
    }

    /* Unsupported multi-character operators */
    const char *unsupported[] = {
        "++", "--", "+=", "-=", "*=", "/=", "%=",
        "<<", ">>", "&=", "|=", "^=", "?",
        "<<=", ">>="
    };

    size_t unsupported_count =
        sizeof(unsupported) / sizeof(unsupported[0]);

    for (size_t i = 0; i < unsupported_count; i++)
    {
        size_t len = strlen(unsupported[i]);

        if (position + len <= source_length &&
            strncmp(source + position, unsupported[i], len) == 0)
        {
            for (size_t j = 0; j < len; j++)
                advance();

            line_has_item = 1;

            return make_token(
                TOKEN_UNSUPPORTED_OPERATOR,
                start, position, line, column, NULL
            );
        }
    }

    /* Supported two-character operators */
    if (c == '&' && next == '&')
    {
        advance();
        advance();
        line_has_item = 1;

        return make_token(
            TOKEN_AND, start, position, line, column, NULL
        );
    }

    if (c == '|' && next == '|')
    {
        advance();
        advance();
        line_has_item = 1;

        return make_token(
            TOKEN_OR, start, position, line, column, NULL
        );
    }

    if (c == '<' && next == '=')
    {
        advance();
        advance();
        line_has_item = 1;

        return make_token(
            TOKEN_LESS_EQUAL, start, position, line, column, NULL
        );
    }

    if (c == '>' && next == '=')
    {
        advance();
        advance();
        line_has_item = 1;

        return make_token(
            TOKEN_GREATER_EQUAL, start, position, line, column, NULL
        );
    }

    if (c == '=' && next == '=')
    {
        advance();
        advance();
        line_has_item = 1;

        return make_token(
            TOKEN_EQUAL, start, position, line, column, NULL
        );
    }

    if (c == '!' && next == '=')
    {
        advance();
        advance();
        line_has_item = 1;

        return make_token(
            TOKEN_NOT_EQUAL, start, position, line, column, NULL
        );
    }

    /* Single-character operators and separators */
    TokenType type;

    switch (c)
    {
        case '+': type = TOKEN_PLUS; break;
        case '-': type = TOKEN_MINUS; break;
        case '*': type = TOKEN_MULTIPLY; break;
        case '/': type = TOKEN_DIVIDE; break;
        case '%': type = TOKEN_MODULO; break;

        case '<': type = TOKEN_LESS; break;
        case '>': type = TOKEN_GREATER; break;
        case '!': type = TOKEN_NOT; break;
        case '=': type = TOKEN_ASSIGN; break;

        case '(': type = TOKEN_LPAREN; break;
        case ')': type = TOKEN_RPAREN; break;
        case '{': type = TOKEN_LBRACE; break;
        case '}': type = TOKEN_RBRACE; break;
        case ';': type = TOKEN_SEMICOLON; break;
        case ',': type = TOKEN_COMMA; break;

        default:
            advance();
            line_has_item = 1;

            return make_error(
                start, position, line, column,
                "Unknown or unsupported character"
            );
    }

    advance();
    line_has_item = 1;

    return make_token(
        type, start, position, line, column, NULL
    );
}


Token lexer_next_token(void)
{
    Token token = lexer_next_token_impl();
    if (token.type == TOKEN_EOF || token.type == TOKEN_ERROR)
        return token;

    if (emitted_tokens >= MAX_SOURCE_TOKENS)
    {
        token.type = TOKEN_ERROR;
        snprintf(token.error_message, sizeof(token.error_message),
                 "LIMIT_ERROR: source exceeds %d tokens", MAX_SOURCE_TOKENS);
        return token;
    }
    emitted_tokens++;

    if (token.type == TOKEN_LBRACE && ++brace_depth > MAX_SOURCE_NESTING)
    {
        token.type = TOKEN_ERROR;
        snprintf(token.error_message, sizeof(token.error_message),
                 "LIMIT_ERROR: block nesting exceeds %d", MAX_SOURCE_NESTING);
        return token;
    }
    if (token.type == TOKEN_RBRACE && brace_depth > 0) brace_depth--;
    if (token.type == TOKEN_LPAREN && ++paren_depth > MAX_SOURCE_NESTING)
    {
        token.type = TOKEN_ERROR;
        snprintf(token.error_message, sizeof(token.error_message),
                 "LIMIT_ERROR: expression/parenthesis nesting exceeds %d", MAX_SOURCE_NESTING);
        return token;
    }
    if (token.type == TOKEN_RPAREN && paren_depth > 0) paren_depth--;
    return token;
}

/* Release lexer resources */
void lexer_close(void)
{
    free(source);

    source = NULL;
    source_length = 0;
    position = 0;

    current_line = 1;
    current_column = 1;
    line_has_item = 0;
    emitted_tokens = 0;
    brace_depth = 0;
    paren_depth = 0;

    source_name[0] = '\0';
}