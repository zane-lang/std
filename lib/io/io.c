/* Files over the system's own descriptors, with a buffer of our own: C's
   `FILE` reads ahead on terminals and pipes in ways that differ by system,
   and leaves line lengths and errors harder to report. */
#define _GNU_SOURCE
#define _DARWIN_C_SOURCE
#include "io.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

enum { ZIO_ROOM = 65536, ZIO_MOST = 1 << 30 };
enum {
	ZIO_NOT_FOUND = 1,
	ZIO_DENIED = 2,
	ZIO_EXISTS = 3,
	ZIO_WRONG_KIND = 4,
	ZIO_FAILED = 6,
};
enum { ZIO_READ, ZIO_CREATE, ZIO_APPEND, ZIO_EDIT };

struct zane_io_files {
	int32_t code;
};

struct zane_io_file {
	int fd;
	/* The standard streams are never closed, and errors go out at once. */
	bool standard, unbuffered;
	bool at_end;
	/* The failure of the last read, and that of a write, which stays,
	   except on the standard error. */
	int32_t code, write_code;
	/* The bytes read and not yet given out are data[start] up to data[end]. */
	uint8_t *data;
	size_t room, start, end;
	const uint8_t *piece;
	size_t piece_size;
	uint8_t *out;
	size_t pending;
};

zane_io_files zane_io_disk = {0};
zane_io_file zane_io_input = {.fd = 0, .standard = true};
zane_io_file zane_io_errors = {.fd = 2, .standard = true, .unbuffered = true};

static int32_t zio_code(int error) {
	switch (error) {
	case ENOENT: return ZIO_NOT_FOUND;
	case EACCES:
	case EPERM:
	case EROFS: return ZIO_DENIED;
	case EEXIST: return ZIO_EXISTS;
	case EISDIR:
	case ENOTDIR: return ZIO_WRONG_KIND;
	default: return ZIO_FAILED;
	}
}

#ifdef _WIN32
#include <io.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef wchar_t zio_char;

static zio_char *zio_path(zane_bytes path) {
	if (path.size == 0) return calloc(1, sizeof(wchar_t));
	if (path.size > INT32_MAX || memchr(path.data, 0, path.size)) return NULL;
	int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)path.data, (int)path.size, NULL, 0);
	if (n <= 0) return NULL;
	wchar_t *wide = calloc((size_t)n + 1, sizeof *wide);
	if (wide) MultiByteToWideChar(CP_UTF8, 0, (const char *)path.data, (int)path.size, wide, n);
	return wide;
}

static int zio_sys_open(const zio_char *path, int mode, int32_t *code) {
	static const int flags[] = {
		_O_RDONLY,
		_O_WRONLY | _O_CREAT | _O_TRUNC,
		_O_WRONLY | _O_CREAT | _O_APPEND,
		_O_RDWR,
	};
	int fd = _wopen(path, flags[mode] | _O_BINARY | _O_NOINHERIT, _S_IREAD | _S_IWRITE);
	if (fd < 0) {
		*code = zio_code(errno);
		DWORD kind = GetFileAttributesW(path);
		if (kind != INVALID_FILE_ATTRIBUTES && (kind & FILE_ATTRIBUTE_DIRECTORY)) *code = ZIO_WRONG_KIND;
	}
	return fd;
}

static int64_t zio_sys_read(int fd, void *to, size_t size) {
	/* The input starts in text mode, which would change line breaks. */
	if (fd == 0) _setmode(0, _O_BINARY);
	int n = _read(fd, to, (unsigned)size);
	/* A pipe whose writer has gone is at its end. */
	return n < 0 && errno == EPIPE ? 0 : n;
}
static int64_t zio_sys_write(int fd, const void *from, size_t size) {
	return _write(fd, from, (unsigned)size);
}
static int64_t zio_sys_seek(int fd, int64_t offset, int whence) { return _lseeki64(fd, offset, whence); }
static int zio_sys_close(int fd) { return _close(fd); }
static int64_t zio_sys_size(int fd) {
	struct _stat64 s;
	return _fstat64(fd, &s) == 0 ? s.st_size : -1;
}

static zane_io_answer zio_stat(zane_bytes path, bool modified) {
	zio_char *p = zio_path(path);
	if (!p) return (zane_io_answer){ZIO_FAILED, 0};
	WIN32_FILE_ATTRIBUTE_DATA d;
	BOOL found = GetFileAttributesExW(p, GetFileExInfoStandard, &d);
	DWORD error = found ? 0 : GetLastError();
	free(p);
	if (!found) {
		if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND) return (zane_io_answer){ZIO_NOT_FOUND, 0};
		return (zane_io_answer){error == ERROR_ACCESS_DENIED ? ZIO_DENIED : ZIO_FAILED, 0};
	}
	if (!modified) {
		if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) return (zane_io_answer){ZIO_WRONG_KIND, 0};
		return (zane_io_answer){0, (int64_t)(((uint64_t)d.nFileSizeHigh << 32) | d.nFileSizeLow)};
	}
	/* Windows counts steps of 100 ns from the start of 1601. */
	int64_t ticks = (int64_t)(((uint64_t)d.ftLastWriteTime.dwHighDateTime << 32) | d.ftLastWriteTime.dwLowDateTime);
	ticks -= INT64_C(116444736000000000);
	if (ticks > INT64_MAX / 100 || ticks < INT64_MIN / 100) return (zane_io_answer){ZIO_FAILED, 0};
	return (zane_io_answer){0, ticks * 100};
}
#else
#include <unistd.h>

typedef char zio_char;

static zio_char *zio_path(zane_bytes path) {
	if (memchr(path.size ? (const void *)path.data : "", 0, path.size)) return NULL;
	char *copy = malloc(path.size + 1);
	if (!copy) return NULL;
	if (path.size) memcpy(copy, path.data, path.size);
	copy[path.size] = 0;
	return copy;
}

static int zio_sys_open(const zio_char *path, int mode, int32_t *code) {
	static const int flags[] = {
		O_RDONLY,
		O_WRONLY | O_CREAT | O_TRUNC,
		O_WRONLY | O_CREAT | O_APPEND,
		O_RDWR,
	};
	int fd;
	do fd = open(path, flags[mode] | O_CLOEXEC, 0666);
	while (fd < 0 && errno == EINTR);
	if (fd < 0) {
		*code = zio_code(errno);
		return fd;
	}
	/* A directory opens for reading, and only a read would fail. */
	struct stat s;
	if (fstat(fd, &s) == 0 && S_ISDIR(s.st_mode)) {
		close(fd);
		*code = ZIO_WRONG_KIND;
		return -1;
	}
	return fd;
}

static int64_t zio_sys_read(int fd, void *to, size_t size) {
	ssize_t n;
	do n = read(fd, to, size);
	while (n < 0 && errno == EINTR);
	return n;
}
static int64_t zio_sys_write(int fd, const void *from, size_t size) {
	ssize_t n;
	do n = write(fd, from, size);
	while (n < 0 && errno == EINTR);
	return n;
}
static int64_t zio_sys_seek(int fd, int64_t offset, int whence) { return lseek(fd, (off_t)offset, whence); }
/* After EINTR the descriptor is closed on Linux and macOS alike. */
static int zio_sys_close(int fd) { return close(fd) == 0 || errno == EINTR ? 0 : -1; }
static int64_t zio_sys_size(int fd) {
	struct stat s;
	return fstat(fd, &s) == 0 ? (int64_t)s.st_size : -1;
}

static zane_io_answer zio_stat(zane_bytes path, bool modified) {
	zio_char *p = zio_path(path);
	if (!p) return (zane_io_answer){ZIO_FAILED, 0};
	struct stat s;
	int failed = stat(p, &s), error = errno;
	free(p);
	if (failed) return (zane_io_answer){zio_code(error), 0};
	if (!modified) {
		if (S_ISDIR(s.st_mode)) return (zane_io_answer){ZIO_WRONG_KIND, 0};
		return (zane_io_answer){0, (int64_t)s.st_size};
	}
#ifdef __APPLE__
	struct timespec t = s.st_mtimespec;
#else
	struct timespec t = s.st_mtim;
#endif
	/* Both parts take the same sign, so the product fits whenever the sum does. */
	int64_t seconds = t.tv_sec, rest = t.tv_nsec, total;
	if (seconds < 0) {
		seconds++;
		rest -= 1000000000;
	}
	if (__builtin_mul_overflow(seconds, INT64_C(1000000000), &total) || __builtin_add_overflow(total, rest, &total)) return (zane_io_answer){ZIO_FAILED, 0};
	return (zane_io_answer){0, total};
}
#endif

zane_io_file *zane_io_open(zane_io_files *files, zane_bytes path, int32_t mode) {
	files->code = ZIO_FAILED;
	zio_char *p = zio_path(path);
	if (!p) return NULL;
	int fd = zio_sys_open(p, mode, &files->code);
	free(p);
	if (fd < 0) return NULL;
	zane_io_file *file = calloc(1, sizeof *file);
	if (!file) {
		zio_sys_close(fd);
		return NULL;
	}
	file->fd = fd;
	return file;
}

int32_t zane_io_open_code(const zane_io_files *files) { return files->code; }

zane_io_answer zane_io_path_size(const zane_io_files *files, zane_bytes path) {
	(void)files;
	return zio_stat(path, false);
}
zane_io_answer zane_io_path_modified(const zane_io_files *files, zane_bytes path) {
	(void)files;
	return zio_stat(path, true);
}

/* Writes all of `size` bytes out. */
static int32_t zio_send(zane_io_file *file, const uint8_t *from, size_t size) {
	while (size > 0 && !file->write_code) {
		int64_t n = zio_sys_write(file->fd, from, size > ZIO_MOST ? ZIO_MOST : size);
		if (n <= 0) {
			file->write_code = n < 0 ? zio_code(errno) : ZIO_FAILED;
			break;
		}
		from += n;
		size -= (size_t)n;
	}
	return file->write_code;
}

int32_t zane_io_flush(zane_io_file *file) {
	if (file->fd < 0) return ZIO_FAILED;
	size_t n = file->pending;
	file->pending = 0;
	return zio_send(file, file->out, n);
}

/* Forgets the bytes read ahead and moves the system's offset back over them. */
static int32_t zio_drop(zane_io_file *file) {
	size_t ahead = file->end - file->start;
	/* A terminal cannot move back, and then keeps the bytes for the next read. */
	if (ahead > 0 && zio_sys_seek(file->fd, -(int64_t)ahead, SEEK_CUR) < 0) return zio_code(errno);
	file->start = file->end = 0;
	file->at_end = false;
	return 0;
}

int32_t zane_io_write(zane_io_file *file, zane_bytes data) {
	if (file->fd < 0) return ZIO_FAILED;
	/* Errors are shared by the whole program and hold nothing back, so one
	   failed write does not stop the next. */
	if (file->unbuffered) file->write_code = 0;
	int32_t code = zio_drop(file);
	if (code) return code;
	if (data.size == 0 || file->write_code) return file->write_code;
	if (!file->out && !file->unbuffered) file->out = malloc(ZIO_ROOM);
	if (file->out && data.size <= ZIO_ROOM - file->pending) {
		memcpy(file->out + file->pending, data.data, data.size);
		file->pending += data.size;
		return 0;
	}
	code = zane_io_flush(file);
	if (code) return code;
	if (file->out && data.size < ZIO_ROOM) {
		memcpy(file->out, data.data, data.size);
		file->pending = data.size;
		return 0;
	}
	return zio_send(file, data.data, data.size);
}

/* Reads more bytes after those held. Gives whether any came. */
static bool zio_fill(zane_io_file *file) {
	if (file->at_end || file->code) return false;
	if (file->start > 0) {
		memmove(file->data, file->data + file->start, file->end - file->start);
		file->end -= file->start;
		file->start = 0;
	}
	if (file->end == file->room) {
		size_t room = file->room ? file->room * 2 : ZIO_ROOM;
		uint8_t *data = room > file->room ? realloc(file->data, room) : NULL;
		if (!data) {
			file->code = ZIO_FAILED;
			return false;
		}
		file->data = data;
		file->room = room;
	}
	size_t want = file->room - file->end;
	int64_t n = zio_sys_read(file->fd, file->data + file->end, want > ZIO_MOST ? ZIO_MOST : want);
	if (n < 0) file->code = zio_code(errno);
	if (n == 0) file->at_end = true;
	if (n > 0) file->end += (size_t)n;
	return n > 0;
}

/* Starts a read: what was written goes out first, so it can be read back. */
static bool zio_begin(zane_io_file *file) {
	file->piece = NULL;
	file->piece_size = 0;
	file->code = file->fd < 0 ? ZIO_FAILED : 0;
	if (!file->code && file->pending > 0) file->code = zane_io_flush(file);
	return !file->code;
}

/* Gives out the next `size` held bytes, of which the last `less` are left out. */
static bool zio_give(zane_io_file *file, size_t size, size_t less) {
	file->piece = file->data + file->start;
	file->piece_size = size - less;
	file->start += size;
	return true;
}

bool zane_io_next_line(zane_io_file *file) {
	if (!zio_begin(file)) return false;
	size_t seen = 0;
	for (;;) {
		size_t held = file->end - file->start;
		uint8_t *from = held ? file->data + file->start : NULL;
		uint8_t *at = held > seen ? memchr(from + seen, '\n', held - seen) : NULL;
		if (at) {
			size_t size = (size_t)(at - from) + 1;
			return zio_give(file, size, size > 1 && at[-1] == '\r' ? 2 : 1);
		}
		seen = held;
		if (!zio_fill(file)) break;
	}
	if (file->code || seen == 0) {
		/* The next read of a terminal or a growing file may find more. */
		file->at_end = false;
		return false;
	}
	return zio_give(file, seen, 0);
}

static bool zio_chunk(zane_io_file *file, size_t size) {
	if (!zio_begin(file)) return false;
	while (file->end - file->start < size && zio_fill(file)) continue;
	size_t held = file->end - file->start;
	if (file->code || held == 0) {
		file->at_end = false;
		return false;
	}
	return zio_give(file, held < size ? held : size, 0);
}

bool zane_io_next_chunk(zane_io_file *file, int64_t size) { return size > 0 ? zio_chunk(file, (size_t)size) : zio_begin(file) && zio_give(file, 0, 0); }
bool zane_io_rest(zane_io_file *file) { return zio_chunk(file, SIZE_MAX); }

zane_bytes zane_io_piece(const zane_io_file *file) { return (zane_bytes){file->piece, file->piece_size}; }
int32_t zane_io_code(const zane_io_file *file) { return file->code; }

int32_t zane_io_seek(zane_io_file *file, int64_t offset) {
	int32_t code = zane_io_flush(file);
	if (code) return code;
	if (offset < 0 || zio_sys_seek(file->fd, offset, SEEK_SET) < 0) return ZIO_FAILED;
	file->start = file->end = 0;
	file->at_end = false;
	return 0;
}

zane_io_answer zane_io_offset(zane_io_file *file) {
	int32_t code = zane_io_flush(file);
	if (code) return (zane_io_answer){code, 0};
	int64_t at = zio_sys_seek(file->fd, 0, SEEK_CUR);
	if (at < 0) return (zane_io_answer){ZIO_FAILED, 0};
	return (zane_io_answer){0, at - (int64_t)(file->end - file->start)};
}

zane_io_answer zane_io_size(zane_io_file *file) {
	int32_t code = zane_io_flush(file);
	if (code) return (zane_io_answer){code, 0};
	int64_t size = zio_sys_size(file->fd);
	return size < 0 ? (zane_io_answer){ZIO_FAILED, 0} : (zane_io_answer){0, size};
}

int32_t zane_io_close(zane_io_file *file) {
	if (file->fd < 0) return 0;
	int32_t code = zane_io_flush(file);
	if (!file->standard && zio_sys_close(file->fd) != 0 && !code) code = zio_code(errno);
	file->fd = -1;
	file->start = file->end = 0;
	return code;
}

void zane_io_free(zane_io_file *file) {
	zane_io_close(file);
	free(file->data);
	free(file->out);
	free(file);
}
