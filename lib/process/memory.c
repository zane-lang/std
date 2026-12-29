#define _GNU_SOURCE
#define _DARWIN_C_SOURCE
#include "memory.h"

struct zane_process_memory {
	char unused;
};
zane_process_memory zane_process_own_memory = {0};

#if defined(_WIN32)
/* From this version on, the function is in kernel32, which every program
   links. */
#define PSAPI_VERSION 2
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>

int64_t zane_process_memory_used(const zane_process_memory *memory) {
	(void)memory;
	PROCESS_MEMORY_COUNTERS counters = {.cb = sizeof counters};
	if (!GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof counters)) return 0;
	return (int64_t)counters.WorkingSetSize;
}
#elif defined(__APPLE__)
#include <mach/mach.h>

int64_t zane_process_memory_used(const zane_process_memory *memory) {
	(void)memory;
	mach_task_basic_info_data_t info = {0};
	mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
	if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO, (task_info_t)&info, &count) != KERN_SUCCESS) return 0;
	return (int64_t)info.resident_size;
}
#elif defined(__linux__)
#include <fcntl.h>
#include <unistd.h>

int64_t zane_process_memory_used(const zane_process_memory *memory) {
	(void)memory;
	int file = open("/proc/self/statm", O_RDONLY | O_CLOEXEC);
	if (file < 0) return 0;
	char text[256];
	ssize_t size = read(file, text, sizeof text - 1);
	close(file);
	if (size <= 0) return 0;
	text[size] = 0;
	/* The second number counts the pages in RAM. The C library's own number
	   readers would tie the program to a new glibc. */
	const char *at = text;
	while (*at && *at != ' ') at++;
	while (*at == ' ') at++;
	int64_t pages = 0;
	for (; *at >= '0' && *at <= '9'; at++) pages = pages * 10 + (*at - '0');
	return pages * sysconf(_SC_PAGESIZE);
}
#else
int64_t zane_process_memory_used(const zane_process_memory *memory) {
	(void)memory;
	return 0;
}
#endif
