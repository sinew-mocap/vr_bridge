// This is generated file. Do not modify directly.

#include "vr_bridge/adapters/gen/openvr_api_stubs.h"

#include <dlfcn.h>   // For dlsym, dlopen, RTLD_LAZY.

#include <cstdarg>

#include "base/compiler_specific.h"
#include "base/logging.h"
namespace  {

void LogDlerror(const char* symbol) {
  VLOG(1) << "Couldn't load " << symbol << ", dlerror() says:\n" << dlerror();
}

}  // namespace 

extern "C" {

// Static pointers that will hold the location of the real function
// implementations after the module has been loaded.
static intptr_t (*VR_InitInternal_ptr)(int *peError, int eType) = nullptr;
static void (*VR_ShutdownInternal_ptr)(void) = nullptr;
static bool (*VR_IsHmdPresent_ptr)(void) = nullptr;
static intptr_t (*VR_GetGenericInterface_ptr)(const char *pchInterfaceVersion, int *peError) = nullptr;
static bool (*VR_IsRuntimeInstalled_ptr)(void) = nullptr;
static const char * (*VR_GetVRInitErrorAsSymbol_ptr)(int error) = nullptr;
static const char * (*VR_GetVRInitErrorAsEnglishDescription_ptr)(int error) = nullptr;

// Stubs that dispatch to the real implementations.
extern intptr_t VR_InitInternal(int *peError, int eType);
DISABLE_CFI_ICALL
intptr_t  VR_InitInternal(int *peError, int eType) {
  return VR_InitInternal_ptr(peError, eType);
}
extern void VR_ShutdownInternal(void);
DISABLE_CFI_ICALL
void  VR_ShutdownInternal(void) {
  VR_ShutdownInternal_ptr();
}
extern bool VR_IsHmdPresent(void);
DISABLE_CFI_ICALL
bool  VR_IsHmdPresent(void) {
  return VR_IsHmdPresent_ptr();
}
extern intptr_t VR_GetGenericInterface(const char *pchInterfaceVersion, int *peError);
DISABLE_CFI_ICALL
intptr_t  VR_GetGenericInterface(const char *pchInterfaceVersion, int *peError) {
  return VR_GetGenericInterface_ptr(pchInterfaceVersion, peError);
}
extern bool VR_IsRuntimeInstalled(void);
DISABLE_CFI_ICALL
bool  VR_IsRuntimeInstalled(void) {
  return VR_IsRuntimeInstalled_ptr();
}
extern const char * VR_GetVRInitErrorAsSymbol(int error);
DISABLE_CFI_ICALL
const char *  VR_GetVRInitErrorAsSymbol(int error) {
  return VR_GetVRInitErrorAsSymbol_ptr(error);
}
extern const char * VR_GetVRInitErrorAsEnglishDescription(int error);
DISABLE_CFI_ICALL
const char *  VR_GetVRInitErrorAsEnglishDescription(int error) {
  return VR_GetVRInitErrorAsEnglishDescription_ptr(error);
}

}  // extern "C"


namespace vr_bridge_gen {

// Returns true if all stubs have been properly initialized.
bool IsOpenvr_apiInitialized() {
  return VR_InitInternal_ptr &&
         VR_ShutdownInternal_ptr &&
         VR_IsHmdPresent_ptr &&
         VR_GetGenericInterface_ptr &&
         VR_IsRuntimeInstalled_ptr &&
         VR_GetVRInitErrorAsSymbol_ptr &&
         VR_GetVRInitErrorAsEnglishDescription_ptr;
}

// Initializes the module stubs.
void InitializeOpenvr_api(void* module) {
  const char VR_InitInternal_name[] = "VR_InitInternal";
  VR_InitInternal_ptr =
    reinterpret_cast<intptr_t (*)(int *peError, int eType)>(
      dlsym(module, VR_InitInternal_name));
  if (!VR_InitInternal_ptr)
    LogDlerror(VR_InitInternal_name);
  const char VR_ShutdownInternal_name[] = "VR_ShutdownInternal";
  VR_ShutdownInternal_ptr =
    reinterpret_cast<void (*)(void)>(
      dlsym(module, VR_ShutdownInternal_name));
  if (!VR_ShutdownInternal_ptr)
    LogDlerror(VR_ShutdownInternal_name);
  const char VR_IsHmdPresent_name[] = "VR_IsHmdPresent";
  VR_IsHmdPresent_ptr =
    reinterpret_cast<bool (*)(void)>(
      dlsym(module, VR_IsHmdPresent_name));
  if (!VR_IsHmdPresent_ptr)
    LogDlerror(VR_IsHmdPresent_name);
  const char VR_GetGenericInterface_name[] = "VR_GetGenericInterface";
  VR_GetGenericInterface_ptr =
    reinterpret_cast<intptr_t (*)(const char *pchInterfaceVersion, int *peError)>(
      dlsym(module, VR_GetGenericInterface_name));
  if (!VR_GetGenericInterface_ptr)
    LogDlerror(VR_GetGenericInterface_name);
  const char VR_IsRuntimeInstalled_name[] = "VR_IsRuntimeInstalled";
  VR_IsRuntimeInstalled_ptr =
    reinterpret_cast<bool (*)(void)>(
      dlsym(module, VR_IsRuntimeInstalled_name));
  if (!VR_IsRuntimeInstalled_ptr)
    LogDlerror(VR_IsRuntimeInstalled_name);
  const char VR_GetVRInitErrorAsSymbol_name[] = "VR_GetVRInitErrorAsSymbol";
  VR_GetVRInitErrorAsSymbol_ptr =
    reinterpret_cast<const char * (*)(int error)>(
      dlsym(module, VR_GetVRInitErrorAsSymbol_name));
  if (!VR_GetVRInitErrorAsSymbol_ptr)
    LogDlerror(VR_GetVRInitErrorAsSymbol_name);
  const char VR_GetVRInitErrorAsEnglishDescription_name[] = "VR_GetVRInitErrorAsEnglishDescription";
  VR_GetVRInitErrorAsEnglishDescription_ptr =
    reinterpret_cast<const char * (*)(int error)>(
      dlsym(module, VR_GetVRInitErrorAsEnglishDescription_name));
  if (!VR_GetVRInitErrorAsEnglishDescription_ptr)
    LogDlerror(VR_GetVRInitErrorAsEnglishDescription_name);
}

// Uninitialize the module stubs.  Reset pointers to nullptr.
void UninitializeOpenvr_api() {
  VR_InitInternal_ptr = nullptr;
  VR_ShutdownInternal_ptr = nullptr;
  VR_IsHmdPresent_ptr = nullptr;
  VR_GetGenericInterface_ptr = nullptr;
  VR_IsRuntimeInstalled_ptr = nullptr;
  VR_GetVRInitErrorAsSymbol_ptr = nullptr;
  VR_GetVRInitErrorAsEnglishDescription_ptr = nullptr;
}

}  // namespace vr_bridge_gen

namespace vr_bridge_gen {
typedef std::map<StubModules, void*> StubHandleMap;
static void CloseLibraries(StubHandleMap* stub_handles) {
  for (StubHandleMap::const_iterator it = stub_handles->begin();
       it != stub_handles->end();
       ++it) {
    dlclose(it->second);
  }

  stub_handles->clear();
}
bool InitializeStubs(const StubPathMap& path_map) {
  StubHandleMap opened_libraries;
  for (int i = 0; i < kNumStubModules; ++i) {
    StubModules cur_module = static_cast<StubModules>(i);
    // If a module is missing, we fail.
    StubPathMap::const_iterator it = path_map.find(cur_module);
    if (it == path_map.end()) {
      CloseLibraries(&opened_libraries);
      return false;
    }

    // Otherwise, attempt to dlopen the library.
    const std::vector<std::string>& paths = it->second;
    bool module_opened = false;
    for (std::vector<std::string>::const_iterator dso_path = paths.begin();
         !module_opened && dso_path != paths.end();
         ++dso_path) {
      void* handle = dlopen(dso_path->c_str(), RTLD_LAZY);
      if (handle) {
        module_opened = true;
        opened_libraries[cur_module] = handle;
      } else {
        VLOG(1) << "dlopen(" << dso_path->c_str() << ") failed.";
        if (char *errstr = dlerror()) {
          VLOG(1) << "dlerror() says:\n" << errstr;
        } else {
          VLOG(1) << "dlerror() is nullptr";
        }

      }
    }

    if (!module_opened) {
      CloseLibraries(&opened_libraries);
      return false;
    }
  }

  // Initialize each module if we have not already failed.
  InitializeOpenvr_api(opened_libraries[kModuleOpenvr_api]);

  // Check that each module is initialized correctly.
  // Close all previously opened libraries on failure.
  if (!IsOpenvr_apiInitialized()) {
    UninitializeOpenvr_api();
    CloseLibraries(&opened_libraries);
    return false;
  }

  return true;
}

}  // namespace vr_bridge_gen
