#define _GNU_SOURCE
#include "env.h"

#include <stdlib.h>
#include <string.h>

struct zane_env_place {
	char unused;
};
zane_env_place zane_env_here = {0};

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/* `n` UTF-16 units as the bytes of a result. */
static zane_bytes env_text(const wchar_t *wide, size_t n) {
	int size = n > 0 && n <= INT32_MAX ? WideCharToMultiByte(CP_UTF8, 0, wide, (int)n, NULL, 0, NULL, NULL) : 0;
	if (size <= 0) return (zane_bytes){0};
	uint8_t *out = zane_bytes_alloc((size_t)size);
	WideCharToMultiByte(CP_UTF8, 0, wide, (int)n, (char *)out, size, NULL, NULL);
	return (zane_bytes){out, (size_t)size};
}

/* The variable's value in memory of its own, or NULL when it is not set. */
static wchar_t *env_find(zane_bytes name, size_t *length) {
	if (name.size == 0 || name.size > 3 * 32767 || memchr(name.data, 0, name.size) || memchr(name.data, '=', name.size)) return NULL;
	int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)name.data, (int)name.size, NULL, 0);
	if (n > 32767) return NULL;
	wchar_t *key = n > 0 ? calloc((size_t)n + 1, sizeof *key) : NULL;
	/* No variable is longer than this. */
	wchar_t *value = calloc(32768, sizeof *value);
	DWORD size = 0;
	bool found = false;
	if (key && value) {
		MultiByteToWideChar(CP_UTF8, 0, (const char *)name.data, (int)name.size, key, n);
		SetLastError(0);
		size = GetEnvironmentVariableW(key, value, 32768);
		found = size > 0 || GetLastError() == 0;
	}
	free(key);
	if (!found) {
		free(value);
		return NULL;
	}
	*length = size;
	return value;
}

bool zane_env_has(const zane_env_place *env, zane_bytes name) {
	(void)env;
	size_t length;
	wchar_t *value = env_find(name, &length);
	free(value);
	return value != NULL;
}

zane_bytes zane_env_get(const zane_env_place *env, zane_bytes name) {
	(void)env;
	size_t length = 0;
	wchar_t *value = env_find(name, &length);
	zane_bytes out = env_text(value, length);
	free(value);
	return out;
}

zane_bytes zane_env_all(const zane_env_place *env) {
	(void)env;
	wchar_t *all = GetEnvironmentStringsW();
	if (!all) return (zane_bytes){0};
	size_t n = 0;
	while (all[n]) n += wcslen(all + n) + 1;
	zane_bytes out = env_text(all, n);
	FreeEnvironmentStringsW(all);
	return out;
}

zane_bytes zane_env_directory(const zane_env_place *env) {
	(void)env;
	DWORD room = GetCurrentDirectoryW(0, NULL);
	wchar_t *path = room ? calloc(room, sizeof *path) : NULL;
	DWORD n = path ? GetCurrentDirectoryW(room, path) : 0;
	zane_bytes out = {0};
	if (n > 0 && n < room) {
		for (DWORD i = 0; i < n; i++)
			if (path[i] == L'\\') path[i] = L'/';
		out = env_text(path, n);
	}
	free(path);
	return out;
}
#else
#include <errno.h>
#include <unistd.h>

#ifdef __APPLE__
/* A dynamic library on macOS cannot name `environ`. */
#include <crt_externs.h>
#define ENV_ALL (*_NSGetEnviron())
#else
extern char **environ;
#define ENV_ALL environ
#endif

static zane_bytes env_text(const char *text, size_t size) {
	if (size == 0) return (zane_bytes){0};
	uint8_t *out = zane_bytes_alloc(size);
	memcpy(out, text, size);
	return (zane_bytes){out, size};
}

static const char *env_find(zane_bytes name) {
	if (name.size == 0 || memchr(name.data, '=', name.size)) return NULL;
	for (char **e = ENV_ALL; e && *e; e++)
		if (strncmp(*e, (const char *)name.data, name.size) == 0 && (*e)[name.size] == '=') return *e + name.size + 1;
	return NULL;
}

bool zane_env_has(const zane_env_place *env, zane_bytes name) {
	(void)env;
	return env_find(name) != NULL;
}

zane_bytes zane_env_get(const zane_env_place *env, zane_bytes name) {
	(void)env;
	const char *value = env_find(name);
	return value ? env_text(value, strlen(value)) : (zane_bytes){0};
}

zane_bytes zane_env_all(const zane_env_place *env) {
	(void)env;
	size_t size = 0;
	for (char **e = ENV_ALL; e && *e; e++) size += strlen(*e) + 1;
	if (size == 0) return (zane_bytes){0};
	uint8_t *out = zane_bytes_alloc(size), *at = out;
	for (char **e = ENV_ALL; e && *e; e++) {
		size_t n = strlen(*e) + 1;
		memcpy(at, *e, n);
		at += n;
	}
	return (zane_bytes){out, size};
}

zane_bytes zane_env_directory(const zane_env_place *env) {
	(void)env;
	for (size_t room = 4096; room <= 1 << 20; room *= 2) {
		char *path = malloc(room);
		if (!path) break;
		if (getcwd(path, room)) {
			zane_bytes out = env_text(path, strlen(path));
			free(path);
			return out;
		}
		int error = errno;
		free(path);
		if (error != ERANGE) break;
	}
	return (zane_bytes){0};
}
#endif
