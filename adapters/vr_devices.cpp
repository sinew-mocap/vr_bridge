// vr_devices — enumerate SteamVR tracked devices and print identity props.
// Verifies the sinew driver's trackers impersonate a VIVE Tracker 3.0.
//   lake-free: build target vr_devices

#include "openvr_min.h"  // minimal OpenVR client decls (no Valve header)
#include "vr_bridge/adapters/gen/openvr_api_stubs.h"

#include <cstdio>
#include <functional>
#include <cstdlib>
#include <string>
#include <vector>

extern "C" {
intptr_t VR_InitInternal(EVRInitError *peError, EVRApplicationType eType);
void VR_ShutdownInternal(void);
intptr_t VR_GetGenericInterface(const char *pchInterfaceVersion, EVRInitError *peError);
const char *VR_GetVRInitErrorAsEnglishDescription(EVRInitError error);
}

static bool load_openvr_api() {
	std::vector<std::string> paths;
	if (const char *env = std::getenv("OPENVR_API_DLL")) {
		paths.push_back(env);
	}
	const char *pf = std::getenv("ProgramFiles(x86)");
	std::string base = pf ? pf : "C:\\Program Files (x86)";
	paths.push_back(base + "\\Steam\\steamapps\\common\\SteamVR\\bin\\win64\\openvr_api.dll");
	vr_bridge_gen::StubPathMap m;
	m[vr_bridge_gen::kModuleOpenvr_api] = paths;
	return vr_bridge_gen::InitializeStubs(m);
}

int main() {
	if (!load_openvr_api()) {
		std::fprintf(stderr, "vr_devices: cannot load openvr_api.dll\n");
		return 1;
	}
	EVRInitError e = EVRInitError_VRInitError_None;
	VR_InitInternal(&e, EVRApplicationType_VRApplication_Background);
	if (e != EVRInitError_VRInitError_None) {
		std::fprintf(stderr, "VR_InitInternal: %s\n", VR_GetVRInitErrorAsEnglishDescription(e));
		return 1;
	}
	std::string fntab = std::string("FnTable:") + IVRSystem_Version;
	VR_IVRSystem_FnTable *sys = (VR_IVRSystem_FnTable *)VR_GetGenericInterface(fntab.c_str(), &e);
	if (!sys) {
		std::fprintf(stderr, "no IVRSystem\n");
		return 1;
	}
	std::function<std::string(uint32_t, ETrackedDeviceProperty)> prop =
	    [&](uint32_t i, ETrackedDeviceProperty p) -> std::string {
		char buf[256] = {0};
		ETrackedPropertyError pe = ETrackedPropertyError_TrackedProp_Success;
		sys->GetStringTrackedDeviceProperty(i, p, buf, sizeof(buf), &pe);
		return buf;
	};
	TrackedDevicePose_t poses[k_unMaxTrackedDeviceCount];
	sys->GetDeviceToAbsoluteTrackingPose(ETrackingUniverseOrigin_TrackingUniverseStanding, 0.0f,
	                                     poses, k_unMaxTrackedDeviceCount);
	std::printf("idx  class serial                  model             valid  pos(x,y,z)\n");
	for (uint32_t i = 0; i < k_unMaxTrackedDeviceCount; ++i) {
		if (!sys->IsTrackedDeviceConnected(i)) {
			continue;
		}
		int cls = sys->GetTrackedDeviceClass(i);
		const HmdMatrix34_t &m = poses[i].mDeviceToAbsoluteTracking;
		std::printf("%3u  %5d %-22s  %-16s  %d    (%+.2f,%+.2f,%+.2f)\n", i, cls,
		            prop(i, ETrackedDeviceProperty_Prop_SerialNumber_String).c_str(),
		            prop(i, ETrackedDeviceProperty_Prop_ModelNumber_String).c_str(),
		            poses[i].bPoseIsValid ? 1 : 0, m.m[0][3], m.m[1][3], m.m[2][3]);
	}
	VR_ShutdownInternal();
	return 0;
}
