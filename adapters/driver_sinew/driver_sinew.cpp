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

#include "vr_trackers.h"        // vr_bridge/core: the neutral tracker table + 6DOF + port
#include "pose_source.h"        // VrPoseSource — the inbound 6DOF body-pose port
#include "tracked_device_sink.h"  // TrackedDeviceSink — the present-to-SteamVR port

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

static DriverPose_t makePose(const VrTrackerPose &s, bool valid) {
	DriverPose_t p = {0};
	p.poseTimeOffset = 0;
	p.qWorldFromDriverRotation = {1, 0, 0, 0};
	p.qDriverFromHeadRotation = {1, 0, 0, 0};
	if (!valid) {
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

// The PoseSlot doubles always hold exact float values (set from the wire floats),
// so this conversion to the neutral VrTrackerPose is lossless.
static VrTrackerPose slotToPose(const PoseSlot &s) {
	VrTrackerPose v;
	v.px = (float)s.px;
	v.py = (float)s.py;
	v.pz = (float)s.pz;
	v.qw = (float)s.qw;
	v.qx = (float)s.qx;
	v.qy = (float)s.qy;
	v.qz = (float)s.qz;
	return v;
}

// ── VrPoseSource adapter: the inbound 6DOF body-pose UDP socket ──────────────
// Pulls one datagram (jointIndex + 7 floats) off SINEW_VR_PORT and yields it as
// a neutral (joint, VrTrackerPose).  The producer (viewer) is the upstream.
struct UdpPoseSourceCtx {
	SOCKET sock;
};
static int udp_pose_next(void *ctx, int *joint, VrTrackerPose *out) {
#pragma pack(push, 1)
	struct Msg {
		uint8_t idx;
		float px, py, pz, qw, qx, qy, qz;
	};
#pragma pack(pop)
	UdpPoseSourceCtx *c = (UdpPoseSourceCtx *)ctx;
	Msg m;
	int n = recv(c->sock, (char *)&m, sizeof(m), 0);
	if (n == (int)sizeof(m) && m.idx < NUM_TRACKERS) {
		*joint = m.idx;
		out->px = m.px;
		out->py = m.py;
		out->pz = m.pz;
		out->qw = m.qw;
		out->qx = m.qx;
		out->qy = m.qy;
		out->qz = m.qz;
		return 1;
	}
	return 0;  // timeout (SO_RCVTIMEO) or short read — no pose this tick
}
static void udp_pose_close(void *) {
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
		return makePose(slotToPose(g_slots[m_idx]), g_slots[m_idx].valid.load());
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

// ── TrackedDeviceSink adapter: present a joint's 6DOF pose to SteamVR ────────
// Converts the neutral VrTrackerPose to an OpenVR DriverPose_t and pushes it
// through VRServerDriverHost.  Invalid/unactivated joints are skipped.
struct OpenVrSinkCtx {
	SinewTracker *const *trackers;
};
static void openvr_sink_update(void *ctx, int joint, const VrTrackerPose *pose, int valid) {
	OpenVrSinkCtx *c = (OpenVrSinkCtx *)ctx;
	SinewTracker *t = c->trackers[joint];
	if (!t || t->objectId() == k_unTrackedDeviceIndexInvalid) {
		return;
	}
	DriverPose_t p = makePose(*pose, valid != 0);
	VRServerDriverHost()->TrackedDevicePoseUpdated(t->objectId(), p, sizeof(DriverPose_t));
}
static void openvr_sink_close(void *) {
}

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
		OpenVrSinkCtx sinkctx{m_trackers};
		TrackedDeviceSink sink{&sinkctx, openvr_sink_update, openvr_sink_close};
		for (int i = 0; i < NUM_TRACKERS; ++i) {
			VrTrackerPose vp = slotToPose(g_slots[i]);
			sink.update(sink.ctx, i, &vp, g_slots[i].valid.load() ? 1 : 0);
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

		// Pull body poses through the VrPoseSource port and latch them per joint.
		UdpPoseSourceCtx srcctx{s};
		VrPoseSource src{&srcctx, udp_pose_next, udp_pose_close};
		int joint = 0;
		VrTrackerPose pose;
		while (m_run) {
			if (src.next(src.ctx, &joint, &pose) == 1) {
				PoseSlot &slot = g_slots[joint];
				slot.px = pose.px;
				slot.py = pose.py;
				slot.pz = pose.pz;
				slot.qw = pose.qw;
				slot.qx = pose.qx;
				slot.qy = pose.qy;
				slot.qz = pose.qz;
				slot.valid.store(true);
			}
		}
		src.close(src.ctx);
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
