#include <stdbool.h>
#include <zane_ffi.h>

typedef struct zane_io_files zane_io_files;
typedef struct zane_io_file zane_io_file;
typedef struct zane_io_answer {
	int64_t code;
	int64_t value;
} zane_io_answer;

extern zane_io_files zane_io_disk;
extern zane_io_file zane_io_input;
extern zane_io_file zane_io_errors;

/* The codes are those of io.zn's `_error`, and 0 for success. */
zane_io_file *zane_io_open(zane_io_files *files, zane_bytes path, int32_t mode);
int32_t zane_io_open_code(const zane_io_files *files);
zane_io_answer zane_io_path_size(const zane_io_files *files, zane_bytes path);
zane_io_answer zane_io_path_modified(const zane_io_files *files, zane_bytes path);

/* Each reads the next piece and gives whether there was one. `piece` is then
   its bytes until the next call. After false, `code` tells a failure from the
   end. */
bool zane_io_next_line(zane_io_file *file);
bool zane_io_next_chunk(zane_io_file *file, int64_t size);
bool zane_io_rest(zane_io_file *file);
zane_bytes zane_io_piece(const zane_io_file *file);
int32_t zane_io_code(const zane_io_file *file);

int32_t zane_io_write(zane_io_file *file, zane_bytes data);
int32_t zane_io_flush(zane_io_file *file);
int32_t zane_io_seek(zane_io_file *file, int64_t offset);
zane_io_answer zane_io_offset(zane_io_file *file);
zane_io_answer zane_io_size(zane_io_file *file);
int32_t zane_io_close(zane_io_file *file);
void zane_io_free(zane_io_file *file);
