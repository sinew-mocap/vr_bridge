// SPDX-License-Identifier: MIT
// Unit tests for vr_bridge/core (the neutral tracked-device domain).
#include "vr_trackers.h"

#include <cassert>
#include <cstdio>
#include <cstring>

int main() {
	assert(VR_NUM_TRACKERS == 15);
	assert(VR_POSE_PORT == 39542);
	// The NodeNumber table: first/last + all non-empty.
	assert(std::strcmp(kVrJointNames[0], "Hips") == 0);
	assert(std::strcmp(kVrJointNames[VR_NUM_TRACKERS - 1], "RightHand") == 0);
	for (int i = 0; i < VR_NUM_TRACKERS; i++) {
		assert(kVrJointNames[i] != nullptr && kVrJointNames[i][0] != '\0');
	}
	// The 6DOF pose value type.
	VrTrackerPose p = {1.f, 2.f, 3.f, 1.f, 0.f, 0.f, 0.f};
	assert(p.px == 1.f && p.qw == 1.f);
	std::puts("vr_bridge/vr_trackers: all unit tests passed");
	return 0;
}
