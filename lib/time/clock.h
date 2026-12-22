#include <zane_ffi.h>

typedef struct zane_time_clock zane_time_clock;
extern zane_time_clock zane_time_wall;

/* Nanoseconds since the start of 1970 in UTC. */
int64_t zane_time_now(const zane_time_clock *clock);
