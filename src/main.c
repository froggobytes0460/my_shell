#include <evaluate.h>
#include <get_ui.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <tokenize.h>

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
    bool is_op[MAX_TOKENS_IN_UI];
    char *argv[MAX_TOKENS_IN_UI + 1];

    enum tok_err err = TOK_OK;
    ssize_t tokens_read = tokenize_input(user_input, MAX_TOKENS_IN_UI,
                                         MAX_TOKEN_LEN, tokens, is_op, &err);
    if (tokens_read == -1) {
      fprintf(stderr, "my_shell: %s\n", tok_strerror(err));
    } else {
      for (ssize_t i = 0; i < tokens_read; i++) {
        argv[i] = tokens[i];
      }
      argv[tokens_read] = NULL;
      if (strcmp(argv[0], "exit") == 0) {
        free(user_input);
        return EXIT_SUCCESS;
      }
      evaluate_cmd((int)tokens_read, (char *const *)argv);
    }
    free(user_input);
  }
  return EXIT_SUCCESS;
}
