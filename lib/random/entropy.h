#include <zane_ffi.h>

typedef struct zane_random_source zane_random_source;
extern zane_random_source zane_random_system;

/* `count` bytes from the system's secure generator. */
zane_bytes zane_random_bytes(zane_random_source *source, int64_t count);
