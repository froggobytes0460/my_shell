#include <evaluate.h>
#include <get_ui.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <tokenize.h>

// Splits argv in place at operator tokens into NULL-terminated stages.
// Returns the number of stages, or 0 if a stage is empty (syntax error).
static size_t split_pipeline(size_t ntokens, char *argv[], const bool is_op[],
                             char **stages[], int argcs[]) {
  size_t n_stages = 1;
  stages[0] = argv;
  argcs[0] = 0;
  for (size_t i = 0; i < ntokens; i++) {
    if (!is_op[i]) {
      argcs[n_stages - 1]++;
      continue;
    }
    if (argcs[n_stages - 1] == 0) {
      return 0;
    }
    argv[i] = NULL;
    stages[n_stages] = &argv[i + 1];
    argcs[n_stages] = 0;
    n_stages++;
  }
  return argcs[n_stages - 1] == 0 ? 0 : n_stages;
}

// Empty on purpose: catching SIGINT makes blocking calls fail with EINTR, so
// `get_ui` can drop the line and reprompt
static void on_sigint(int signo) { (void)signo; }

int main(void) {
  struct sigaction sigint_action = {.sa_handler = on_sigint};
  sigemptyset(&sigint_action.sa_mask);
  sigaction(SIGINT, &sigint_action, NULL);

  struct sigaction sigquit_action = {.sa_handler = SIG_IGN};
  sigemptyset(&sigquit_action.sa_mask);
  sigaction(SIGQUIT, &sigquit_action, NULL);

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
    } else if (tokens_read > 0) {
      for (ssize_t i = 0; i < tokens_read; i++) {
        argv[i] = tokens[i];
      }
      argv[tokens_read] = NULL;

      char **stages[MAX_TOKENS_IN_UI];
      int argcs[MAX_TOKENS_IN_UI];
      size_t n_stages =
          split_pipeline((size_t)tokens_read, argv, is_op, stages, argcs);
      if (n_stages == 0) {
        fprintf(stderr, "my_shell: syntax error near unexpected token `|'\n");
      } else if (n_stages == 1) {
        if (strcmp(argv[0], "exit") == 0) {
          free(user_input);
          return EXIT_SUCCESS;
        }
        evaluate_cmd(argcs[0], (char *const *)argv);
      } else {
        run_pipeline(n_stages, argcs, stages);
      }
    }
    free(user_input);
  }
  return EXIT_SUCCESS;
}
