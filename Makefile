CC     ?= cc
WARN   := -std=c11 -Wall -Wextra -Werror
BUILD  := build

.PHONY: test clean
test: $(BUILD)/test_wipe
	$(BUILD)/test_wipe

# Functional: sanitizers on, catches out-of-bounds writes and UB.
# no-sanitize-recover: by default UBSan only prints a warning and the test passes.
$(BUILD)/test_wipe: tests/test_wipe.c core/wipe.c core/wipe.h | $(BUILD)
	$(CC) $(WARN) -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -Icore tests/test_wipe.c core/wipe.c -o $@

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD)
