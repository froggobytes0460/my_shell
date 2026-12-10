#include <errno.h>
#include <get_ui.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

char *get_ui(void) {
  char *user_input = NULL;
  size_t len = 0;
  ssize_t read;
  const bool interactive = isatty(STDIN_FILENO) != 0;

  for (;;) {
    if (interactive) {
      printf("%s", PROMPT);
      fflush(stdout);
    }
    errno = 0;
    read = getline(&user_input, &len, stdin);
    if (read != -1) {
      break;
    }
    if (errno != EINTR) {
      free(user_input);
      return NULL;
    }
    // Ctrl-C: drop the partial line and show a fresh prompt.
    clearerr(stdin);
    printf("\n");
  }

  if (read > 0 && user_input[read - 1] == '\n') {
    user_input[read - 1] = '\0';
  }
  return user_input;
}
