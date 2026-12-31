CC     ?= cc
WARN   := -std=c11 -Wall -Wextra -Werror
OPTS   ?= O1 O2 O3 Os
BUILD  := build
DSE    := $(addprefix $(BUILD)/test_wipe_dse-,$(OPTS))

.PHONY: test clean
test: $(BUILD)/test_wipe $(BUILD)/test_sha256 $(DSE)
	$(BUILD)/test_wipe
	$(BUILD)/test_sha256
	@for t in $(DSE); do echo $$t; $$t || exit 1; done

# Functional: sanitizers on, catches out-of-bounds writes and UB.
# no-sanitize-recover: by default UBSan only prints a warning and the test passes.
$(BUILD)/test_wipe: tests/test_wipe.c core/wipe.c core/wipe.h | $(BUILD)
	$(CC) $(WARN) -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -Icore tests/test_wipe.c core/wipe.c -o $@

# Same flags as test_wipe: here they catch a read past the message or a write past the digest.
$(BUILD)/test_sha256: tests/test_sha256.c core/sha256.c core/sha256.h core/wipe.c core/wipe.h | $(BUILD)
	$(CC) $(WARN) -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -Icore tests/test_sha256.c core/sha256.c core/wipe.c -o $@

# DSE: optimizer on, sanitizers off (they would change what is being tested).
# One binary per level in OPTS: the result only holds for the flags it was built with.
$(BUILD)/test_wipe_dse-%: tests/test_wipe_dse.c core/wipe.c core/wipe.h | $(BUILD)
	$(CC) $(WARN) -$* -Icore tests/test_wipe_dse.c -o $@

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD)
