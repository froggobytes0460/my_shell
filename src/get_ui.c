#include <get_ui.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#define PROMPT "$> "

char *get_ui(void) {
  printf("%s", PROMPT);
  fflush(stdout);

  char *user_input = NULL;
  size_t len = 0;
  ssize_t read = getline(&user_input, &len, stdin);
  if (read == -1) {
    free(user_input);
    return NULL;
  }

  if (read > 0 && user_input[read - 1] == '\n') {
    user_input[read - 1] = '\0';
  }
  return user_input;
}
