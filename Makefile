# lpstring: build the library, examples and tests.
#
#   make            build the library and examples
#   make test       build and run the unit tests
#   make sanitize   run the tests under AddressSanitizer and UBSan
#   make valgrind   run the tests and demo under Valgrind (leak check)
#   make examples   build the example programs
#   make clean      remove build output

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror -O2 -g
CPPFLAGS = -Iinclude
SANFLAGS = -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all

BUILD    = build
LIB      = $(BUILD)/liblpstring.a
OBJ      = $(BUILD)/lpstring.o
EXAMPLES = $(BUILD)/demo $(BUILD)/bytedump $(BUILD)/revfile
TEST     = $(BUILD)/test_lpstring

.PHONY: all examples test sanitize valgrind check-revfile clean

all: $(LIB) examples

$(BUILD):
	mkdir -p $(BUILD)

$(OBJ): src/lpstring.c include/lpstring.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(LIB): $(OBJ)
	ar rcs $@ $^

examples: $(EXAMPLES)

$(BUILD)/%: examples/%.c $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) -o $@

$(TEST): tests/test_lpstring.c $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) -o $@

test: $(TEST) check-revfile
	./$(TEST)

# End-to-end check of the revfile example against known output.
check-revfile: $(BUILD)/revfile
	printf 'I love C!\n' > $(BUILD)/in.txt
	./$(BUILD)/revfile $(BUILD)/in.txt $(BUILD)/out.txt
	printf '!C evol I\n' | cmp - $(BUILD)/out.txt
	@echo "revfile: ok"

sanitize: | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SANFLAGS) src/lpstring.c tests/test_lpstring.c -o $(BUILD)/test_sanitized
	./$(BUILD)/test_sanitized
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SANFLAGS) src/lpstring.c examples/demo.c -o $(BUILD)/demo_sanitized
	./$(BUILD)/demo_sanitized > /dev/null

valgrind: $(TEST) $(BUILD)/demo
	valgrind --leak-check=full --error-exitcode=1 ./$(TEST)
	valgrind --leak-check=full --error-exitcode=1 ./$(BUILD)/demo > /dev/null

clean:
	rm -rf $(BUILD)
