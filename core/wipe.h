#ifndef TALUS_WIPE_H
#define TALUS_WIPE_H

#include <stddef.h>

/* Zeroes n bytes at p with writes the compiler must keep. */
void secure_zero(void *p, size_t n);

#endif
