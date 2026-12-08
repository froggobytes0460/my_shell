#ifndef INCLUDE_EVALUATE_H
#define INCLUDE_EVALUATE_H 1

#include <stdbool.h>
#include <tokenize.h>

typedef int (*builtin_func)(int argc, char *const argv[]);

typedef struct {
  const char *name;
  builtin_func func;
} builtin_cmd_t;

extern const builtin_cmd_t builtins[];

int evaluate_cmd(int argc, char *const argv[]);

#endif // !INCLUDE_EVALUATE_H
