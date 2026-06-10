// SPDX-License-Identifier: MIT
// Copyright (c) 2026-present K. S. Ernest (iFire) Lee
//
// VrOscSink — a DRIVEN (secondary) port of the vr_bridge hexagon: a sink that
// presents the upstream HMD/controller poses to the world as /vr OSC (sent to
// 39541, e.g. /vr/hmd).  It pairs with HmdSource — what the source reads, this
// sink emits — mirroring TrackedDeviceSink on the downstream (body->VR) side.
// Adapter (vr_bridge cluster): the UDP socket (hmd_reader's OSC-out).
// (Declared now; wired load-bearing in the ports step.)
#pragma once
#include "vr_trackers.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct VrOscSink {
	void *ctx;
	// Emit `pose` for device `role`; valid=0 marks connected-but-out-of-range.
	void (*send)(void *ctx, VrDeviceRole role, const VrTrackerPose *pose, int valid);
	void (*close)(void *ctx);
} VrOscSink;

#ifdef __cplusplus
}
#endif
