#include <evaluate.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

static ssize_t builtin_cmd_idx(const char *name) {
  for (int i = 0; builtins[i].name != NULL; i++) {
    if (strcmp(name, builtins[i].name) == 0) {
      return i;
    }
  }
  return -1;
}

bool evaluate_cmd(int argc, const char *argv[]) {
  if (argc <= 0 || !argv || !argv[0]) {
    return true;
  }
  const char *cmd_name = argv[0];
  ssize_t builtin_idx = builtin_cmd_idx(cmd_name);
  if (builtin_idx != -1) {
    if (!builtins[builtin_idx].func) {
      return false;
    }
    builtins[builtin_idx].func(argc, argv);
    return true;
  }
  return false;
}
