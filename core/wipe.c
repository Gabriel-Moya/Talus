#include "wipe.h"

#include <stdint.h>

void secure_zero(void *p, size_t n) {
    volatile uint8_t *v = p;
    while (n--) *v++ = 0;
}
