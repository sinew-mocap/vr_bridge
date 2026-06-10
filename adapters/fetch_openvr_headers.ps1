# Fetch the OpenVR headers locally for building the SteamVR bridge.
# Valve's headers are NOT vendored in this repo (license); this downloads them
# into host/thirdparty/openvr/ (gitignored) on demand.
$ErrorActionPreference = "Stop"
$dest = Join-Path $PSScriptRoot "thirdparty\openvr"
New-Item -ItemType Directory -Force $dest | Out-Null
$ref = if ($env:OPENVR_REF) { $env:OPENVR_REF } else { "master" }
$base = "https://raw.githubusercontent.com/ValveSoftware/openvr/$ref/headers/"
foreach ($h in @("openvr_capi.h", "openvr_driver.h", "openvr.h")) {
    Invoke-WebRequest -Uri ($base + $h) -OutFile (Join-Path $dest $h) -UseBasicParsing
    Write-Output "fetched $h"
}
Write-Output "OpenVR headers in $dest (ref=$ref)"
