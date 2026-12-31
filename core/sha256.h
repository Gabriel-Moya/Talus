/* SHA-256 (FIPS 180-4), one shot. No allocation, no global state. */
#ifndef TALUS_SHA256_H
#define TALUS_SHA256_H

#include <stddef.h>
#include <stdint.h>

/* SHA-256 digest length in bytes (256 bits). */
#define SHA256_LEN 32

/*
 * Writes the SHA-256 digest of data[0..len] to out.
 *
 * - data may be NULL only when len is 0.
 * - out may overlap data: all input is read before out is written.
 * - if data is secret, so is the digest: the caller must wipe out.
 */
void talus_sha256(const uint8_t *data, size_t len, uint8_t out[SHA256_LEN]);

#endif
