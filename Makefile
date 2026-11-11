TEST_CC ?= clang
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Werror
OPT    := -O2
SAN    := -g -fsanitize=address,undefined -fno-sanitize-recover=all
BUILD  := build

SRCS      := $(filter-out src/main.c,$(wildcard src/*.c))
HDRS      := $(wildcard src/*.h tests/*.h)
SUPPORT   := $(filter-out tests/test_%.c,$(wildcard tests/*.c))
TESTS     := $(if $(T),tests/test_$(T).c,$(wildcard tests/test_*.c))
TEST_BINS := $(patsubst tests/%.c,$(BUILD)/%,$(TESTS))

.PHONY: all test clean

all: $(if $(wildcard src/main.c),$(BUILD)/epsilon)

$(BUILD):
	mkdir -p $@

$(BUILD)/epsilon: src/main.c $(SRCS) $(HDRS) | $(BUILD)
	$(CC) $(CFLAGS) $(OPT) -o $@ src/main.c $(SRCS)

$(BUILD)/test_%: tests/test_%.c $(SRCS) $(SUPPORT) $(HDRS) | $(BUILD)
	$(TEST_CC) $(CFLAGS) $(SAN) -Isrc -Itests -o $@ $< $(SRCS) $(SUPPORT)

test: $(TEST_BINS)
	@fail=0; for t in $(TEST_BINS); do echo "== $$t"; ./$$t || fail=1; done; exit $$fail

clean:
	rm -rf $(BUILD)
