// SPDX-License-Identifier: MIT
// Copyright (c) 2026-present K. S. Ernest (iFire) Lee
//
// vr_bridge/ports — the cluster's DRIVEN port: how it changes the world.  It
// presents the per-joint trackers to a VR runtime.  The OpenVR adapter
// (adapters/driver_sinew) implements this; without it the cluster would change
// nothing.  (Declared now; wired load-bearing in the ports step.)
#pragma once
#include "vr_trackers.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TrackedDeviceSink {
	void *ctx;
	// Update tracked device `joint` (0..VR_NUM_TRACKERS-1) with a 6DOF pose;
	// valid=0 marks it connected-but-out-of-range.
	void (*update)(void *ctx, int joint, const VrTrackerPose *pose, int valid);
	void (*close)(void *ctx);
} TrackedDeviceSink;

#ifdef __cplusplus
}
#endif
