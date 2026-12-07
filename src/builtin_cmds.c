#include <evaluate.h>
#include <limits.h>
#include <stdio.h>
#include <unistd.h>

static int builtin_pwd(int argc, const char *argv[]) {
  (void)argc;
  (void)argv;

  char curr_path[PATH_MAX];
  if (getcwd(curr_path, sizeof(curr_path)) != NULL) {
    printf("%s\n", curr_path);
  } else {
    perror("my_shell: pwd");
    return 1;
  }
  return 0;
}

const builtin_cmd_t builtins[] = {
    {"pwd", builtin_pwd},
    {NULL, NULL},
};
