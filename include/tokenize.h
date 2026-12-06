#ifndef INCLUDE_TOKENIZE_H
#define INCLUDE_TOKENIZE_H 1

#include <sys/types.h>

ssize_t tokenize_input(const char *user_input, size_t max_tokens,
                       size_t max_token_len,
                       char out[max_tokens][max_token_len]);

#endif // !INCLUDE_TOKENIZE_H
