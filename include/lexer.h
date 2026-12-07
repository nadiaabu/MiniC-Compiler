#ifndef LEXER_H
#define LEXER_H

#include "token.h"

/* Returns 1 on success, 0 on I/O failure, 2 on a resource-limit violation. */
int lexer_init(const char *source_path);

Token lexer_next_token(void);

void lexer_close(void);

#endif