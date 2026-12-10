# Outfit Gallery 2.6.2 validation

Base: effects-test3, metadata 2.6.1.3. Public metadata 2.6.2.0. Production code differs only in main.cpp version labels; tests and all assets are unchanged.

User-provided gameplay evidence: stars and snow in the Gallery preview, snow/feathers in saved gallery photos, white feathers on a follower, and a report that capture, pause/resume, target switching, Gallery exit and load cleanup currently work. The user also confirmed Reset restores initial settings in effects-test3. This does not claim every effect/preset combination or rendering setup was exhaustively tested.

The public-labelled DLL is rebuilt with the 104 selected CTest checks. The existing TrashVirtualPathSafety fixture test remains excluded. BUILD-CHECKS-2.6.2.txt records the final result. Tests cover settings/reset across all types and presets, session/capture gating, backdrop lifecycle policies, feedback timing and live-ImGui editor controls. Packaging checks source/asset equality with the confirmed trial, metadata/exports, translation keys, ZIP CRC/content and user-data exclusion.

Accepted runtimes and dependencies are inherited from 2.6.1. Most gameplay evidence is on Steam 1.6.1170. No independent launch of the public-labelled DLL was performed here, and every supported runtime/modlist/HDR/upscaler setup is not covered. GOG remains untested; VR is unsupported.

Prior public 2.6.1 archives remain unchanged. Packaging does not deploy to MO2 or upload to Nexus/GitHub.
