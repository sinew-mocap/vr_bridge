// hmd_reader — read the HMD 6DOF pose from SteamVR and forward it as OSC.
//
//   /vr/hmd ,fffffff  =  (x, y, z, qw, qx, qy, qz)   to 127.0.0.1:39541
//
// Connects to a running SteamVR as a background app, loads openvr_api.dll at
// runtime via the generate_stubs loader (no link-time dependency), and polls the
// HMD pose. live_body.py (--hmd) uses the head height as the bone-length scale
// anchor and to re-root the rendered body.  Coordinates are raw OpenVR
// (right-handed, +y up, -z forward); the consumer maps as needed.
//
// Build needs the fetched OpenVR headers (vr_bridge/fetch_openvr_headers.ps1).

#include "openvr_min.h"  // minimal OpenVR client decls (no Valve header)

#include "vr_bridge/adapters/gen/openvr_api_stubs.h"

// The flat VR_* entry points are #if 0'd out in openvr_capi.h (the C API expects
// you to declare/load them yourself). The generate_stubs loader defines them.
extern "C" {
intptr_t VR_InitInternal(EVRInitError *peError, EVRApplicationType eType);
void VR_ShutdownInternal(void);
intptr_t VR_GetGenericInterface(const char *pchInterfaceVersion, EVRInitError *peError);
const char *VR_GetVRInitErrorAsEnglishDescription(EVRInitError error);
}

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <cstring>
#include <string>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#endif

// ── tiny OSC encoder (big-endian) ────────────────────────────────────────────
static void osc_pad(std::vector<uint8_t> &b) {
	while (b.size() % 4 != 0) {
		b.push_back(0);
	}
}
static void osc_str(std::vector<uint8_t> &b, const char *s) {
	for (const char *p = s; *p; ++p) {
		b.push_back((uint8_t)*p);
	}
	b.push_back(0);
	osc_pad(b);
}
static void osc_f32(std::vector<uint8_t> &b, float f) {
	uint32_t u;
	std::memcpy(&u, &f, 4);
	b.push_back((u >> 24) & 0xFF);
	b.push_back((u >> 16) & 0xFF);
	b.push_back((u >> 8) & 0xFF);
	b.push_back(u & 0xFF);
}
static void osc_i32(std::vector<uint8_t> &b, int32_t v) {
	uint32_t u = (uint32_t)v;
	b.push_back((u >> 24) & 0xFF);
	b.push_back((u >> 16) & 0xFF);
	b.push_back((u >> 8) & 0xFF);
	b.push_back(u & 0xFF);
}

// ── HmdMatrix34_t (rows m[i][j]) → quaternion (w,x,y,z) ──────────────────────
static void mat_to_quat(const HmdMatrix34_t &m, float q[4]) {
	float tr = m.m[0][0] + m.m[1][1] + m.m[2][2];
	if (tr > 0.f) {
		float s = std::sqrt(tr + 1.0f) * 2.0f;
		q[0] = 0.25f * s;
		q[1] = (m.m[2][1] - m.m[1][2]) / s;
		q[2] = (m.m[0][2] - m.m[2][0]) / s;
		q[3] = (m.m[1][0] - m.m[0][1]) / s;
	} else if (m.m[0][0] > m.m[1][1] && m.m[0][0] > m.m[2][2]) {
		float s = std::sqrt(1.0f + m.m[0][0] - m.m[1][1] - m.m[2][2]) * 2.0f;
		q[0] = (m.m[2][1] - m.m[1][2]) / s;
		q[1] = 0.25f * s;
		q[2] = (m.m[0][1] + m.m[1][0]) / s;
		q[3] = (m.m[0][2] + m.m[2][0]) / s;
	} else if (m.m[1][1] > m.m[2][2]) {
		float s = std::sqrt(1.0f + m.m[1][1] - m.m[0][0] - m.m[2][2]) * 2.0f;
		q[0] = (m.m[0][2] - m.m[2][0]) / s;
		q[1] = (m.m[0][1] + m.m[1][0]) / s;
		q[2] = 0.25f * s;
		q[3] = (m.m[1][2] + m.m[2][1]) / s;
	} else {
		float s = std::sqrt(1.0f + m.m[2][2] - m.m[0][0] - m.m[1][1]) * 2.0f;
		q[0] = (m.m[1][0] - m.m[0][1]) / s;
		q[1] = (m.m[0][2] + m.m[2][0]) / s;
		q[2] = (m.m[1][2] + m.m[2][1]) / s;
		q[3] = 0.25f * s;
	}
}

static bool load_openvr_api() {
	std::vector<std::string> paths;
	if (const char *env = std::getenv("OPENVR_API_DLL")) {
		paths.push_back(env);
	}
	const char *pf = std::getenv("ProgramFiles(x86)");
	std::string base = pf ? pf : "C:\\Program Files (x86)";
	paths.push_back(base + "\\Steam\\steamapps\\common\\SteamVR\\bin\\win64\\openvr_api.dll");
	paths.push_back("openvr_api.dll");  // PATH / cwd fallback
	vr_bridge_gen::StubPathMap m;
	m[vr_bridge_gen::kModuleOpenvr_api] = paths;
	return vr_bridge_gen::InitializeStubs(m);
}

int main(int argc, char **argv) {
	int port = (argc > 1) ? atoi(argv[1]) : 39541;

	if (!load_openvr_api()) {
		std::fprintf(stderr, "hmd_reader: could not load openvr_api.dll (set OPENVR_API_DLL)\n");
		return 1;
	}
	// Overlay app type: attaches to a running/keepalive SteamVR (a Background app is refused with
	// "Not starting vrserver for background app" when vrserver is keepalive-only).
	EVRInitError e = EVRInitError_VRInitError_None;
	VR_InitInternal(&e, (EVRApplicationType)2);  // VRApplication_Overlay (not in the stub enum)
	if (e != EVRInitError_VRInitError_None) {
		std::fprintf(stderr, "hmd_reader: VR_InitInternal failed: %s\n",
		             VR_GetVRInitErrorAsEnglishDescription(e));
		return 1;
	}
	std::string fntab = std::string("FnTable:") + IVRSystem_Version;
	VR_IVRSystem_FnTable *sys = (VR_IVRSystem_FnTable *)VR_GetGenericInterface(fntab.c_str(), &e);
	if (!sys || e != EVRInitError_VRInitError_None) {
		std::fprintf(stderr, "hmd_reader: no IVRSystem (%s)\n",
		             VR_GetVRInitErrorAsEnglishDescription(e));
		VR_ShutdownInternal();
		return 1;
	}

#ifdef _WIN32
	WSADATA wsa;
	WSAStartup(MAKEWORD(2, 2), &wsa);
	SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	sockaddr_in dst{};
	dst.sin_family = AF_INET;
	dst.sin_port = htons((u_short)port);
	inet_pton(AF_INET, "127.0.0.1", &dst.sin_addr);
#endif

	std::fprintf(stderr, "hmd_reader: streaming /vr/hmd + /vr/hand/{left,right} to 127.0.0.1:%d\n",
	             port);

	std::function<void(const char *, const TrackedDevicePose_t &)> send_pose =
	    [&](const char *addr, const TrackedDevicePose_t &pose) {
		    if (!pose.bPoseIsValid) {
			    return;
		    }
		    const HmdMatrix34_t &m = pose.mDeviceToAbsoluteTracking;
		    float q[4];
		    mat_to_quat(m, q);
		    std::vector<uint8_t> b;
		    osc_str(b, addr);
		    osc_str(b, ",fffffff");
		    osc_f32(b, m.m[0][3]);  // x
		    osc_f32(b, m.m[1][3]);  // y (height)
		    osc_f32(b, m.m[2][3]);  // z
		    osc_f32(b, q[0]);
		    osc_f32(b, q[1]);
		    osc_f32(b, q[2]);
		    osc_f32(b, q[3]);
#ifdef _WIN32
		    sendto(sock, (const char *)b.data(), (int)b.size(), 0, (sockaddr *)&dst, sizeof(dst));
#endif
	    };

	TrackedDevicePose_t poses[k_unMaxTrackedDeviceCount];
	for (;;) {
		sys->GetDeviceToAbsoluteTrackingPose(ETrackingUniverseOrigin_TrackingUniverseStanding, 0.0f,
		                                     poses, k_unMaxTrackedDeviceCount);
		send_pose("/vr/hmd", poses[k_unTrackedDeviceIndex_Hmd]);
		// Hands = the VR controllers (Quest/Index/Vive wands), by role.
		TrackedDeviceIndex_t l = sys->GetTrackedDeviceIndexForControllerRole(
		    ETrackedControllerRole_TrackedControllerRole_LeftHand);
		TrackedDeviceIndex_t r = sys->GetTrackedDeviceIndexForControllerRole(
		    ETrackedControllerRole_TrackedControllerRole_RightHand);
		if (l != k_unTrackedDeviceIndexInvalid) {
			send_pose("/vr/hand/left", poses[l]);
		}
		if (r != k_unTrackedDeviceIndexInvalid) {
			send_pose("/vr/hand/right", poses[r]);
		}
		// All connected devices (HMD, controllers, trackers, base stations) so
		// the viz can draw the whole rig: /vr/device ,iifffffff = idx, class, pose.
		for (uint32_t i = 0; i < k_unMaxTrackedDeviceCount; ++i) {
			if (!sys->IsTrackedDeviceConnected(i) || !poses[i].bPoseIsValid) {
				continue;
			}
			int cls = sys->GetTrackedDeviceClass(i);
			char serial[128] = {0};  // skip our own driven trackers (driver_sinew serials "sinew_*")
			ETrackedPropertyError pe = ETrackedPropertyError_TrackedProp_Success;
			sys->GetStringTrackedDeviceProperty(i, ETrackedDeviceProperty_Prop_SerialNumber_String,
			                                    serial, sizeof serial, &pe);
			if (strncmp(serial, "sinew_", 6) == 0) {
				continue;
			}
			const HmdMatrix34_t &m = poses[i].mDeviceToAbsoluteTracking;
			float q[4];
			mat_to_quat(m, q);
			std::vector<uint8_t> b;
			osc_str(b, "/vr/device");
			osc_str(b, ",iifffffff");
			osc_i32(b, (int32_t)i);
			osc_i32(b, cls);
			osc_f32(b, m.m[0][3]);
			osc_f32(b, m.m[1][3]);
			osc_f32(b, m.m[2][3]);
			osc_f32(b, q[0]);
			osc_f32(b, q[1]);
			osc_f32(b, q[2]);
			osc_f32(b, q[3]);
#ifdef _WIN32
			sendto(sock, (const char *)b.data(), (int)b.size(), 0, (sockaddr *)&dst, sizeof(dst));
#endif
		}
#ifdef _WIN32
		Sleep(11);  // ~90 Hz
#endif
	}
	// unreachable; VR_ShutdownInternal() on real shutdown path
}
