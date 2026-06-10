// driver_sinew — SteamVR driver presenting the sinew trackers as Vive 3.0 Pro
// trackers, fed full 6DOF poses over a local UDP socket.
//
// Loaded by vrserver; not run standalone. Builds with MinGW or MSVC: on Windows
// x64 the calling convention is unified and OpenVR's single-inheritance,
// no-virtual-destructor interfaces have a vtable slot order that matches across
// both ABIs, so a MinGW DLL is vrserver-compatible.
//
// Pose input (binary UDP on 127.0.0.1:SINEW_VR_PORT), one datagram per update:
//   uint8  jointIndex (0..NUM_TRACKERS-1)
//   float  px, py, pz            (metres, OpenVR space: +y up, -z forward, RH)
//   float  qw, qx, qy, qz        (rotation)
// The producer (sinew bridge / viz) computes positions from fused orientation +
// FK + discovered bone lengths + HMD root, and sends them here.

#include <openvr_driver.h>

#include "vr_trackers.h"  // vr_bridge/core: the neutral tracker table + 6DOF + port

#include <atomic>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>

#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")  // MinGW links ws2_32 via CMake
#endif

using namespace vr;

// The tracker model is the neutral core (vr_bridge/core/vr_trackers.h); this
// adapter just aliases the core symbols so the OpenVR code below is unchanged.
static const int NUM_TRACKERS = VR_NUM_TRACKERS;
static const uint16_t SINEW_VR_PORT = VR_POSE_PORT;
static const char *const *kJointNames = kVrJointNames;  // NodeNumber order

// Latest pose per joint, written by the UDP thread, read by RunFrame.
struct PoseSlot {
	std::atomic<bool> valid{false};
	double px{0}, py{0}, pz{0};
	double qw{1}, qx{0}, qy{0}, qz{0};
};
static PoseSlot g_slots[NUM_TRACKERS];

static DriverPose_t makePose(const PoseSlot &s) {
	DriverPose_t p = {0};
	p.poseTimeOffset = 0;
	p.qWorldFromDriverRotation = {1, 0, 0, 0};
	p.qDriverFromHeadRotation = {1, 0, 0, 0};
	if (!s.valid.load()) {
		p.poseIsValid = false;
		p.deviceIsConnected = true;
		p.result = TrackingResult_Running_OutOfRange;
		return p;
	}
	p.vecPosition[0] = s.px;
	p.vecPosition[1] = s.py;
	p.vecPosition[2] = s.pz;
	p.qRotation = {s.qw, s.qx, s.qy, s.qz};
	p.poseIsValid = true;
	p.deviceIsConnected = true;
	p.result = TrackingResult_Running_OK;
	return p;
}

// ── One tracked device = one sinew joint, looking like a Vive 3.0 tracker ────
class SinewTracker : public ITrackedDeviceServerDriver {
   public:
	explicit SinewTracker(int idx) : m_idx(idx) {
		m_serial = std::string("sinew_") + kJointNames[idx];
	}

	EVRInitError Activate(uint32_t unObjectId) override {
		m_objectId = unObjectId;
		PropertyContainerHandle_t c = VRProperties()->TrackedDeviceToPropertyContainer(unObjectId);
		// Impersonate a genuine HTC VIVE Tracker 3.0 so apps (VRChat, SteamVR
		// full-body) accept it as a real lighthouse tracker.
		VRProperties()->SetStringProperty(c, Prop_ModelNumber_String, "VIVE Tracker 3.0");
		VRProperties()->SetStringProperty(c, Prop_SerialNumber_String, m_serial.c_str());
		VRProperties()->SetStringProperty(c, Prop_ManufacturerName_String, "HTC");
		VRProperties()->SetStringProperty(c, Prop_TrackingSystemName_String, "lighthouse");
		VRProperties()->SetStringProperty(c, Prop_RenderModelName_String,
		                                  "{htc}vr_tracker_vive_3_0");
		VRProperties()->SetStringProperty(c, Prop_ControllerType_String, "vive_tracker");
		// RegisteredDeviceType follows HTC's "htc/vive_trackerLHR-xxxxxxxx" form.
		std::string regType = std::string("htc/vive_tracker") + m_serial;
		VRProperties()->SetStringProperty(c, Prop_RegisteredDeviceType_String, regType.c_str());
		VRProperties()->SetStringProperty(c, Prop_InputProfilePath_String,
		                                  "{htc}/input/vive_tracker_profile.json");
		VRProperties()->SetStringProperty(c, Prop_ResourceRoot_String, "htc");
		VRProperties()->SetInt32Property(c, Prop_DeviceClass_Int32,
		                                 TrackedDeviceClass_GenericTracker);
		VRProperties()->SetInt32Property(c, Prop_ControllerHandSelectionPriority_Int32, -1);
		VRProperties()->SetBoolProperty(c, Prop_Identifiable_Bool, false);
		VRProperties()->SetBoolProperty(c, Prop_DeviceIsWireless_Bool, true);
		VRProperties()->SetBoolProperty(c, Prop_DeviceProvidesBatteryStatus_Bool, true);
		VRProperties()->SetFloatProperty(c, Prop_DeviceBatteryPercentage_Float, 1.0f);
		return VRInitError_None;
	}
	void Deactivate() override {
		m_objectId = k_unTrackedDeviceIndexInvalid;
	}
	void EnterStandby() override {
	}
	void *GetComponent(const char * /*name*/) override {
		return nullptr;
	}
	void DebugRequest(const char * /*req*/, char *buf, uint32_t size) override {
		if (buf && size)
			buf[0] = 0;
	}
	DriverPose_t GetPose() override {
		return makePose(g_slots[m_idx]);
	}

	uint32_t objectId() const {
		return m_objectId;
	}
	const std::string &serial() const {
		return m_serial;
	}

   private:
	int m_idx;
	uint32_t m_objectId = k_unTrackedDeviceIndexInvalid;
	std::string m_serial;
};

// ── Provider: creates the trackers, runs the UDP pose listener ───────────────
class SinewProvider : public IServerTrackedDeviceProvider {
   public:
	EVRInitError Init(IVRDriverContext *ctx) override {
		VR_INIT_SERVER_DRIVER_CONTEXT(ctx);
		for (int i = 0; i < NUM_TRACKERS; ++i) {
			m_trackers[i] = new SinewTracker(i);
			VRServerDriverHost()->TrackedDeviceAdded(
			    m_trackers[i]->serial().c_str(), TrackedDeviceClass_GenericTracker, m_trackers[i]);
		}
		m_run = true;
		m_thread = std::thread(&SinewProvider::udpLoop, this);
		return VRInitError_None;
	}
	void Cleanup() override {
		m_run = false;
		if (m_thread.joinable())
			m_thread.join();
		for (int i = 0; i < NUM_TRACKERS; ++i) {
			delete m_trackers[i];
			m_trackers[i] = nullptr;
		}
		VR_CLEANUP_SERVER_DRIVER_CONTEXT();
	}
	const char *const *GetInterfaceVersions() override {
		return k_InterfaceVersions;
	}
	void RunFrame() override {
		for (int i = 0; i < NUM_TRACKERS; ++i) {
			if (m_trackers[i] && m_trackers[i]->objectId() != k_unTrackedDeviceIndexInvalid) {
				DriverPose_t p = makePose(g_slots[i]);
				VRServerDriverHost()->TrackedDevicePoseUpdated(m_trackers[i]->objectId(), p,
				                                               sizeof(DriverPose_t));
			}
		}
	}
	bool ShouldBlockStandbyMode() override {
		return false;
	}
	void EnterStandby() override {
	}
	void LeaveStandby() override {
	}

   private:
	void udpLoop() {
		WSADATA wsa;
		WSAStartup(MAKEWORD(2, 2), &wsa);
		SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
		sockaddr_in a = {};
		a.sin_family = AF_INET;
		a.sin_port = htons(SINEW_VR_PORT);
		inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
		bind(s, (sockaddr *)&a, sizeof(a));
		DWORD tv = 200;
		setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, sizeof(tv));
#pragma pack(push, 1)
		struct Msg {
			uint8_t idx;
			float px, py, pz, qw, qx, qy, qz;
		};
#pragma pack(pop)
		Msg m;
		while (m_run) {
			int n = recv(s, (char *)&m, sizeof(m), 0);
			if (n == (int)sizeof(m) && m.idx < NUM_TRACKERS) {
				PoseSlot &slot = g_slots[m.idx];
				slot.px = m.px;
				slot.py = m.py;
				slot.pz = m.pz;
				slot.qw = m.qw;
				slot.qx = m.qx;
				slot.qy = m.qy;
				slot.qz = m.qz;
				slot.valid.store(true);
			}
		}
		closesocket(s);
		WSACleanup();
	}

	SinewTracker *m_trackers[NUM_TRACKERS] = {nullptr};
	std::thread m_thread;
	std::atomic<bool> m_run{false};
};

static SinewProvider g_provider;

extern "C" __declspec(dllexport) void *HmdDriverFactory(const char *interfaceName,
                                                        int *returnCode) {
	if (std::strcmp(interfaceName, IServerTrackedDeviceProvider_Version) == 0)
		return &g_provider;
	if (returnCode)
		*returnCode = VRInitError_Init_InterfaceNotFound;
	return nullptr;
}
