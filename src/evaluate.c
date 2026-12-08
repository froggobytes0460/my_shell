#include <errno.h>
#include <evaluate.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static builtin_func find_builtin_cmd(const char *name) {
  for (int i = 0; builtins[i].name != NULL; i++) {
    if (strcmp(name, builtins[i].name) == 0) {
      return builtins[i].func;
    }
  }
  return NULL;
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

static int run_cmd(const char *cmd, char *const argv[]) {
  pid_t pid = fork();

  if (pid < 0) {
    perror("fork failed");
    return -1;
  }

  if (pid == 0) {
    execv(cmd, argv);

    int err = errno;
    perror(argv[0]);

    int exit_code = (err == ENOENT || err == ENOTDIR) ? 127 : 126;
    _exit(exit_code);
  }

  int status;
  if (waitpid(pid, &status, 0) < 0) {
    perror("waitpid");
    return -1;
  }

  if (WIFEXITED(status)) {
    return WEXITSTATUS(status);
  }
  if (WIFSIGNALED(status)) {
    return 128 + WTERMSIG(status);
  }
  return -1;
}

int evaluate_cmd(int argc, char *const argv[]) {
  const char *cmd_name = argv[0];
  builtin_func builtin_cmd = find_builtin_cmd(cmd_name);
  if (builtin_cmd != NULL) {
    return builtin_cmd(argc, argv);
  }

  const char *full_cmd = resolve_command(cmd_name);
  if (full_cmd != NULL) {
    run_cmd(full_cmd, argv);
    free((void *)full_cmd);
    return 0;
  }

  fprintf(stderr, "my_shell: command not found: %s\n", argv[0]);
  return -1;
}
