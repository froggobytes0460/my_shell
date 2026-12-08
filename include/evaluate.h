#ifndef INCLUDE_EVALUATE_H
#define INCLUDE_EVALUATE_H 1

#include <stdbool.h>
#include <stddef.h>
#include <tokenize.h>

typedef int (*builtin_func)(int argc, char *const argv[]);

typedef struct {
  const char *name;
  builtin_func func;
} builtin_cmd_t;

extern const builtin_cmd_t builtins[];

// Parses `exit [n]`. On success stores the status in *out and returns true;
// `last` is used when no argument is given. Returns false (shell must not
// exit) on too many arguments.
bool parse_exit(int argc, char *const argv[], int last, int *out);

int evaluate_cmd(int argc, char *const argv[]);

// Runs n commands connected by pipes. stages[i] is a NULL-terminated argv
// with argcs[i] entries. Returns the exit status of the last stage.
int run_pipeline(size_t n, const int argcs[], char **const stages[]);

#endif // !INCLUDE_EVALUATE_H
