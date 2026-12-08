#ifndef INCLUDE_TOKENIZE_H
#define INCLUDE_TOKENIZE_H 1

#include <stdbool.h>
#include <sys/types.h>

#define MAX_TOKENS_IN_UI 300
#define MAX_TOKEN_LEN 200

enum tok_err {
  TOK_OK = 0,
  TOK_ERR_TOO_MANY_TOKENS,
  TOK_ERR_TOKEN_TOO_LONG,
  TOK_ERR_UNCLOSED_QUOTE,
  TOK_ERR_TRAILING_BACKSLASH,
};

const char *tok_strerror(enum tok_err err);

// Tokenizes user input and returns number of tokens parsed, -1 on error.
// is_op[i] is set to true when out[i] is an unquoted operator (e.g. `|`).
ssize_t tokenize_input(const char *user_input, size_t max_tokens,
                       size_t max_token_len,
                       char out[max_tokens][max_token_len],
                       bool is_op[max_tokens], enum tok_err *err);

#endif // !INCLUDE_TOKENIZE_H
