// SPDX-License-Identifier: MIT
// Copyright (c) 2026-present K. S. Ernest (iFire) Lee
//
// HmdSource — a DRIVEN (secondary) port of the vr_bridge hexagon: a source of the
// HMD + controller 6DOF poses read back from the VR runtime.  It pairs with
// VrOscSink — the source reads the devices, the sink emits them as /vr OSC.
// Adapter (vr_bridge cluster): hmd_reader over openvr_api.dll.  (vr_devices is a
// standalone device-table diagnostic CLI, not an implementation of this port.)
// (Declared now; wired load-bearing in the ports step.)
#pragma once
#include "vr_trackers.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct HmdSource {
	void *ctx;
	// Fill `role` (a VrDeviceRole) and `out` with the next device pose this tick.
	// Returns 1 on a pose, 0 when no more devices this tick, <0 on error/disconnect.
	int (*next)(void *ctx, VrDeviceRole *role, VrTrackerPose *out);
	void (*close)(void *ctx);
} HmdSource;

#ifdef __cplusplus
}
#endif
