/* Functional tests: does secure_zero() clear exactly the bytes it was given? */
#include "../core/wipe.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define FILL    0xA5
#define GUARD   16
#define MAX_OFF 8
#define MAX_LEN 130

static int failures;

#define CHECK(cond, ...)                                  \
    do {                                                  \
        if (!(cond)) {                                    \
            failures++;                                   \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);   \
            printf(__VA_ARGS__);                          \
            printf("\n");                                 \
        }                                                 \
    } while (0)

/* Every length x every alignment, with guard bytes on both sides. */
static void test_clears_exactly_n_bytes(void) {
    uint8_t buf[GUARD + MAX_OFF + MAX_LEN + GUARD];

    for (size_t off = 0; off < MAX_OFF; off++) {
        for (size_t len = 0; len <= MAX_LEN; len++) {
            const size_t begin = GUARD + off;
            const size_t end = begin + len;

            memset(buf, FILL, sizeof buf);
            secure_zero(buf + begin, len);

            for (size_t i = 0; i < sizeof buf; i++) {
                const uint8_t want = (i >= begin && i < end) ? 0 : FILL;
                CHECK(buf[i] == want, "off=%zu len=%zu byte %zu: got %02x, want %02x",
                      off, len, i, buf[i], want);
            }
        }
    }
}

static void test_null_with_zero_length_is_a_noop(void) {
    secure_zero(NULL, 0); /* passes if it does not crash */
}

/* Catches a length truncated to uint8_t or uint16_t. */
static void test_clears_more_than_64k(void) {
    static uint8_t big[70000];
    size_t dirty = 0;

    memset(big, FILL, sizeof big);
    secure_zero(big, sizeof big);

    for (size_t i = 0; i < sizeof big; i++) dirty += big[i] != 0;
    CHECK(dirty == 0, "%zu of %zu bytes not cleared", dirty, sizeof big);
}

/* The way it is used in practice: a whole struct, padding included. */
static void test_clears_struct_including_padding(void) {
    struct { uint8_t count; uint32_t state[8]; uint8_t rolls[99]; } s;
    const uint8_t *raw = (const uint8_t *)&s;

    memset(&s, FILL, sizeof s);
    secure_zero(&s, sizeof s);

    for (size_t i = 0; i < sizeof s; i++)
        CHECK(raw[i] == 0, "struct byte %zu: got %02x", i, raw[i]);
}

int main(void) {
    test_clears_exactly_n_bytes();
    test_null_with_zero_length_is_a_noop();
    test_clears_more_than_64k();
    test_clears_struct_including_padding();

    if (failures) {
        printf("test_wipe: %d failure(s)\n", failures);
        return 1;
    }
    puts("test_wipe: ok");
    return 0;
}
