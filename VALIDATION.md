# Validation — Outfit Gallery 2.4.0

Baseline: OutfitGallery-2.3.3-outfit-unselect-weapons-test1, DLL metadata 2.3.9.3.
The user confirmed editor controls, history, locks, opening-state comparisons,
direct OFF, footer help and linked-weapon return in game. The gold apply-text
trial was rejected and is not included. All implementation and tests match the
confirmed baseline; only main.cpp release labels/metadata and the CMake project
version change. Documentation and packaging are updated for release.

A fresh MSVC Release build and 88 selected tests are required before packaging.
TrashVirtualPathSafety is excluded because its junction fixture is unavailable
in this managed workspace; exclusion is not a pass. Tests cover actual ImGui
editor controls and popup/input ownership, fixed history rows, photo frames,
preview and restore timing, sort/thumbnail shortcuts, lock/slot policies,
original-weapon return state, prior weapon/spell/launcher behavior and rendering.

Gameplay confirmations apply to the baseline trial, not to a separate run of
the release-labelled DLL. The primary gameplay environment is Steam 1.6.1170.
Other accepted runtimes and modlists were not equally tested. GOG and the added
1.5.97 native-hair bridge path remain gameplay-unverified. FSMP bridge checks
target exact measured 4.1.1 AVX binaries, not every FSMP build.

Packaging checks baseline source-archive bytes, unchanged implementation/tests,
default INI/assets/translations, fresh objects, SKSE exports, packed metadata,
ZIP contents/CRC and hashes of all previous archives. The runtime ZIP excludes
trial history, test binaries, user photos/presets/settings, logs, saves, SMF
configuration and third-party mod artwork. Historical notes are source-only.

This preparation does not deploy, launch Skyrim, upload, publish or sync Git.
See BUILD-CHECKS-2.4.0.txt and the external SHA256 file for the completed build
and archive checks.
