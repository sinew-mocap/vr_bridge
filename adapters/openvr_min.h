// Minimal, self-contained OpenVR client declarations for the sinew reader tools
// (hmd_reader, vr_devices). Hand-written so the build needs NO vendored/fetched
// Valve headers — only the few types/enums/FnTable slots actually called.
//
// The IVRSystem interface is a function-pointer table (FnTable) returned by
// VR_GetGenericInterface; slots MUST keep their exact ABI index, so unused
// entries are pointer-sized padding. Indices match IVRSystem_026.
#pragma once
#include <cstdint>

#ifdef _WIN32
#define OPENVR_FNTABLE_CALLTYPE __stdcall  // ignored on x64; kept for ABI parity
#else
#define OPENVR_FNTABLE_CALLTYPE
#endif

typedef uint32_t TrackedDeviceIndex_t;
typedef int32_t EVRInitError;
typedef int32_t EVRApplicationType;
typedef int32_t ETrackingUniverseOrigin;
typedef int32_t ETrackedControllerRole;
typedef int32_t ETrackedDeviceClass;
typedef int32_t ETrackedDeviceProperty;
typedef int32_t ETrackedPropertyError;

enum {
	EVRInitError_VRInitError_None = 0,
	ETrackedPropertyError_TrackedProp_Success = 0,
	EVRApplicationType_VRApplication_Background = 3,
	ETrackingUniverseOrigin_TrackingUniverseStanding = 1,
	ETrackedControllerRole_TrackedControllerRole_LeftHand = 1,
	ETrackedControllerRole_TrackedControllerRole_RightHand = 2,
	ETrackedDeviceClass_TrackedDeviceClass_HMD = 1,
	ETrackedDeviceClass_TrackedDeviceClass_Controller = 2,
	ETrackedDeviceClass_TrackedDeviceClass_GenericTracker = 3,
	ETrackedDeviceClass_TrackedDeviceClass_TrackingReference = 4,
	ETrackedDeviceProperty_Prop_ModelNumber_String = 1001,
	ETrackedDeviceProperty_Prop_SerialNumber_String = 1002,
	ETrackedDeviceProperty_Prop_RenderModelName_String = 1003,
	ETrackedDeviceProperty_Prop_ControllerType_String = 7000,
};

enum { k_unMaxTrackedDeviceCount = 64 };
static const uint32_t k_unTrackedDeviceIndex_Hmd = 0;
static const uint32_t k_unTrackedDeviceIndexInvalid = 0xFFFFFFFF;
static const char *IVRSystem_Version = "IVRSystem_026";

typedef struct HmdMatrix34_t {
	float m[3][4];
} HmdMatrix34_t;
typedef struct HmdVector3_t {
	float v[3];
} HmdVector3_t;
typedef struct TrackedDevicePose_t {
	HmdMatrix34_t mDeviceToAbsoluteTracking;
	HmdVector3_t vVelocity;
	HmdVector3_t vAngularVelocity;
	int32_t eTrackingResult;  // enum ETrackingResult (int-sized)
	bool bPoseIsValid;
	bool bDeviceIsConnected;
} TrackedDevicePose_t;

// IVRSystem FnTable — only the called slots carry real signatures; the rest are
// pointer-sized padding to preserve ABI offsets (IVRSystem_026).
struct VR_IVRSystem_FnTable {
	void *_pad0[12];  // slots 0..11
	void(OPENVR_FNTABLE_CALLTYPE *GetDeviceToAbsoluteTrackingPose)(ETrackingUniverseOrigin, float,
	                                                               TrackedDevicePose_t *,
	                                                               uint32_t);  // 12
	void *_pad13[5];                                                           // slots 13..17
	TrackedDeviceIndex_t(OPENVR_FNTABLE_CALLTYPE *GetTrackedDeviceIndexForControllerRole)(
	    ETrackedControllerRole);  // 18
	void *_pad19;                 // slot 19
	ETrackedDeviceClass(OPENVR_FNTABLE_CALLTYPE *GetTrackedDeviceClass)(
	    TrackedDeviceIndex_t);                                                      // 20
	bool(OPENVR_FNTABLE_CALLTYPE *IsTrackedDeviceConnected)(TrackedDeviceIndex_t);  // 21
	void *_pad22[6];                                                                // slots 22..27
	uint32_t(OPENVR_FNTABLE_CALLTYPE *GetStringTrackedDeviceProperty)(
	    TrackedDeviceIndex_t, ETrackedDeviceProperty, char *, uint32_t,
	    ETrackedPropertyError *);  // 28
};
