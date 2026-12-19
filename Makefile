# make | make test | make clean
CC     ?= gcc
CFLAGS := -std=c11 -D_GNU_SOURCE -Wall -Wextra -g -pthread -fsanitize=address,undefined -Isrc
LIB    := $(filter-out src/main.c,$(wildcard src/*.c))
HDR    := $(wildcard src/*.h tests/*.h)
.PHONY: all test clean
all: build/app
build/app: src/main.c $(LIB) $(HDR)
	@mkdir -p build
	$(CC) $(CFLAGS) src/main.c $(LIB) -o $@
build/tests: $(wildcard tests/*.c) $(LIB) $(HDR)
	@mkdir -p build
	$(CC) $(CFLAGS) $(wildcard tests/*.c) $(LIB) -o $@
test: build/tests
	./build/tests
clean:
	rm -rf build
