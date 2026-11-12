TEST_CC ?= clang
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Werror
OPT    := -O2
SAN    := -g -fsanitize=address,undefined -fno-sanitize-recover=all
BUILD  := build
DEFS   := -DEPSILON_LIBDIR='"$(abspath lib)"'

SRCS      := $(filter-out src/main.c,$(wildcard src/*.c))
HDRS      := $(wildcard src/*.h tests/*.h)
SUPPORT   := $(filter-out tests/test_%.c,$(wildcard tests/*.c))
TESTS     := $(if $(T),tests/test_$(T).c,$(wildcard tests/test_*.c))
TEST_BINS := $(patsubst tests/%.c,$(BUILD)/%,$(TESTS))

.PHONY: all test lint clean

all: $(if $(wildcard src/main.c),$(BUILD)/epsilon)

$(BUILD):
	mkdir -p $@

$(BUILD)/epsilon: src/main.c $(SRCS) $(HDRS) | $(BUILD)
	$(CC) $(CFLAGS) $(DEFS) $(OPT) -o $@ src/main.c $(SRCS)

$(BUILD)/test_%: tests/test_%.c $(SRCS) $(SUPPORT) $(HDRS) | $(BUILD)
	$(TEST_CC) $(CFLAGS) $(DEFS) $(SAN) -Isrc -Itests -o $@ $< $(SRCS) $(SUPPORT)

# The corpus and CLI tests run against the normal build of build/epsilon, and only when T is unset.
test: $(TEST_BINS) $(if $(T),,$(BUILD)/epsilon)
	@fail=0; for t in $(TEST_BINS); do echo "== $$t"; ./$$t || fail=1; done; \
	$(if $(T),,echo "== corpus"; sh tests/run_corpus.sh $(BUILD)/epsilon || fail=1; \
	  echo "== cli"; sh tests/test_cli.sh $(BUILD)/epsilon || fail=1;) exit $$fail

# Static analysis; fails on any finding not suppressed in .cppcheck-suppressions or .clang-tidy.
lint:
	cppcheck --std=c11 --enable=all --inconclusive --check-level=exhaustive --quiet --error-exitcode=1 \
	  --suppressions-list=.cppcheck-suppressions --inline-suppr -Isrc -Itests src tests
	clang-tidy --quiet src/*.c -- -std=c11 -Isrc

clean:
	rm -rf $(BUILD)
