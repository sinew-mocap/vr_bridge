// This is generated file. Do not modify directly.

#ifndef GEN_VR_BRIDGE_GEN_OPENVR_API_STUBS_H_
#define GEN_VR_BRIDGE_GEN_OPENVR_API_STUBS_H_

#include <map>
#include <string>
#include <vector>
#include <stdint.h>

namespace vr_bridge_gen {
// Individual module initializer functions.
bool IsOpenvr_apiInitialized();
void InitializeOpenvr_api(void* module);
void UninitializeOpenvr_api();

// Enum and typedef for umbrella initializer.
enum StubModules {
  kModuleOpenvr_api = 0,
  kNumStubModules
};

typedef std::map<StubModules, std::vector<std::string>> StubPathMap;

// Umbrella initializer for all the modules in this stub file.
bool InitializeStubs(const StubPathMap& path_map);
}  // namespace vr_bridge_gen

#endif  // GEN_VR_BRIDGE_GEN_OPENVR_API_STUBS_H_
