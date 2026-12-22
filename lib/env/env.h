#include <stdbool.h>
#include <zane_ffi.h>

typedef struct zane_env_place zane_env_place;
extern zane_env_place zane_env_here;

bool zane_env_has(const zane_env_place *env, zane_bytes name);
zane_bytes zane_env_get(const zane_env_place *env, zane_bytes name);
/* Every `NAME=value`, each with a NUL byte after it. */
zane_bytes zane_env_all(const zane_env_place *env);
/* The working directory, or no bytes when it has no path. */
zane_bytes zane_env_directory(const zane_env_place *env);
