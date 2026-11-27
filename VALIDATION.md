# Validation — Outfit Gallery 2.3.2

Baseline: user-confirmed 2.3.2-weapon-identity-test2. Release metadata is 2.3.2.0. Release preparation changes version labels/documentation only; all other functional source, tests, default INI, translations and dependencies match the confirmed baseline.

A fresh MSVC Release build and 71 selected tests are required by the packaging gate. TrashVirtualPathSafety is excluded for its known managed-workspace fixture limitation and is not counted as passing.

The user confirmed launcher configuration, mouse/gamepad selection, pause behavior, independent missing-equipment/ammo settings, return dragging, weapon-tab cycling and main option placement. The identity-fix gameplay log demonstrated a reserved engine UID being repaired to an allocated available UID, followed by successful identity verification and reclamation. The final detailed-logging-OFF run recorded successful generation/application/reclamation without diagnostic internals or warnings/errors.

Tests cover actual ImGui launcher editor interactions, background/return drops and reordering, settings persistence and independence, ammunition limits, tab cycling, fresh generation and strict ID repair/ownership guards. Runtime-specific native factory and identity-event implementation are inherited; release preparation introduces no new hooks or engine API calls.

Gameplay evidence is from Steam 1.6.1170 with the user's installed modlist. Accepted runtimes are not all gameplay-tested, and GOG remains untested. The release-labelled DLL itself has not had a separate gameplay run. Packaging does not deploy, launch the game, change live settings, sync Git or upload.

Exports, packed metadata, object timestamps, source equality, archive bytes/CRC and previous ZIP preservation are checked. See BUILD-CHECKS-2.3.2.txt for completed results.
