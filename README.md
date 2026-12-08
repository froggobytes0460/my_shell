# My Custom Shell

Building a custom shell from scratch in C as a learning exercise.

## Features

- Reads input from prompt and exits on Ctrl-D
- Tokenizes input in single and double quotes based on POSIX escape rules.
- Handles Ctrl-C and Ctrl-\
- Pipes
- Finds external commands
- Builtin `cd`, `pwd` and `exit`

## How to Build

```sh
make                     # builds ./my_shell
./my_shell
make debug               # ASan + UBSan build
make valgrind            # leak and fd check
make lint && make format # clang tidy and format runners
```

## Requirements
- C11 compiler (GCC)
- POSIX system
- Valgrind (Optional)
- Clang tidy/format (Optional)
