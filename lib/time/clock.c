#define _GNU_SOURCE
#include "clock.h"

struct zane_time_clock {
	char unused;
};
zane_time_clock zane_time_wall = {0};

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

int64_t zane_time_now(const zane_time_clock *clock) {
	(void)clock;
	FILETIME t;
	GetSystemTimePreciseAsFileTime(&t);
	/* Windows counts steps of 100 ns from the start of 1601. */
	int64_t ticks = (int64_t)(((uint64_t)t.dwHighDateTime << 32) | t.dwLowDateTime);
	return (ticks - INT64_C(116444736000000000)) * 100;
}
#else
#include <time.h>

int64_t zane_time_now(const zane_time_clock *clock) {
	(void)clock;
	struct timespec t = {0};
	clock_gettime(CLOCK_REALTIME, &t);
	return (int64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}
#endif
