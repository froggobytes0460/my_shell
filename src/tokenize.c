#include <ctype.h>
#include <stdbool.h>
#include <sys/types.h>
#include <tokenize.h>

enum parse_context {
  IN_NO_CONTEXT,
  IN_DOUBLE_QUOTE_CONTEXT,
  IN_SINGLE_QUOTE_CONTEXT,
};

struct tokenizer_state {
  enum parse_context ctx;
  size_t out_cursor;
  size_t arg_cursor;
  size_t idx;
  bool has_active_token;
};

static void flush_token(struct tokenizer_state *state, size_t max_tokens,
                        size_t max_token_len,
                        char out[max_tokens][max_token_len]) {
  if (!state->has_active_token) {
    return;
  }
  out[state->out_cursor][state->arg_cursor] = '\0';
  state->out_cursor++;
  state->arg_cursor = 0;
  state->has_active_token = false;
}

static bool handle_quote(struct tokenizer_state *state, unsigned char chr) {
  if (chr == '\'' && state->ctx != IN_DOUBLE_QUOTE_CONTEXT) {
    state->ctx =
        (state->ctx == IN_NO_CONTEXT) ? IN_SINGLE_QUOTE_CONTEXT : IN_NO_CONTEXT;
    state->has_active_token = true;
    state->idx++;
    return true;
  }
  if (chr == '\"' && state->ctx != IN_SINGLE_QUOTE_CONTEXT) {
    state->ctx =
        (state->ctx == IN_NO_CONTEXT) ? IN_DOUBLE_QUOTE_CONTEXT : IN_NO_CONTEXT;
    state->has_active_token = true;
    state->idx++;
    return true;
  }
  return false;
}

static int append_char(struct tokenizer_state *state, unsigned char chr,
                       size_t max_tokens, size_t max_token_len,
                       char out[max_tokens][max_token_len]) {
  if (state->out_cursor >= max_tokens ||
      state->arg_cursor + 1 >= max_token_len) {
    return -1;
  }
  out[state->out_cursor][state->arg_cursor++] = (char)chr;
  state->has_active_token = true;
  return 0;
}

ssize_t tokenize_input(const char *user_input, size_t max_tokens,
                       size_t max_token_len,
                       char out[max_tokens][max_token_len]) {
  struct tokenizer_state state = {
      .ctx = IN_NO_CONTEXT,
      .out_cursor = 0,
      .arg_cursor = 0,
      .idx = 0,
      .has_active_token = false,
  };

  while (user_input[state.idx] != '\0') {
    unsigned char chr = (unsigned char)user_input[state.idx];

    if (isspace(chr) && state.ctx == IN_NO_CONTEXT) {
      flush_token(&state, max_tokens, max_token_len, out);
      state.idx++;
      continue;
    }

    if (state.out_cursor >= max_tokens) {
      return -1; // Too many tokens
    }

    if (handle_quote(&state, chr)) {
      continue;
    }

    if (chr == '\\' && state.ctx != IN_SINGLE_QUOTE_CONTEXT) {
      if (user_input[state.idx + 1] == '\0') {
        return -1; // Trailing backslash with nothing to escape
      }
      state.idx++;
      chr = (unsigned char)user_input[state.idx];
    }

    if (append_char(&state, chr, max_tokens, max_token_len, out) != 0) {
      return -1; // Token too long for output buffer
    }
    state.idx++;
  }

  if (state.ctx != IN_NO_CONTEXT) {
    return -1; // Unclosed quote
  }

  flush_token(&state, max_tokens, max_token_len, out);
  return (ssize_t)state.out_cursor;
}
