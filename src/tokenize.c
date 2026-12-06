#include <ctype.h>
#include <sys/types.h>
#include <tokenize.h>

ssize_t tokenize_input(const char *user_input, size_t max_tokens,
                       size_t max_token_len,
                       char out[max_tokens][max_token_len]) {
  size_t out_cursor = 0;
  size_t arg_cursor = 0;
  size_t idx = 0;

  while (user_input[idx] != '\0') {
    unsigned char chr = (unsigned char)user_input[idx];

    if (isspace(chr)) {
      if (arg_cursor > 0) {
        out[out_cursor][arg_cursor] = '\0';
        out_cursor++;
        arg_cursor = 0;
      }
      idx++;
      continue;
    }

    if (out_cursor >= max_tokens) {
      return -1; // Too many tokens
    }

    if (chr == '\\') {
      if (user_input[idx + 1] == '\0') {
        return -1; // Trailing backslash with nothing to escape
      }
      idx++; // Skip current character and advance to escaped character
      chr = (unsigned char)user_input[idx];
    }

    if (arg_cursor + 1 >= max_token_len) {
      return -1; // Token too long for output buffer
    }
    out[out_cursor][arg_cursor++] = (char)chr;
    idx++;
  }

  if (arg_cursor > 0) {
    out[out_cursor][arg_cursor] = '\0';
    out_cursor++;
  }

  return (ssize_t)out_cursor;
}
