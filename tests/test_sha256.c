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

/*
 * The bytes 00 01 02 ... at each length where the padding changes shape:
 *
 *    55  the longest message whose padding fits in the same block
 *    56  the shortest that needs a second block
 *    63  one byte short of a block
 *    64  exactly one block: the padding is a block of its own
 *   119  the same edge as 55 and 56, after a full block
 *   120
 *   256  every byte value, to catch a signed char on the way in
 *
 * To check a digest: python3 -c 'import sys; sys.stdout.buffer.write(bytes(range(55)))' | sha256sum
 */
static void test_padding_edges(void) {
    static const struct { size_t len; const char *want; } v[] = {
        {55, "463eb28e72f82e0a96c0a4cc53690c571281131f672aa229e0d45ae59b598b59"},
        {56, "da2ae4d6b36748f2a318f23e7ab1dfdf45acdc9d049bd80e59de82a60895f562"},
        {63, "29af2686fd53374a36b0846694cc342177e428d1647515f078784d69cdb9e488"},
        {64, "fdeab9acf3710362bd2658cdc9a29e8f9c757fcf9811603a8c447cd1d9151108"},
        {119, "da18797ed7c3a777f0847f429724a2d8cd5138e6ed2895c3fa1a6d39d18f7ec6"},
        {120, "f52b23db1fbb6ded89ef42a23ce0c8922c45f25c50b568a93bf1c075420bbb7c"},
        {256, "40aff2e9d2d8922e47afd4648e6967497158785fbd1da870e7110266bf944880"},
    };
    uint8_t buf[256], out[SHA256_LEN];
    char what[32];

    for (size_t i = 0; i < sizeof v / sizeof v[0]; i++) {
        /* The message ends where buf ends, so ASan catches a read past it. */
        uint8_t *msg = buf + sizeof buf - v[i].len;

        for (size_t j = 0; j < v[i].len; j++) {
            msg[j] = (uint8_t)j;
        }
        talus_sha256(msg, v[i].len, out);
        snprintf(what, sizeof what, "%zu counting bytes", v[i].len);
        check_digest(what, out, v[i].want);
    }
}

/* NIST's long example (FIPS 180-2, B.3): 15625 blocks, and a bit length 3 bytes wide. */
static void test_one_million_a(void) {
    static uint8_t msg[1000000];
    uint8_t out[SHA256_LEN];

    memset(msg, 'a', sizeof msg);
    talus_sha256(msg, sizeof msg, out);
    check_digest("1000000 x 'a'", out,
                 "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
}

/* If NULL reached memcpy() the digest would still be right: only UBSan reports it. */
static void test_null_with_zero_length(void) {
    uint8_t out[SHA256_LEN];

    talus_sha256(NULL, 0, out);
    check_digest("NULL with length 0", out, EMPTY_DIGEST);
}

/* out at every offset inside data: same digest, and no other byte of data changes. */
static void test_out_may_overlap_data(void) {
    uint8_t msg[120], buf[sizeof msg], want[SHA256_LEN];

    for (size_t i = 0; i < sizeof msg; i++) {
        msg[i] = (uint8_t)i;
    }
    talus_sha256(msg, sizeof msg, want);

    for (size_t off = 0; off + SHA256_LEN <= sizeof buf; off++) {
        memcpy(buf, msg, sizeof buf);
        talus_sha256(buf, sizeof buf, buf + off);

        CHECK(memcmp(buf + off, want, SHA256_LEN) == 0, "out at data+%zu: wrong digest", off);
        for (size_t i = 0; i < sizeof buf; i++) {
            if (i < off || i >= off + SHA256_LEN) {
                CHECK(buf[i] == msg[i], "out at data+%zu: byte %zu of data changed", off, i);
            }
        }
    }
}

int main(void) {
    test_known_answers();
    test_padding_edges();
    test_one_million_a();
    test_null_with_zero_length();
    test_out_may_overlap_data();

    if (failures) {
        printf("test_sha256: %d failure(s)\n", failures);
        return 1;
    }
    puts("test_sha256: ok");
    return 0;
}
