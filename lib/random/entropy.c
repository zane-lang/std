#define _GNU_SOURCE
#define _DARWIN_C_SOURCE
#include "entropy.h"

#include <stdio.h>
#include <stdlib.h>

struct zane_random_source {
	char unused;
};
zane_random_source zane_random_system = {0};

/* Most bytes one request may ask of every system. */
enum { RANDOM_MOST = 256 };

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>

static int random_fill(uint8_t *to, size_t size) {
	return BCryptGenRandom(NULL, to, (ULONG)size, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0;
}
#else
#include <errno.h>
#include <sys/random.h>
#include <unistd.h>

static int random_fill(uint8_t *to, size_t size) {
	int failed;
	do failed = getentropy(to, size);
	while (failed && errno == EINTR);
	return !failed;
}
#endif

zane_bytes zane_random_bytes(zane_random_source *source, int64_t count) {
	(void)source;
	if (count <= 0) return (zane_bytes){0};
	uint8_t *out = zane_bytes_alloc((size_t)count);
	for (size_t at = 0; at < (size_t)count; at += RANDOM_MOST) {
		size_t left = (size_t)count - at;
		if (!random_fill(out + at, left < RANDOM_MOST ? left : RANDOM_MOST)) {
			/* A key made of anything else would be a silent hole. */
			fputs("random: the system gave no random bytes\n", stderr);
			abort();
		}
	}
	return (zane_bytes){out, (size_t)count};
}
