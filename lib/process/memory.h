#include <zane_ffi.h>

typedef struct zane_process_memory zane_process_memory;
extern zane_process_memory zane_process_own_memory;

/* The bytes of the program that are in RAM, or 0 when the system does not
   tell. */
int64_t zane_process_memory_used(const zane_process_memory *memory);
