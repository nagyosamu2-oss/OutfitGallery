# Outfit Gallery 2.5.0 validation

Release baseline: user-confirmed 2.4.0-photo-light-test6 (DLL 2.4.0.9). Release changes are version identifiers and documentation/packaging only. Game logic is unchanged. Equipment.cpp, ManagedItems.cpp, PortableEnchantment.cpp, EnchantmentSignature.h, SmoothCamHandshake.h, EquipmentRemovalVerification.inc, GallerySearch.h and all lighting modules must remain byte-identical to that baseline.

MSVC Release build and 94 selected tests must pass before packaging. TrashVirtualPathSafety is excluded because of the existing environment/fixture limitation, not counted passing. PE exports and DLL version 2.5.0.0 are checked, along with runtime paths, licence files, archive integrity and matching source.

Gameplay evidence: the user reported all seven initial lighting checks passed (individual controls, paused changes/saved photo, panel closing/retakes, player/followers, close/load cleanup and other-mod light preservation), then confirmed test6 was fully functional. Cleanup was externally confirmed on Skyrim 1.5.97; SmoothCam recovery on 1.6.1170 with SmoothCam 1.8.1. These reports do not establish coverage for every accepted runtime or modlist. GOG remains untested.

Outfit-name ASCII case-insensitive search is covered by automated tests; a separate explicit in-game report for search has not been recorded. Runtime documentation placement is archive-verified. The release-labelled rebuild itself is not separately launched in Skyrim here; it preserves the tested code.

The enchantment save issue is unresolved and awaiting diagnostic evidence. Diagnostic logging is retained without relaxing validation or claiming a fix. Conditional effects and other unsupported data may still prevent saving. Existing generated-item ownership/protection and serialized data formats are unchanged.
