// SPDX-License-Identifier: MIT
// Copyright (c) 2026-present K. S. Ernest (iFire) Lee
//
// VrPoseSource — a DRIVEN (secondary) port of the vr_bridge hexagon: a source of
// inbound body 6DOF poses (the producer/viewer sends them on VR_POSE_PORT 39542).
// It pairs with TrackedDeviceSink — the source feeds what the sink presents to
// SteamVR.  Adapter (vr_bridge cluster): driver_sinew's UDP-in (a recorded log in
// CI).  (Declared now; wired load-bearing in the ports step.)
#pragma once
#include "vr_trackers.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct VrPoseSource {
	void *ctx;
	// Fill `joint` (0..VR_NUM_TRACKERS-1) and `out` with the next inbound pose.
	// Returns 1 on a pose, 0 on clean end-of-stream, <0 on error/disconnect.
	int (*next)(void *ctx, int *joint, VrTrackerPose *out);
	void (*close)(void *ctx);
} VrPoseSource;

#ifdef __cplusplus
}
#endif
