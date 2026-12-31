/* Functional tests: does talus_sha256() give the published digests, whatever the padding? */
#include "../core/sha256.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define EMPTY_DIGEST "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"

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

/* Compares as hex text, so a failure prints a line to put next to sha256sum's. */
static void check_digest(const char *what, const uint8_t got[SHA256_LEN], const char *want) {
    static const char digits[] = "0123456789abcdef";
    char hex[2 * SHA256_LEN + 1];

    for (size_t i = 0; i < SHA256_LEN; i++) {
        hex[2 * i] = digits[got[i] >> 4];
        hex[2 * i + 1] = digits[got[i] & 0x0f];
    }
    hex[2 * SHA256_LEN] = '\0';
    CHECK(strcmp(hex, want) == 0, "%s:\n  got  %s\n  want %s", what, hex, want);
}

static void test_known_answers(void) {
    static const struct { const char *msg, *want; } v[] = {
        {"", EMPTY_DIGEST},
        /* NIST's one-block and two-block examples (FIPS 180-2, B.1 and B.2). */
        {"abc",
         "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"},
        {"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
         "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"},
        /* SPEC.md A.1 and A.4: the two lengths the derivation hashes, 50 and 99 rolls. */
        {"11111111111111111111111111111111111111111111111111",
         "3dac51a65ec9fcfc409a1b5f1defe92ba723843118ea511971ab46b36859495f"},
        {"65515223131652132161133154444123616466443112153441"
         "5633526456254462245546236542364246312613322234612",
         "51531761ec7a738946e0b9f46bb11320a695495430e345c14f01ad8b3b898a6d"},
    };
    uint8_t out[SHA256_LEN];

    for (size_t i = 0; i < sizeof v / sizeof v[0]; i++) {
        talus_sha256((const uint8_t *)v[i].msg, strlen(v[i].msg), out);
        check_digest(v[i].msg, out, v[i].want);
    }
}

int main(void) {
    test_known_answers();

    if (failures) {
        printf("test_sha256: %d failure(s)\n", failures);
        return 1;
    }
    puts("test_sha256: ok");
    return 0;
}
