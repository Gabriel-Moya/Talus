/*
 * Dead-store-elimination test: does the wipe survive the optimizer?
 *
 * Each victim_*() runs on a stack that WE own (makecontext), puts a secret in
 * a local buffer, wipes it (or not) and returns. We then scan that memory.
 * Reading it is well defined, unlike peeking at a dead frame of our own stack.
 *
 * wipe.c is #included on purpose: the optimizer must see the function body,
 * which is the worst case (same as LTO). Linked as a separate object, even a
 * broken secure_zero() would pass.
 *
 * Why not sigaltstack(): the kernel saves the CPU registers on that stack, and
 * leftovers of the secret in a register show up as false positives.
 *
 * Build with the optimizer on (without it nothing is eliminated and passing
 * proves nothing) and WITHOUT sanitizers. Host only (Linux/glibc).
 */
#define _DEFAULT_SOURCE
#include "../core/wipe.c"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ucontext.h>

#define SECRET_LEN 32
#define CHUNK      8
#define STACK_LEN  (64 * 1024)

static uint8_t *stack;
static uint8_t secret[SECRET_LEN]; /* reference copy, outside the scanned stack */

/* Forces the compiler to really materialize the buffer in memory. */
static void use(const void *p) {
    __asm__ volatile("" : : "r"(p) : "memory");
}

static void victim_no_wipe(void) {
    uint8_t buf[SECRET_LEN];
    for (size_t i = 0; i < sizeof buf; i++) buf[i] = secret[i];
    use(buf);
}

static void victim_memset(void) {
    uint8_t buf[SECRET_LEN];
    for (size_t i = 0; i < sizeof buf; i++) buf[i] = secret[i];
    use(buf);
    memset(buf, 0, sizeof buf); /* dead store: the compiler may drop it */
}

/* flatten: forces secure_zero() to be inlined here. Without it GCC at -O1 and
   -Os leaves a real call, and behind a call even a plain memset survives. */
__attribute__((flatten))
static void victim_secure_zero(void) {
    uint8_t buf[SECRET_LEN];
    for (size_t i = 0; i < sizeof buf; i++) buf[i] = secret[i];
    use(buf);
    secure_zero(buf, sizeof buf);
}

/* Runs victim on our stack; is any CHUNK-byte run of the secret still there? */
static int secret_survives(void (*victim)(void)) {
    static ucontext_t here, there;

    memset(stack, 0, STACK_LEN);
    if (getcontext(&there) != 0) { perror("getcontext"); exit(2); }
    there.uc_stack.ss_sp = stack;
    there.uc_stack.ss_size = STACK_LEN;
    there.uc_link = &here;
    makecontext(&there, victim, 0);
    if (swapcontext(&here, &there) != 0) { perror("swapcontext"); exit(2); }

    for (size_t i = 0; i + CHUNK <= STACK_LEN; i++)
        for (size_t j = 0; j + CHUNK <= SECRET_LEN; j++)
            if (memcmp(stack + i, secret + j, CHUNK) == 0) return 1;
    return 0;
}

int main(void) {
    int failed = 0;

    stack = malloc(STACK_LEN);
    if (!stack) { perror("malloc"); return 2; }
    for (size_t i = 0; i < SECRET_LEN; i++) secret[i] = (uint8_t)(0xC1 + 7 * i);

    /* Control: if the scan cannot find an unwiped secret, it proves nothing. */
    if (!secret_survives(victim_no_wipe)) {
        puts("FAIL: control did not find the secret, the test is blind");
        failed = 1;
    }

    /* Control: if the optimizer keeps a plain memset, there is no dead-store
       elimination for secure_zero() to survive, and passing proves nothing. */
    const int memset_removed = secret_survives(victim_memset);
    printf("info: plain memset was %s\n",
           memset_removed ? "REMOVED by the optimizer" : "kept");
#ifdef __OPTIMIZE__
    if (!memset_removed) {
        puts("FAIL: plain memset was kept, the test is not sensitive");
        failed = 1;
    }
#endif

    if (secret_survives(victim_secure_zero)) {
        puts("FAIL: secret still in memory after secure_zero()");
        failed = 1;
    }

    free(stack);
    puts(failed ? "test_wipe_dse: FAILED" : "test_wipe_dse: ok");
    return failed;
}
