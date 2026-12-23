#include <zane_ffi.h>

typedef struct zane_process_system zane_process_system;
typedef struct zane_process_result zane_process_result;
extern zane_process_system zane_process_all;

/* Runs a program to its end. `words` holds the program and its arguments, each
   with a NUL byte after it. An empty `directory` is the caller's own. Null when
   there is no result, and then `code` tells why: 1 when it was not found and 2
   when it may not run, so it did not start, and 6 for another reason, after
   which it may have run. */
zane_process_result *zane_process_run(zane_process_system *all, zane_bytes words, zane_bytes input, zane_bytes directory);
int32_t zane_process_code(const zane_process_system *all);
int64_t zane_process_status(const zane_process_result *result);
zane_bytes zane_process_output(const zane_process_result *result);
zane_bytes zane_process_errors(const zane_process_result *result);
void zane_process_free(zane_process_result *result);
