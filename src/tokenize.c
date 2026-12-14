#include <ctype.h>
#include <stdbool.h>
#include <string.h>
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

static int emit_operator(struct tokenizer_state *state, unsigned char chr,
                         size_t max_tokens, size_t max_token_len,
                         char out[max_tokens][max_token_len],
                         bool is_op[max_tokens]) {
  flush_token(state, max_tokens, max_token_len, out);
  if (state->out_cursor >= max_tokens) {
    return -1; // No room for the operator token
  }
  out[state->out_cursor][0] = (char)chr;
  out[state->out_cursor][1] = '\0';
  is_op[state->out_cursor] = true;
  state->out_cursor++;
  state->idx++;
  return 0;
}

static int resolve_escape(struct tokenizer_state *state, const char *user_input,
                          unsigned char *chr) {
  if (*chr != '\\' || state->ctx == IN_SINGLE_QUOTE_CONTEXT) {
    return 0;
  }
  unsigned char next = (unsigned char)user_input[state->idx + 1];
  if (next == '\0') {
    return -1; // Trailing backslash with nothing to escape
  }
  if (state->ctx == IN_NO_CONTEXT || strchr("\"\\$`", next) != NULL) {
    state->idx++;
    *chr = next;
  }
  return 0;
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

const char *tok_strerror(enum tok_err err) {
  switch (err) {
  case TOK_OK:
    return "unkown error";
  case TOK_ERR_TOO_MANY_TOKENS:
    return "input contained too many tokens";
  case TOK_ERR_TOKEN_TOO_LONG:
    return "input too long";
  case TOK_ERR_UNCLOSED_QUOTE:
    return "quote unclosed";
  case TOK_ERR_TRAILING_BACKSLASH:
    return "trailing backslash in input";
  default:
    return "unkown error";
  }
}

ssize_t tokenize_input(const char *user_input, size_t max_tokens,
                       size_t max_token_len,
                       char out[max_tokens][max_token_len],
                       bool is_op[max_tokens], enum tok_err *err) {
  memset(is_op, false, max_tokens * sizeof(*is_op));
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
      *err = TOK_ERR_TOO_MANY_TOKENS;
      return -1; // Too many tokens
    }

    if (chr == '|' && state.ctx == IN_NO_CONTEXT) {
      if (emit_operator(&state, chr, max_tokens, max_token_len, out, is_op) !=
          0) {
        *err = TOK_ERR_TOO_MANY_TOKENS;
        return -1;
      }
      continue;
    }

    if (handle_quote(&state, chr)) {
      continue;
    }

    if (resolve_escape(&state, user_input, &chr) != 0) {
      *err = TOK_ERR_TRAILING_BACKSLASH;
      return -1;
    }

    if (append_char(&state, chr, max_tokens, max_token_len, out) != 0) {
      *err = TOK_ERR_TOKEN_TOO_LONG;
      return -1; // Token too long for output buffer
    }
    state.idx++;
  }

  if (state.ctx != IN_NO_CONTEXT) {
    *err = TOK_ERR_UNCLOSED_QUOTE;
    return -1; // Unclosed quote
  }

  flush_token(&state, max_tokens, max_token_len, out);
  return (ssize_t)state.out_cursor;
}
