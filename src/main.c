#include <get_ui.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <tokenize.h>

#define MAX_TOKENS_IN_UI 300
#define MAX_TOKEN_LEN 200

// Stub rn, stays untill execute+fork implemented.
void print_tokens(char tokens[][MAX_TOKEN_LEN], size_t num_tokens) {
  for (size_t i = 0; i < num_tokens; i++) {
    printf("%zu#: [%s]\n", i + 1, tokens[i]);
  }
}

int main(void) {
  for (;;) {
    char *user_input = get_ui();
    if (user_input == NULL) {
      printf("\n");
      break;
    }
    if (user_input[0] == '\0') {
      free(user_input);
      continue;
    }
    char tokens[MAX_TOKENS_IN_UI][MAX_TOKEN_LEN];
    enum tok_err err = TOK_OK;
    ssize_t tokens_read = tokenize_input(user_input, MAX_TOKENS_IN_UI,
                                         MAX_TOKEN_LEN, tokens, &err);
    if (tokens_read == -1) {
      fprintf(stderr, "my_shell: %s\n", tok_strerror(err));
    } else {
      print_tokens(tokens, (size_t)tokens_read);
    }
    free(user_input);
  }
  return EXIT_SUCCESS;
}
