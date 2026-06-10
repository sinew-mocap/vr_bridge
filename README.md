# vr_bridge — sinew-mocap

A hexagon cluster (`core/` + `ports/` + `adapters/`) of the Sinew mocap stack:
the VR PoseSink — presents the solved trackers to a VR runtime (OpenVR driver) and reads the HMD/hand poses back as OSC.

## Build

```
cmake -B build && cmake --build build
# tests: cmake -B build -DSINEW_TESTS=ON && cmake --build build && ctest --test-dir build
```

## Dependencies

See `ports/sibling-repos.txt` — clone the listed `sinew-mocap` repos side-by-side in `~/`.
