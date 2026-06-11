# CL/C build system. Targets: all (debug+ASAN), release, test, repl, clean.

CC          ?= clang
CFLAGS_BASE := -std=c99 -Wall -Wextra -Wpedantic -Isrc
DEBUG_FLAGS := -g -O0 -fsanitize=address,undefined
REL_FLAGS   := -O2 -DNDEBUG

BUILD    := build
SRCS     := $(shell find src -name '*.c' | sort)
LIB_SRCS := $(filter-out src/main.c,$(SRCS))
OBJS     := $(patsubst src/%.c,$(BUILD)/obj/%.o,$(SRCS))
LIB_OBJS := $(patsubst src/%.c,$(BUILD)/obj/%.o,$(LIB_SRCS))
DEPS     := $(OBJS:.o=.d)

TEST_SRCS := $(wildcard tests/unit/*.c)
TEST_BINS := $(patsubst tests/unit/%.c,$(BUILD)/tests/%,$(TEST_SRCS))

.PHONY: all release test repl clean

all: cl

cl: $(OBJS)
	$(CC) $(CFLAGS_BASE) $(DEBUG_FLAGS) -o $@ $(OBJS)

$(BUILD)/obj/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS_BASE) $(DEBUG_FLAGS) -MMD -MP -c -o $@ $<

release:
	$(CC) $(CFLAGS_BASE) $(REL_FLAGS) -o cl $(SRCS)

$(BUILD)/tests/%: tests/unit/%.c $(LIB_OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS_BASE) $(DEBUG_FLAGS) -o $@ $< $(LIB_OBJS)

test: $(TEST_BINS)
	@status=0; \
	for t in $(TEST_BINS); do \
	  echo "── $$t"; \
	  $$t || status=1; \
	done; \
	if [ -z "$(TEST_BINS)" ]; then echo "(no unit tests yet)"; fi; \
	exit $$status

repl: cl
	./cl

clean:
	rm -rf $(BUILD) cl

-include $(DEPS)
