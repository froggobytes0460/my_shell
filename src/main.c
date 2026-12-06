#include <get_ui.h>
#include <stdio.h>
#include <stdlib.h>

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
  }
  return EXIT_SUCCESS;
}
