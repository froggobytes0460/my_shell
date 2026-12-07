#include <evaluate.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static ssize_t builtin_cmd_idx(const char *name) {
  for (int i = 0; builtins[i].name != NULL; i++) {
    if (strcmp(name, builtins[i].name) == 0) {
      return i;
    }
  }
  return -1;
}

static bool is_executable(const char *path) {
  struct stat file_st;
  if (stat(path, &file_st) != 0 || S_ISDIR(file_st.st_mode)) {
    return false;
  }
  return access(path, X_OK) == 0;
}

const char *resolve_command(const char *cmd) {
  if (!cmd || *cmd == '\0') {
    return NULL;
  }

  if (strchr(cmd, '/') != NULL) {
    return is_executable(cmd) ? strdup(cmd) : NULL;
  }

  const char *path_env = getenv("PATH");
  if (!path_env || *path_env == '\0') {
    return NULL;
  }

  char full_path[PATH_MAX];
  const char *start = path_env;

  for (;;) {
    const char *colon = strchr(start, ':');
    size_t len = colon ? (size_t)(colon - start) : strlen(start);

    int written;
    if (len == 0) {
      written = snprintf(full_path, sizeof(full_path), "./%s", cmd);
    } else {
      written = snprintf(full_path, sizeof(full_path), "%.*s/%s", (int)len,
                         start, cmd);
    }

    if (written > 0 && (size_t)written < sizeof(full_path) &&
        is_executable(full_path)) {
      return strdup(full_path);
    }

    if (!colon) {
      break; // Reached the end of PATH
    }
    start = colon + 1;
  }

  return NULL;
}

bool evaluate_cmd(int argc, const char *argv[]) {
  const char *cmd_name = argv[0];
  ssize_t builtin_idx = builtin_cmd_idx(cmd_name);
  if (builtin_idx != -1) {
    if (!builtins[builtin_idx].func) {
      return false;
    }
    builtins[builtin_idx].func(argc, argv);
    return true;
  }

  const char *full_cmd = resolve_command(cmd_name);
  if (full_cmd != NULL) {
    // TODO: Currently just prints the full command, next is fork+exec.
    printf("%s\n", full_cmd);
    free((void *)full_cmd);
    return true;
  }

  return false;
}
