# Validation — Outfit Gallery 2.3.3 final3 preparation

Baseline: user-confirmed 2.3.3-dual-generation-test1. It includes the separately
user-confirmed bound-weapon switching fix. This preparation changes version
metadata/labels and documentation only; all other implementation, tests, default
INI, translation files and dependencies are identical to that tested trial.

The user confirmed sword and dagger pair generation/reclamation, re-registration
with only one hand upgraded, and regeneration of that mixed-upgrade pair from
no owned weapons. These confirmations apply to dual-generation-test1. Source
equality is checked against that trial except version labels/metadata.

A fresh MSVC Release build and 74 selected tests are required for packaging.
TrashVirtualPathSafety remains excluded for its documented managed-workspace
fixture limitation and is not counted passing. Tests cover actual ImGui editor
help, category filtering and LB/RB, popup/binding guards, existing drag/drop,
spell/voice partial application, bound snapshot policy, pages/subkeys, B input
ownership, random automation, SVG rasterization and WARP GPU upload/readback.
The headless UI test models keyboard navigation and gamepad availability.

The user confirmed compact main/automatic shortcut UI and selected the original
Capture keys heading (hotkey-layout-test2), with keyboard disabling excluded.
Existing modifier persistence tests cover all Ctrl/Shift/Alt combinations.
The user also confirmed launcher help/tab usability in game on 2026-11-30, after
confirming switching away from summoned weapons. Earlier confirmations cover
optional PNGII icons, pages, subkeys, ordinary/transmog random automation, B
collapse, magic handling and partial-skip notifications. User confirmation is
not a claim that every edge case or supported runtime has been exercised.

Primary gameplay environment: Steam 1.6.1170. Other supported executables and
modlists were not equally tested; GOG remains untested. The final release-labelled
DLL has not received a separate gameplay run. No new functional changes were
introduced after the latest confirmed trial.

Runtime/source ZIPs exclude SkyUI/PNGII artwork, user photos/presets/live settings,
logs/saves, SMF configuration and test executables. PNG Icon Injector remains
optional and separately installed. Historical trial documentation is source-only.
Exports, packed metadata, object freshness, baseline code equality and ZIP bytes,
CRC and previous archive hashes are checked. No deployment, game launch, Git
synchronization, public upload or publication is performed by preparation.
