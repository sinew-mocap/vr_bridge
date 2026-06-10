// SPDX-License-Identifier: MIT
// Copyright (c) 2026-present K. S. Ernest (iFire) Lee
//
// vr_bridge/core — the neutral tracked-device domain.  No OpenVR, no sockets:
// just the tracker model (the NodeNumber->joint table), the 6DOF pose datagram
// the producer sends, and the wire port number.  The OpenVR adapters
// (driver_sinew, hmd_reader) translate this domain to/from SteamVR.
#pragma once
#include <stdint.h>

#define VR_NUM_TRACKERS 15
#define VR_POSE_PORT 39542  // UDP port the pose producer (viewer) sends 6DOF to

#ifdef __cplusplus
extern "C" {
#endif

// NodeNumber order (matches the /sinew joint table, SINEW_JOINT_NODE_TABLE).
extern const char *const kVrJointNames[VR_NUM_TRACKERS];

// One 6DOF pose datagram: position (metres, OpenVR space: +y up, -z forward, RH)
// + rotation quaternion.  The neutral contract the pose producer sends.
typedef struct VrTrackerPose {
	float px, py, pz;
	float qw, qx, qy, qz;
} VrTrackerPose;

#ifdef __cplusplus
}
#endif
