/* Runs the compute shaders that `@primitives$String.kernel` makes, through
   wgpu-native (https://github.com/gfx-rs/wgpu-native), which drives Vulkan,
   Metal or Direct3D 12. The program opens the library while it runs, so it also
   starts on a machine that has no copy. */
#include "gpu.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "webgpu.h"

/* From wgpu-native's own header, `wgpu.h`. The numbers and the layouts in
   webgpu.h change between major versions of the library. */
enum { LIBRARY_VERSION = 29, NATIVE_FLOAT_64 = 0x0003001D, NATIVE_INT_64 = 0x00030026 };
typedef WGPUBool (*poll_call)(WGPUDevice device, WGPUBool wait, uint64_t const *submission);
typedef uint32_t (*version_call)(void);
typedef size_t (*adapters_call)(WGPUInstance instance, const void *options, WGPUAdapter *adapters);

#define CALLS(X)                                                                                                       \
	X(CreateInstance) X(InstanceRequestAdapter) X(AdapterGetInfo) X(AdapterHasFeature) X(AdapterGetLimits)             \
	X(AdapterRelease) X(AdapterInfoFreeMembers) X(AdapterRequestDevice) X(DeviceCreateShaderModule) X(DeviceCreateComputePipeline) X(DeviceCreateBuffer)           \
	X(DeviceCreateBindGroup) X(DeviceCreateCommandEncoder) X(DeviceGetQueue) X(QueueWriteBuffer) X(QueueSubmit)        \
	X(CommandEncoderBeginComputePass) X(CommandEncoderCopyBufferToBuffer) X(CommandEncoderFinish)                      \
	X(ComputePassEncoderSetPipeline) X(ComputePassEncoderSetBindGroup) X(ComputePassEncoderDispatchWorkgroups)         \
	X(ComputePassEncoderEnd) X(ComputePipelineGetBindGroupLayout) X(BufferMapAsync) X(BufferGetConstMappedRange)       \
	X(BufferRelease) X(BindGroupRelease) X(BindGroupLayoutRelease) X(CommandEncoderRelease) X(CommandBufferRelease)    \
	X(ComputePassEncoderRelease) X(ShaderModuleRelease)

#define FIELD(name) WGPUProc##name name;

enum { MOST_INPUTS = 4, GROUP = 64, STATUS_BYTES = 32 };

struct zane_gpu_memory {
	WGPUBuffer buffer;
	/* The bytes that hold elements, and the buffer's size, a multiple of 4
	   above 0. */
	uint64_t used, room;
	void (*release)(WGPUBuffer);
};

typedef struct {
	char *text;
	size_t size;
	WGPUComputePipeline pipeline;
} made_pipeline;

struct zane_gpu {
	struct { CALLS(FIELD) } call;
	poll_call poll;
	adapters_call adapters;
	WGPUAdapter adapter;
	WGPUDevice device;
	WGPUQueue queue;
	/* Set last, so the GPU is open when this buffer exists. */
	WGPUBuffer status;
	bool wide_float, stopped;
	char problem[512], name[256];
	made_pipeline *pipelines;
	size_t pipeline_count;
	const zane_gpu_memory *inputs[MOST_INPUTS];
	int input_count;
};
zane_gpu zane_gpu_here;

/* Ends the program, for a mistake that leaves no result to give. */
static _Noreturn void stop(const char *why, const char *detail, size_t size) {
	fprintf(stderr, "%s%.*s\n", why, (int)size, detail);
	exit(1);
}

static void *room(void *given) {
	if (!given) stop("out of memory", "", 0);
	return given;
}

static zane_bytes text(const char *s) {
	size_t size = strlen(s);
	if (size == 0) return (zane_bytes){0};
	uint8_t *out = zane_bytes_alloc(size);
	memcpy(out, s, size);
	return (zane_bytes){out, size};
}

static bool failed(zane_gpu *gpu, const char *why, const char *detail, size_t size) {
	snprintf(gpu->problem, sizeof gpu->problem, "%s%.*s", why, (int)(size < 400 ? size : 400), detail);
	return false;
}

static void on_adapter(WGPURequestAdapterStatus status, WGPUAdapter adapter, WGPUStringView message, void *gpu, void *unused) {
	(void)unused;
	if (status == WGPURequestAdapterStatus_Success) ((zane_gpu *)gpu)->adapter = adapter;
	else failed(gpu, "no GPU was found: ", message.data ? message.data : "", message.data ? message.length : 0);
}

static void on_device(WGPURequestDeviceStatus status, WGPUDevice device, WGPUStringView message, void *gpu, void *unused) {
	(void)unused;
	if (status == WGPURequestDeviceStatus_Success) ((zane_gpu *)gpu)->device = device;
	else failed(gpu, "the GPU could not be opened: ", message.data ? message.data : "", message.data ? message.length : 0);
}

/* The library refuses only a shader or a call that the compiler or this file
   made wrongly, or a buffer the GPU has no room for. No later result can be
   trusted. */
static void on_error(WGPUDevice const *device, WGPUErrorType type, WGPUStringView message, void *a, void *b) {
	(void)device, (void)type, (void)a, (void)b;
	stop("the GPU refused a kernel or a buffer: ", message.data ? message.data : "", message.data ? message.length : 0);
}

static void on_map(WGPUMapAsyncStatus status, WGPUStringView message, void *ok, void *unused) {
	(void)message, (void)unused;
	*(bool *)ok = status == WGPUMapAsyncStatus_Success;
}

static WGPUBuffer new_buffer(zane_gpu *gpu, uint64_t size, WGPUBufferUsage usage) {
	return gpu->call.DeviceCreateBuffer(gpu->device, &(WGPUBufferDescriptor){.usage = usage, .size = size});
}

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static void *find(void *library, const char *name) { return (void *)(uintptr_t)GetProcAddress(library, name); }

/* The plain search of Windows would also open a copy in the working directory,
   which another program may have put there. */
static void *open_library(zane_gpu *gpu) {
	const wchar_t *path = _wgetenv(L"ZANE_GPU_LIBRARY");
	void *library = path && *path ? LoadLibraryW(path) : LoadLibraryExW(L"wgpu_native.dll", NULL, LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
	if (library) return library;
	char why[48];
	int size = snprintf(why, sizeof why, "Windows error %lu", (unsigned long)GetLastError());
	failed(gpu, "wgpu-native could not be opened: ", why, (size_t)size);
	return NULL;
}
#else
#include <dlfcn.h>

#ifdef __APPLE__
#define LIBRARY "libwgpu_native.dylib"
#define BESIDE "@executable_path/" LIBRARY
#else
#define LIBRARY "libwgpu_native.so"
#define BESIDE "$ORIGIN/" LIBRARY
#endif

static void *find(void *library, const char *name) { return dlsym(library, name); }

/* A copy beside the program comes before one in the system's places. */
static void *open_library(zane_gpu *gpu) {
	const char *path = getenv("ZANE_GPU_LIBRARY");
	bool named = path && *path;
	void *library = dlopen(named ? path : BESIDE, RTLD_NOW);
	if (!library && !named) library = dlopen(LIBRARY, RTLD_NOW);
	if (library) return library;
	const char *why = dlerror();
	if (!why) why = "unknown error";
	failed(gpu, "wgpu-native could not be opened: ", why, strlen(why));
	return NULL;
}
#endif

static bool wide_int(zane_gpu *gpu, WGPUAdapter adapter) {
	return gpu->call.AdapterHasFeature(adapter, (WGPUFeatureName)NATIVE_INT_64);
}

/* Another GPU of the machine that has 64-bit integers, or none. A software
   driver does not count, because it would run a kernel slower than the CPU
   runs the same function. */
static WGPUAdapter other_adapter(zane_gpu *gpu, WGPUInstance instance) {
	size_t count = gpu->adapters(instance, NULL, NULL);
	if (count == 0) return NULL;
	WGPUAdapter *all = room(malloc(count * sizeof *all)), found = NULL;
	gpu->adapters(instance, NULL, all);
	for (size_t i = 0; i < count; i++) {
		WGPUAdapterInfo info = {0};
		gpu->call.AdapterGetInfo(all[i], &info);
		bool hardware = info.adapterType != WGPUAdapterType_CPU;
		gpu->call.AdapterInfoFreeMembers(info);
		if (!found && hardware && wide_int(gpu, all[i])) found = all[i];
		else gpu->call.AdapterRelease(all[i]);
	}
	free(all);
	return found;
}

static void take_name(zane_gpu *gpu) {
	WGPUAdapterInfo info = {0};
	gpu->call.AdapterGetInfo(gpu->adapter, &info);
	snprintf(gpu->name, sizeof gpu->name, "%.*s", (int)info.device.length, info.device.data);
	gpu->call.AdapterInfoFreeMembers(info);
}

bool zane_gpu_start(zane_gpu *gpu) {
	if (gpu->status) return true;
	void *library = open_library(gpu);
	if (!library) return false;
	version_call version = (version_call)find(library, "wgpuGetVersion");
	uint32_t major = version ? version() >> 24 : 0;
	if (major != LIBRARY_VERSION) {
		char why[64];
		int size = snprintf(why, sizeof why, "%d, and this library is version %u", LIBRARY_VERSION, (unsigned)major);
		return failed(gpu, "the gpu package needs wgpu-native version ", why, (size_t)size);
	}
#define FIND(name)                                                                                                     \
	if (!(gpu->call.name = (WGPUProc##name)find(library, "wgpu" #name))) return failed(gpu, "wgpu-native has no wgpu", #name, strlen(#name));
	CALLS(FIND)
	if (!(gpu->poll = (poll_call)find(library, "wgpuDevicePoll"))) return failed(gpu, "wgpu-native has no wgpuDevicePoll", "", 0);
	if (!(gpu->adapters = (adapters_call)find(library, "wgpuInstanceEnumerateAdapters")))
		return failed(gpu, "wgpu-native has no wgpuInstanceEnumerateAdapters", "", 0);
	/* The reason when the library calls neither `on_adapter` nor `on_device`
	   before the request returns, as version 29 always does. */
	failed(gpu, "wgpu-native gave no answer", "", 0);
	WGPUInstance instance = gpu->call.CreateInstance(NULL);
	WGPURequestAdapterOptions options = {.powerPreference = WGPUPowerPreference_HighPerformance};
	gpu->call.InstanceRequestAdapter(
		instance, &options,
		(WGPURequestAdapterCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_adapter, .userdata1 = gpu});
	if (!gpu->adapter) return false;
	take_name(gpu);
	if (!wide_int(gpu, gpu->adapter)) {
		WGPUAdapter other = other_adapter(gpu, instance);
		if (!other) return failed(gpu, "the GPU has no 64-bit integers, which every kernel's position is: ", gpu->name, strlen(gpu->name));
		gpu->call.AdapterRelease(gpu->adapter);
		gpu->adapter = other;
		take_name(gpu);
	}
	gpu->wide_float = gpu->call.AdapterHasFeature(gpu->adapter, (WGPUFeatureName)NATIVE_FLOAT_64);
	WGPUFeatureName features[] = {(WGPUFeatureName)NATIVE_INT_64, (WGPUFeatureName)NATIVE_FLOAT_64};
	WGPULimits limits = {0};
	gpu->call.AdapterGetLimits(gpu->adapter, &limits);
	WGPUDeviceDescriptor wanted = {
		.requiredFeatureCount = gpu->wide_float ? 2 : 1,
		.requiredFeatures = features,
		.requiredLimits = &limits,
		.uncapturedErrorCallbackInfo = {.callback = on_error},
	};
	gpu->call.AdapterRequestDevice(
		gpu->adapter, &wanted,
		(WGPURequestDeviceCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_device, .userdata1 = gpu});
	if (!gpu->device) return false;
	gpu->queue = gpu->call.DeviceGetQueue(gpu->device);
	gpu->status = new_buffer(gpu, STATUS_BYTES, WGPUBufferUsage_Storage | WGPUBufferUsage_CopySrc);
	return true;
}

zane_bytes zane_gpu_problem(const zane_gpu *gpu) { return text(gpu->problem); }
zane_bytes zane_gpu_name(const zane_gpu *gpu) { return text(gpu->name); }
bool zane_gpu_stopped(const zane_gpu *gpu) { return gpu->stopped; }

static zane_gpu_memory *new_memory(zane_gpu *gpu, uint64_t used) {
	if (!gpu->status) stop("a program calls the GPU's `start` before its other verbs", "", 0);
	/* A kernel reads and writes at 32-bit positions. */
	if (used > UINT32_MAX) {
		fprintf(stderr, "a value of %llu bytes is too large for the GPU, which holds at most %u bytes for one value\n", (unsigned long long)used, UINT32_MAX);
		exit(1);
	}
	zane_gpu_memory *memory = room(malloc(sizeof *memory));
	memory->used = used;
	memory->room = used == 0 ? 4 : (used + 3) / 4 * 4;
	memory->release = gpu->call.BufferRelease;
	memory->buffer = new_buffer(gpu, memory->room, WGPUBufferUsage_Storage | WGPUBufferUsage_CopySrc | WGPUBufferUsage_CopyDst);
	return memory;
}

void zane_gpu_free(zane_gpu_memory *memory) {
	memory->release(memory->buffer);
	free(memory);
}

zane_gpu_memory *zane_gpu_upload(zane_gpu *gpu, zane_bytes bytes) {
	zane_gpu_memory *memory = new_memory(gpu, bytes.size);
	/* A write is of whole words, so the last bytes go in a word of their
	   own. */
	size_t whole = bytes.size / 4 * 4;
	if (whole) gpu->call.QueueWriteBuffer(gpu->queue, memory->buffer, 0, bytes.data, whole);
	if (whole < bytes.size) {
		uint8_t last[4] = {0};
		memcpy(last, (const uint8_t *)bytes.data + whole, bytes.size - whole);
		gpu->call.QueueWriteBuffer(gpu->queue, memory->buffer, whole, last, 4);
	}
	return memory;
}

void zane_gpu_input(zane_gpu *gpu, zane_gpu_memory *memory) {
	if (gpu->input_count == MOST_INPUTS) {
		fprintf(stderr, "a kernel takes at most %d inputs\n", MOST_INPUTS);
		exit(1);
	}
	gpu->inputs[gpu->input_count++] = memory;
}

/* The pipeline of a kernel, compiled the first time it runs. */
static WGPUComputePipeline pipeline_of(zane_gpu *gpu, zane_bytes kernel) {
	for (size_t i = 0; i < gpu->pipeline_count; i++) {
		made_pipeline *p = &gpu->pipelines[i];
		if (p->size == kernel.size && memcmp(p->text, kernel.data, kernel.size) == 0) return p->pipeline;
	}
	WGPUShaderSourceWGSL source = {
		.chain = {.sType = WGPUSType_ShaderSourceWGSL},
		.code = {(const char *)kernel.data, kernel.size},
	};
	WGPUShaderModule module = gpu->call.DeviceCreateShaderModule(gpu->device, &(WGPUShaderModuleDescriptor){.nextInChain = &source.chain});
	WGPUComputePipeline pipeline = gpu->call.DeviceCreateComputePipeline(
		gpu->device, &(WGPUComputePipelineDescriptor){.compute = {.module = module, .entryPoint = {"main", 4}}});
	gpu->call.ShaderModuleRelease(module);
	gpu->pipelines = room(realloc(gpu->pipelines, (gpu->pipeline_count + 1) * sizeof *gpu->pipelines));
	char *copy = room(malloc(kernel.size));
	memcpy(copy, kernel.data, kernel.size);
	gpu->pipelines[gpu->pipeline_count++] = (made_pipeline){copy, kernel.size, pipeline};
	return pipeline;
}

/* The number after `key` on the kernel's first line. */
static long fact(zane_bytes kernel, const char *key) {
	const char *data = (const char *)kernel.data, *end = memchr(data, '\n', kernel.size);
	size_t n = strlen(key);
	for (const char *at = data; end && at + n < end; at++)
		if (memcmp(at, key, n) == 0) return strtol(at + n, NULL, 10);
	return 0;
}

zane_gpu_memory *zane_gpu_run(zane_gpu *gpu, zane_bytes kernel, int64_t count) {
	int inputs = gpu->input_count;
	gpu->input_count = 0;
	if (!gpu->status) stop("a program calls the GPU's `start` before its other verbs", "", 0);
	if (fact(kernel, "float64=") && !gpu->wide_float) {
		fprintf(stderr, "%s has no 64-bit floats, which this kernel computes with\n", gpu->name);
		exit(1);
	}
	if (count < 0) count = 0;
	if (count > UINT32_MAX - GROUP) {
		fprintf(stderr, "a kernel runs at most %u times at once\n", UINT32_MAX - GROUP);
		exit(1);
	}
	zane_gpu_memory *made = new_memory(gpu, (uint64_t)count * (uint64_t)fact(kernel, "stride="));
	if (count == 0) return made;
	WGPUComputePipeline pipeline = pipeline_of(gpu, kernel);
	uint32_t sizes[1 + MOST_INPUTS] = {(uint32_t)count};
	for (int i = 0; i < inputs; i++) sizes[i + 1] = (uint32_t)gpu->inputs[i]->used;
	WGPUBuffer facts = new_buffer(gpu, sizeof sizes, WGPUBufferUsage_Storage | WGPUBufferUsage_CopyDst);
	gpu->call.QueueWriteBuffer(gpu->queue, facts, 0, sizes, sizeof sizes);
	WGPUBindGroupEntry entries[3 + MOST_INPUTS] = {
		{.binding = 0, .buffer = facts, .size = sizeof sizes},
		{.binding = 1, .buffer = gpu->status, .size = STATUS_BYTES},
		{.binding = 2, .buffer = made->buffer, .size = made->room},
	};
	for (int i = 0; i < inputs; i++)
		entries[3 + i] = (WGPUBindGroupEntry){.binding = 3 + i, .buffer = gpu->inputs[i]->buffer, .size = gpu->inputs[i]->room};
	WGPUBindGroupLayout layout = gpu->call.ComputePipelineGetBindGroupLayout(pipeline, 0);
	WGPUBindGroup group = gpu->call.DeviceCreateBindGroup(
		gpu->device, &(WGPUBindGroupDescriptor){.layout = layout, .entryCount = 3 + inputs, .entries = entries});
	WGPUCommandEncoder encoder = gpu->call.DeviceCreateCommandEncoder(gpu->device, NULL);
	WGPUComputePassEncoder pass = gpu->call.CommandEncoderBeginComputePass(encoder, NULL);
	gpu->call.ComputePassEncoderSetPipeline(pass, pipeline);
	gpu->call.ComputePassEncoderSetBindGroup(pass, 0, group, 0, NULL);
	/* No side of a dispatch may pass 65535 groups, so a longer run is a
	   rectangle, whose extra invocations end at once. */
	uint32_t groups = ((uint32_t)count + GROUP - 1) / GROUP;
	uint32_t wide = groups < 65535 ? groups : 65535;
	gpu->call.ComputePassEncoderDispatchWorkgroups(pass, wide, (groups + wide - 1) / wide, 1);
	gpu->call.ComputePassEncoderEnd(pass);
	WGPUCommandBuffer commands = gpu->call.CommandEncoderFinish(encoder, NULL);
	gpu->call.QueueSubmit(gpu->queue, 1, &commands);
	gpu->call.CommandBufferRelease(commands);
	gpu->call.ComputePassEncoderRelease(pass);
	gpu->call.CommandEncoderRelease(encoder);
	gpu->call.BindGroupRelease(group);
	gpu->call.BindGroupLayoutRelease(layout);
	gpu->call.BufferRelease(facts);
	return made;
}

zane_gpu_memory *zane_gpu_map(zane_gpu *gpu, zane_bytes kernel) {
	return zane_gpu_run(gpu, kernel, (int64_t)gpu->inputs[0]->used / fact(kernel, "each="));
}

zane_bytes zane_gpu_read(zane_gpu *gpu, zane_gpu_memory *memory) {
	uint64_t size = memory->room + STATUS_BYTES;
	WGPUBuffer staging = new_buffer(gpu, size, WGPUBufferUsage_MapRead | WGPUBufferUsage_CopyDst);
	WGPUCommandEncoder encoder = gpu->call.DeviceCreateCommandEncoder(gpu->device, NULL);
	gpu->call.CommandEncoderCopyBufferToBuffer(encoder, gpu->status, 0, staging, 0, STATUS_BYTES);
	gpu->call.CommandEncoderCopyBufferToBuffer(encoder, memory->buffer, 0, staging, STATUS_BYTES, memory->room);
	WGPUCommandBuffer commands = gpu->call.CommandEncoderFinish(encoder, NULL);
	gpu->call.QueueSubmit(gpu->queue, 1, &commands);
	gpu->call.CommandBufferRelease(commands);
	gpu->call.CommandEncoderRelease(encoder);
	bool ok = false;
	gpu->call.BufferMapAsync(staging, WGPUMapMode_Read, 0, size,
	                         (WGPUBufferMapCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_map, .userdata1 = &ok});
	gpu->poll(gpu->device, 1, NULL);
	const uint8_t *data = ok ? gpu->call.BufferGetConstMappedRange(staging, 0, size) : NULL;
	if (!data) stop("the GPU's memory could not be read", "", 0);
	uint32_t stops;
	memcpy(&stops, data, sizeof stops);
	gpu->stopped = stops != 0;
	zane_bytes out = {0};
	if (memory->used) {
		uint8_t *copy = zane_bytes_alloc(memory->used);
		memcpy(copy, data + STATUS_BYTES, memory->used);
		out = (zane_bytes){copy, memory->used};
	}
	gpu->call.BufferRelease(staging);
	return out;
}
