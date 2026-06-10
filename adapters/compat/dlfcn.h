// Minimal dlfcn shim for Windows/MinGW so the generate_stubs posix_stubs output
// (which uses dlopen/dlsym/dlclose/dlerror) builds and loads a DLL by full path.
#pragma once
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#define RTLD_LAZY 0
#define RTLD_NOW 0
#define RTLD_GLOBAL 0
#define RTLD_LOCAL 0

static inline void *dlopen(const char *path, int flags) {
	(void)flags;
	return (void *)LoadLibraryA(path);
}
static inline void *dlsym(void *handle, const char *symbol) {
	return (void *)GetProcAddress((HMODULE)handle, symbol);
}
static inline int dlclose(void *handle) {
	return FreeLibrary((HMODULE)handle) ? 0 : -1;
}
// Chromium's stub assigns the result to `char *`, so return char* (null = no msg).
static inline char *dlerror(void) {
	return (char *)0;
}
#else
#include_next <dlfcn.h>
#endif
