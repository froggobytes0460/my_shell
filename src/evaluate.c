#include <errno.h>
#include <evaluate.h>
#include <limits.h>
#include <signal.h>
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

static int decode_wait_status(int status) {
  if (WIFEXITED(status)) {
    return WEXITSTATUS(status);
  }
  if (WIFSIGNALED(status)) {
    // Ctrl-C leaves the cursor after "^C"; move the next prompt down.
    if (WTERMSIG(status) == SIGINT) {
      printf("\n");
    }
    return 128 + WTERMSIG(status);
  }
  return -1;
}
// Retries waitpid when the shell's SIGINT handler interrupts it.
static pid_t wait_child(pid_t pid, int *status) {
  pid_t ret;
  do {
    ret = waitpid(pid, status, 0);
  } while (ret < 0 && errno == EINTR);
  return ret;
}
_Noreturn static void exec_stage(int argc, char *const argv[]) {
  signal(SIGINT, SIG_DFL);
  signal(SIGQUIT, SIG_DFL);
  if (strcmp(argv[0], "exit") == 0) {
    int code = 0;
    _exit(parse_exit(argc, argv, 0, &code) ? code : 1);
  }

  builtin_func builtin_cmd = find_builtin_cmd(argv[0]);
  if (builtin_cmd != NULL) {
    int ret = builtin_cmd(argc, argv);
    fflush(stdout);
    _exit(ret);
  }

  const char *full_cmd = resolve_command(argv[0]);
  if (full_cmd == NULL) {
    fprintf(stderr, "my_shell: command not found: %s\n", argv[0]);
    _exit(127);
  }
  execv(full_cmd, argv);

  int err = errno;
  perror(argv[0]);
  _exit((err == ENOENT || err == ENOTDIR) ? 127 : 126);
}

static void close_if_open(int file_desc) {
  if (file_desc != -1) {
    close(file_desc);
  }
}

static void run_stage_child(int in_fd, const int out_pipe[2], int argc,
                            char *const argv[]) {
  if (in_fd != -1) {
    dup2(in_fd, STDIN_FILENO);
    close(in_fd);
  }
  if (out_pipe[1] != -1) {
    dup2(out_pipe[1], STDOUT_FILENO);
    close(out_pipe[1]);
    close(out_pipe[0]);
  }
  exec_stage(argc, argv);
}

static int wait_pipeline(const pid_t pids[], size_t spawned, size_t n) {
  int last_status = -1;
  for (size_t i = 0; i < spawned; i++) {
    int status;
    if (wait_child(pids[i], &status) < 0) {
      perror("my_shell: waitpid");
    } else if (i == n - 1) {
      last_status = decode_wait_status(status);
    }
  }
  return last_status;
}

int run_pipeline(size_t n, const int argcs[], char **const stages[]) {
  pid_t pids[n];
  size_t spawned = 0;
  int prev_rd = -1;

  fflush(stdout); // Avoid children re-emitting the parent's buffered output

  for (size_t i = 0; i < n; i++) {
    int pipe_fd[2] = {-1, -1};
    if (i + 1 < n && pipe(pipe_fd) < 0) {
      perror("my_shell: pipe");
      break;
    }

    pid_t pid = fork();
    if (pid < 0) {
      perror("my_shell: fork");
      close_if_open(pipe_fd[0]);
      close_if_open(pipe_fd[1]);
      break;
    }
    if (pid == 0) {
      run_stage_child(prev_rd, pipe_fd, argcs[i], stages[i]);
    }

    pids[spawned++] = pid;
    close_if_open(prev_rd);
    close_if_open(pipe_fd[1]);
    prev_rd = pipe_fd[0];
  }
  close_if_open(prev_rd);

  return wait_pipeline(pids, spawned, n);
}

static int run_cmd(int argc, char *const argv[]) {
  fflush(stdout); // Avoid the child re-emitting the parent's buffered output

  pid_t pid = fork();
  if (pid < 0) {
    perror("my_shell: fork");
    return -1;
  }
  if (pid == 0) {
    exec_stage(argc, argv);
  }

  int status;
  if (wait_child(pid, &status) < 0) {
    perror("my_shell: waitpid");
    return -1;
  }
  return decode_wait_status(status);
}

int evaluate_cmd(int argc, char *const argv[]) {
  // Builtins run in the shell process so they can change its state (e.g. cd).
  builtin_func builtin_cmd = find_builtin_cmd(argv[0]);
  if (builtin_cmd != NULL) {
    return builtin_cmd(argc, argv);
  }
  return run_cmd(argc, argv);
}
