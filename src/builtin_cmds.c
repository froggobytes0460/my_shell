#include <errno.h>
#include <evaluate.h>
#include <limits.h>
#include <linux/limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int builtin_pwd(int argc, char *const argv[]) {
  (void)argv;
  if (argc > 1) {
    fprintf(stderr, "my_shell: pwd: too many arguments\n");
    return 1;
  }

  char curr_path[PATH_MAX];
  if (getcwd(curr_path, sizeof(curr_path)) != NULL) {
    printf("%s\n", curr_path);
  } else {
    perror("my_shell: pwd");
    return 1;
  }
  return 0;
}

static int builtin_cd(int argc, char *const argv[]) {
  if (argc > 2) {
    fprintf(stderr, "my_shell: cd: too many arguments\n");
    return 1;
  }
  const char *target = NULL;
  bool print_dir = false;

  if (argc == 1 || strcmp(argv[1], "--") == 0) {
    target = getenv("HOME");
    if (!target || *target == '\0') {
      fprintf(stderr, "my_shell: cd: HOME not set\n");
      return 1;
    }
  } else if (strcmp(argv[1], "-") == 0) {
    target = getenv("OLDPWD");
    if (!target || *target == '\0') {
      fprintf(stderr, "my_shell: cd: OLDPWD not set\n");
      return 1;
    }
    print_dir = true;
  } else {
    target = argv[1];
  }

  char old_pwd[PATH_MAX];
  if (getcwd(old_pwd, sizeof(old_pwd)) == NULL) {
    const char *env_pwd = getenv("PWD");
    if (env_pwd) {
      strncpy(old_pwd, env_pwd, sizeof(old_pwd) - 1);
      old_pwd[sizeof(old_pwd) - 1] = '\0';
    } else {
      old_pwd[0] = '\0';
    }
  }

  if (chdir(target) != 0) {
    fprintf(stderr, "my_shell: cd: %s: ", target);
    perror(NULL);
    return 1;
  }

  char new_pwd[PATH_MAX];
  if (getcwd(new_pwd, sizeof(new_pwd)) != NULL) {
    if (old_pwd[0] != '\0') {
      setenv("OLDPWD", old_pwd, true);
    }
    setenv("PWD", new_pwd, true);
    if (print_dir) {
      printf("%s\n", new_pwd);
    }
  } else {
    perror("my_shell: cd: getcwd");
  }
  return 0;
}

bool parse_exit(int argc, char *const argv[], int last, int *out) {
  if (argc == 1) {
    *out = last;
    return true;
  }
  char *end;
  errno = 0;
  long num = strtol(argv[1], &end, 10);
  if (errno || *end || end == argv[1]) {
    fprintf(stderr, "my_shell: exit: %s: numeric argument required\n", argv[1]);
    *out = 2;
    return true;
  }
  if (argc > 2) {
    fprintf(stderr, "my_shell: exit: too many arguments\n");
    return false;
  }
  *out = (int)((unsigned long)num & 0xFFUL);
  return true;
}

const builtin_cmd_t builtins[] = {
    {"pwd", builtin_pwd},
    {"cd", builtin_cd},
    {NULL, NULL},
};
