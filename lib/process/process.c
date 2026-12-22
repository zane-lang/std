#define _GNU_SOURCE
#define _DARWIN_C_SOURCE
#include "process.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

enum { PROCESS_NOT_FOUND = 1, PROCESS_DENIED = 2, PROCESS_FAILED = 6 };

struct zane_process_system {
	int32_t code;
};
zane_process_system zane_process_all = {0};

/* Bytes that grow as they are read. */
typedef struct process_text {
	uint8_t *data;
	size_t size, room;
	bool failed;
} process_text;

struct zane_process_result {
	int64_t status;
	process_text output, errors;
};

/* Room for at least 32 KB more, or NULL once memory has run out. */
static uint8_t *process_room(process_text *text, size_t *room) {
	if (text->room - text->size < 32768) {
		size_t grown = text->room ? text->room * 2 : 65536;
		uint8_t *data = text->failed ? NULL : realloc(text->data, grown);
		if (!data) {
			text->failed = true;
			return NULL;
		}
		text->data = data;
		text->room = grown;
	}
	*room = text->room - text->size;
	return text->data + text->size;
}

int32_t zane_process_code(const zane_process_system *all) { return all->code; }
int64_t zane_process_status(const zane_process_result *result) { return result->status; }
zane_bytes zane_process_output(const zane_process_result *result) { return (zane_bytes){result->output.data, result->output.size}; }
zane_bytes zane_process_errors(const zane_process_result *result) { return (zane_bytes){result->errors.data, result->errors.size}; }
void zane_process_free(zane_process_result *result) {
	free(result->output.data);
	free(result->errors.data);
	free(result);
}

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static wchar_t *process_wide(const uint8_t *text, size_t size) {
	if (size > 1 << 20) return NULL;
	int n = size ? MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)text, (int)size, NULL, 0) : 0;
	if (size && n <= 0) return NULL;
	wchar_t *wide = calloc((size_t)n + 1, sizeof *wide);
	if (wide && n) MultiByteToWideChar(CP_UTF8, 0, (const char *)text, (int)size, wide, n);
	return wide;
}

/* Adds one word to a command line, quoted as the C runtime of the program
   takes the line apart: backslashes count double only before a quote. */
static wchar_t *process_quote(wchar_t *to, const wchar_t *word) {
	*to++ = L'"';
	for (;; word++) {
		size_t slashes = 0;
		while (*word == L'\\') {
			word++;
			slashes++;
		}
		if (*word == 0 || *word == L'"') slashes *= 2;
		while (slashes-- > 0) *to++ = L'\\';
		if (*word == 0) break;
		if (*word == L'"') *to++ = L'\\';
		*to++ = *word;
	}
	*to++ = L'"';
	return to;
}

/* Whether Windows would hand the program to `cmd.exe`, which takes the command
   line apart by rules under which an argument could run other commands. */
static bool process_is_batch(const wchar_t *program) {
	size_t n = wcslen(program);
	while (n > 0 && (program[n - 1] == L'.' || program[n - 1] == L' ')) n--;
	return n >= 4 && (_wcsnicmp(program + n - 4, L".bat", 4) == 0 || _wcsnicmp(program + n - 4, L".cmd", 4) == 0);
}

/* The command line for the words, or NULL. */
static wchar_t *process_line(zane_bytes words) {
	/* Every unit may need a backslash, and every word its quotes and a space. */
	wchar_t *line = calloc(words.size * 3 + 4, sizeof *line), *to = line;
	bool first = true;
	for (size_t at = 0; line && at < words.size;) {
		size_t size = strlen((const char *)words.data + at);
		wchar_t *word = process_wide(words.data + at, size);
		if (!word || (first && (size == 0 || wcschr(word, L'"') || process_is_batch(word)))) {
			free(word);
			free(line);
			return NULL;
		}
		if (!first) *to++ = L' ';
		to = process_quote(to, word);
		free(word);
		first = false;
		at += size + 1;
	}
	return line;
}

typedef struct process_end {
	HANDLE pipe;
	process_text *text;
	const uint8_t *data;
	size_t size;
} process_end;

static DWORD WINAPI process_reader(void *context) {
	process_end *end = context;
	uint8_t spare[4096];
	for (;;) {
		/* Out of memory, the rest is still read, so the program can go on. */
		size_t room = sizeof spare;
		uint8_t *to = process_room(end->text, &room);
		DWORD n = 0;
		if (!ReadFile(end->pipe, to ? to : spare, (DWORD)(room > 1 << 20 ? 1 << 20 : room), &n, NULL) || n == 0) break;
		if (to) end->text->size += n;
	}
	return 0;
}

static DWORD WINAPI process_writer(void *context) {
	process_end *end = context;
	while (end->size > 0) {
		DWORD n = 0;
		if (!WriteFile(end->pipe, end->data, (DWORD)(end->size > 1 << 20 ? 1 << 20 : end->size), &n, NULL)) break;
		end->data += n;
		end->size -= n;
	}
	CloseHandle(end->pipe);
	return 0;
}

static void process_shut(HANDLE *handle) {
	if (*handle) CloseHandle(*handle);
	*handle = NULL;
}

zane_process_result *zane_process_run(zane_process_system *all, zane_bytes words, zane_bytes input, zane_bytes directory) {
	all->code = PROCESS_FAILED;
	zane_process_result *result = calloc(1, sizeof *result);
	wchar_t *line = process_line(words);
	wchar_t *place = directory.size ? process_wide(directory.data, directory.size) : NULL;
	/* Ours and the program's end of its input, output and errors. */
	HANDLE ours[3] = {0}, theirs[3] = {0};
	SECURITY_ATTRIBUTES inherited = {sizeof inherited, NULL, TRUE};
	bool ready = result && line && (place || !directory.size) && !memchr(directory.size ? directory.data : (const uint8_t *)"", 0, directory.size);
	ready = ready && CreatePipe(&theirs[0], &ours[0], &inherited, 0);
	ready = ready && CreatePipe(&ours[1], &theirs[1], &inherited, 0) && CreatePipe(&ours[2], &theirs[2], &inherited, 0);
	for (int i = 0; ready && i < 3; i++) ready = SetHandleInformation(ours[i], HANDLE_FLAG_INHERIT, 0);

	/* The program inherits these three handles and no other. */
	STARTUPINFOEXW start = {0};
	start.StartupInfo.cb = sizeof start;
	start.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
	start.StartupInfo.hStdInput = theirs[0];
	start.StartupInfo.hStdOutput = theirs[1];
	start.StartupInfo.hStdError = theirs[2];
	SIZE_T size = 0;
	InitializeProcThreadAttributeList(NULL, 1, 0, &size);
	start.lpAttributeList = malloc(size);
	bool listed = ready && start.lpAttributeList && InitializeProcThreadAttributeList(start.lpAttributeList, 1, 0, &size);
	ready = listed && UpdateProcThreadAttribute(start.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, theirs, sizeof theirs, NULL, NULL);

	PROCESS_INFORMATION child = {0};
	if (ready && !CreateProcessW(NULL, line, NULL, NULL, TRUE, EXTENDED_STARTUPINFO_PRESENT, NULL, place, &start.StartupInfo, &child)) {
		DWORD error = GetLastError();
		if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND || error == ERROR_DIRECTORY) all->code = PROCESS_NOT_FOUND;
		if (error == ERROR_ACCESS_DENIED) all->code = PROCESS_DENIED;
		ready = false;
	}
	if (listed) DeleteProcThreadAttributeList(start.lpAttributeList);
	free(start.lpAttributeList);
	free(line);
	free(place);
	for (int i = 0; i < 3; i++) process_shut(&theirs[i]);
	if (!ready) {
		for (int i = 0; i < 3; i++) process_shut(&ours[i]);
		if (result) zane_process_free(result);
		return NULL;
	}

	process_end in = {ours[0], NULL, input.data, input.size};
	process_end out = {ours[1], &result->output, NULL, 0};
	process_end err = {ours[2], &result->errors, NULL, 0};
	HANDLE reader = CreateThread(NULL, 0, process_reader, &err, 0, NULL);
	HANDLE writer = reader ? CreateThread(NULL, 0, process_writer, &in, 0, NULL) : NULL;
	bool threads = reader && writer;
	if (threads) process_reader(&out);
	else {
		TerminateProcess(child.hProcess, 1);
		process_shut(&ours[0]);
	}
	if (writer) {
		WaitForSingleObject(writer, INFINITE);
		CloseHandle(writer);
	}
	if (reader) {
		WaitForSingleObject(reader, INFINITE);
		CloseHandle(reader);
	}
	WaitForSingleObject(child.hProcess, INFINITE);
	DWORD status = 0;
	GetExitCodeProcess(child.hProcess, &status);
	result->status = status;
	CloseHandle(child.hProcess);
	CloseHandle(child.hThread);
	process_shut(&ours[1]);
	process_shut(&ours[2]);
	if (!threads || result->output.failed || result->errors.failed) {
		zane_process_free(result);
		return NULL;
	}
	all->code = 0;
	return result;
}
#else
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static void process_shut(int *fd) {
	if (*fd >= 0) close(*fd);
	*fd = -1;
}

/* A pipe that programs do not inherit, with both ends past the standard
   streams, so that moving an end onto one never overwrites another. */
static bool process_pipe(int ends[2]) {
	int made[2];
#ifdef __APPLE__
	if (pipe(made) != 0) return false;
#else
	if (pipe2(made, O_CLOEXEC) != 0) return false;
#endif
	for (int i = 0; i < 2; i++) {
		ends[i] = fcntl(made[i], F_DUPFD_CLOEXEC, 3);
		close(made[i]);
	}
	return ends[0] >= 0 && ends[1] >= 0;
}

/* Runs in the child between fork and exec, where only system calls are safe. */
static _Noreturn void process_start(char **words, const char *directory, const int fds[3], int report) {
	sigset_t none;
	sigemptyset(&none);
	signal(SIGPIPE, SIG_DFL);
	sigprocmask(SIG_SETMASK, &none, NULL);
	bool ready = true;
	for (int i = 0; i < 3; i++) ready = ready && dup2(fds[i], i) == i;
	if (ready && (!directory || chdir(directory) == 0)) execvp(words[0], words);
	int error = errno;
	ssize_t sent = write(report, &error, sizeof error);
	(void)sent;
	_exit(127);
}

/* Reads the waiting bytes. Gives false at the end. */
static bool process_read(int fd, process_text *text) {
	uint8_t spare[4096];
	size_t room = sizeof spare;
	/* Out of memory, the rest is still read, so the program can go on. */
	uint8_t *to = process_room(text, &room);
	ssize_t n = read(fd, to ? to : spare, room);
	if (n > 0 && to) text->size += (size_t)n;
	return n > 0 || (n < 0 && (errno == EINTR || errno == EAGAIN));
}

/* Moves the input in and the output and errors out, whichever is ready, so
   that neither side waits for the other. */
static void process_exchange(int fds[3], zane_bytes input, zane_process_result *result) {
	size_t sent = 0;
	if (input.size == 0) process_shut(&fds[0]);
	else fcntl(fds[0], F_SETFL, fcntl(fds[0], F_GETFL) | O_NONBLOCK);
	while (fds[0] >= 0 || fds[1] >= 0 || fds[2] >= 0) {
		struct pollfd ready[3] = {{fds[0], POLLOUT, 0}, {fds[1], POLLIN, 0}, {fds[2], POLLIN, 0}};
		if (poll(ready, 3, -1) < 0) {
			if (errno == EINTR || errno == EAGAIN) continue;
			break;
		}
		if (ready[0].revents) {
			ssize_t n = write(fds[0], input.data + sent, input.size - sent);
			if (n > 0) sent += (size_t)n;
			/* A program may end or close its input without reading it all. */
			if (sent == input.size || (n < 0 && errno != EINTR && errno != EAGAIN)) process_shut(&fds[0]);
		}
		if (ready[1].revents && !process_read(fds[1], &result->output)) process_shut(&fds[1]);
		if (ready[2].revents && !process_read(fds[2], &result->errors)) process_shut(&fds[2]);
	}
}

/* `process_exchange` with this thread's SIGPIPE held back, which a write to a
   program that has ended raises, and dropped again if it came. */
static void process_talk(int fds[3], zane_bytes input, zane_process_result *result) {
	sigset_t broken, before, waiting;
	sigemptyset(&broken);
	sigaddset(&broken, SIGPIPE);
	sigpending(&waiting);
	bool was = sigismember(&waiting, SIGPIPE);
	pthread_sigmask(SIG_BLOCK, &broken, &before);
	process_exchange(fds, input, result);
	sigpending(&waiting);
	int signal;
	if (!was && sigismember(&waiting, SIGPIPE)) sigwait(&broken, &signal);
	pthread_sigmask(SIG_SETMASK, &before, NULL);
}

/* The words as the list exec takes, whose first block holds them all. */
static char **process_words(zane_bytes words) {
	size_t count = 0, at = 0;
	for (size_t i = 0; i < words.size; i++) count += words.data[i] == 0;
	char **list = calloc(count + 1, sizeof *list);
	char *copy = malloc(words.size + 1);
	if (!list || !copy || count == 0) {
		free(list);
		free(copy);
		return NULL;
	}
	memcpy(copy, words.data, words.size);
	for (size_t i = 0; i < count; i++) {
		list[i] = copy + at;
		at += strlen(copy + at) + 1;
	}
	return list;
}

zane_process_result *zane_process_run(zane_process_system *all, zane_bytes words, zane_bytes input, zane_bytes directory) {
	all->code = PROCESS_FAILED;
	if (directory.size && memchr(directory.data, 0, directory.size)) return NULL;
	zane_process_result *result = calloc(1, sizeof *result);
	char **list = process_words(words);
	char *place = directory.size ? calloc(directory.size + 1, 1) : NULL;
	if (place) memcpy(place, directory.data, directory.size);
	int in[2] = {-1, -1}, out[2] = {-1, -1}, err[2] = {-1, -1}, report[2] = {-1, -1};
	bool ready = result && list && (place || !directory.size);
	ready = ready && process_pipe(in) && process_pipe(out) && process_pipe(err) && process_pipe(report);
	pid_t child = ready ? fork() : -1;
	if (child == 0) process_start(list, place, (const int[]){in[0], out[1], err[1]}, report[1]);
	if (list) free(list[0]);
	free(list);
	free(place);
	process_shut(&in[0]);
	process_shut(&out[1]);
	process_shut(&err[1]);
	process_shut(&report[1]);
	/* The report's end closes when the program starts, and holds the error
	   when it could not. */
	int error = 0;
	if (child > 0) {
		ssize_t n;
		do n = read(report[0], &error, sizeof error);
		while (n < 0 && errno == EINTR);
		if (n != sizeof error) error = 0;
	}
	process_shut(&report[0]);
	int fds[3] = {in[1], out[0], err[0]};
	if (child > 0 && !error) process_talk(fds, input, result);
	for (int i = 0; i < 3; i++) process_shut(&fds[i]);
	int status = 0;
	bool known = child > 0;
	while (known && waitpid(child, &status, 0) < 0) known = errno == EINTR;
	if (!known || error || result->output.failed || result->errors.failed) {
		if (error == ENOENT || error == ENOTDIR) all->code = PROCESS_NOT_FOUND;
		if (error == EACCES || error == EPERM) all->code = PROCESS_DENIED;
		if (result) zane_process_free(result);
		return NULL;
	}
	result->status = WIFSIGNALED(status) ? 128 + WTERMSIG(status) : WEXITSTATUS(status);
	all->code = 0;
	return result;
}
#endif
