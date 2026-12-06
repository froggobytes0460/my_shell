CC := gcc
CPPFLAGS := -D_POSIX_C_SOURCE=200809L -Iinclude
CFLAGS := -Wall -Wextra -Werror -std=c11 -g
LDLIBS :=

VALGRIND := valgrind
VALGRIND_FLAGS := --leak-check=full \
                  --show-leak-kinds=all \
                  --track-origins=yes \
                  --track-fds=yes

TARGET := my_shell
SRC_DIR := src
BUILD_DIR := build

SRCS := $(wildcard $(SRC_DIR)/*.c)
INCS := $(wildcard include/*.h)
OBJS := $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(SRCS))
DEPS := $(OBJS:.o=.d)

.PHONY: all clean debug lint format valgrind

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

debug: CFLAGS += -O0 -fsanitize=address,undefined
debug: clean all

valgrind: CFLAGS += -O0
valgrind: clean all
	$(VALGRIND) $(VALGRIND_FLAGS) ./$(TARGET)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

format:
	clang-format -i $(SRCS) $(INCS)

lint:
	clang-tidy $(SRC_DIR)/*.c

-include $(DEPS)
