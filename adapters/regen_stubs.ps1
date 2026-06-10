# Regenerate the openvr_api loader from openvr_api.sigs using Chromium's
# generate_stubs.py, then post-process the output:
#   - strip __attribute__((weak)) — MinGW's linker won't pull weak definitions
#     from a static archive, so the dispatchers must be strong;
#   - normalise the generated #include separator — generate_stubs builds it with
#     os.path.join, which on Windows yields a backslash (vr_bridge/adapters/gen\...) that
#     doesn't resolve on Linux/macOS;
#   - add <stdint.h> to the header — the stubs use intptr_t (OpenVR's
#     VR_InitInternal etc. return it) but generate_stubs emits no such include;
#     Windows pulls it in transitively, Linux/macOS do not.
param([string]$GenStubs = "E:/godot/thirdparty/generate_stubs/generate_stubs.py")
$ErrorActionPreference = "Stop"
$here = $PSScriptRoot
python $GenStubs -t posix_stubs -o "$here/gen" -i "$here/gen" `
    -s openvr_api_stubs -p vr_bridge/adapters/gen "$here/openvr_api.sigs"
$cc = "$here/gen/openvr_api_stubs.cc"
(Get-Content $cc -Raw) -replace ' __attribute__\(\(weak\)\)', '' `
    -replace 'vr_bridge/adapters/gen\\openvr_api_stubs', 'vr_bridge/adapters/gen/openvr_api_stubs' | Set-Content $cc -NoNewline
$h = "$here/gen/openvr_api_stubs.h"
(Get-Content $h -Raw) -replace '(#include <vector>)', "`$1`n#include <stdint.h>" | Set-Content $h -NoNewline
Write-Output "regenerated + weak-stripped + path-normalised + stdint: $cc"
