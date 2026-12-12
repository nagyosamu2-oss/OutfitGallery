# Dependencies and provenance

## Pose bookmarks and movement compatibility (2.6.5)

Pose detection/bookmarks, FNIS-list parsing, event replay, photo/tab/order storage and movement-control handoff are project implementation. They use the existing CommonLibSSE-NG declarations and the credited TDM API. Installed pose lists are read as user-provided data; no pose animation assets are redistributed. Poser Hotkeys Plus implementation is not incorporated.

OAR's animation logging was investigated during feasibility research. No OAR implementation, headers, API or DLL is incorporated into this release; the replacement-reference diagnostic uses existing CommonLib declarations. This is not a claim of a formal clean-room process. Motion Matching Locomotion implementation/API is not incorporated. Existing dependency licences and credits below remain applicable.

The implementation in `src/` and `tests/` was authored for this project with substantial AI assistance. It is provided under GPL-3.0 (`LICENSE`). No implementation code or artwork from Show Player In Inventory, Character Menu SE, or Skyrim Outfit Equipment System NG was copied into this project.

## Runtime1 instruction decoder

- `third_party/hde64/` contains Hacker Disassembler Engine 64 from MinHook (Vyacheslav Patkov; MinHook distribution by Tsuda Kageyu). It is used only to decode instruction boundaries, not to install MinHook detours. Retained BSD notices: `LICENSES/HDE64-MinHook.txt`. Upstream: <https://github.com/TsudaKageyu/minhook/tree/master/src/hde>.
- The SE/AE call identities were cross-checked against the pinned Fitting Room and Skyrim Fitting System sources recorded in `development-history/TRANSMOG-SKIN1.md`, and CommonLibSSE-NG v10.1.0. The new bounded resolver and tests are project code; no game executable or Address Library database is redistributed.

## Headgear partition restoration (2.2.2)

The scoped dismember-partition restoration in `Transmog.cpp`
was adapted with reference to Fitting Room (maartenharms), GPL-3.0,
commit `8717ae7a8fe6185a65721564bac7237ddd411f65`,
`src/BipedPost.cpp` and `src/SlotMask.h`. Source:
<https://github.com/maartenharms/fitting-room>. The restoration and this
project remain under the included GPL-3.0 license. This release restores only
head/ear partitions freed by hidden real headgear, with actor-local bounded
retries; it does not import Fitting Room's broader feature set.

## Public integration headers

Exact upstream revisions are recorded in `third_party/upstream.json`; the downloaded files are retained unmodified.

- **SmoothCamAPI.h** — mwilsnd, SkyrimSE-SmoothCam, `SmoothCam/include/SmoothCamAPI.h`. The header explicitly invites mod developers to copy the file to use the API. Only this integration header is included; the SmoothCam implementation/DLL is not redistributed.
- **TrueDirectionalMovementAPI.h** — Ersh, TrueDirectionalMovement, `src/TrueDirectionalMovementAPI.h`. The header explicitly invites mod developers to copy the file to use the API. Only this integration header is included; the TDM implementation/DLL is not redistributed. A scoped macro adapter in our source selects the Windows ANSI module-name lookup expected by the header; the upstream file is unchanged.
- **SKSEMenuFramework.h** — QTR-Modding, SKSE-Menu-Framework-3-API. LGPL-2.1, see `LICENSES/SKSEMenuFramework-API.txt`. The framework is a separate user-installed dependency and is loaded dynamically. Its source is at <https://github.com/QTR-Modding/SKSE-Menu-Framework-3>; the API source is at <https://github.com/QTR-Modding/SKSE-Menu-Framework-3-API>. This source distribution contains the complete API header used to build the plugin.

## Build dependencies

- CommonLibSSE-NG, alandtse/CommonLibSSE-NG tag v10.1.0. GPL-3.0-or-later with upstream Modding and linking exceptions. Built from unmodified official source with MSVC 19.44. See `LICENSES/CommonLibSSE-NG.txt` and `LICENSES/CommonLibSSE-NG-EXCEPTIONS.md`. <https://github.com/alandtse/CommonLibSSE-NG/releases/tag/v10.1.0>. CommonLib patch-safety support is disabled in the existing build; the transmog implementation performs its own instruction/callsite and hook-chain checks before installing its two call hooks.
- spdlog / fmt / DirectXTK / DirectXMath / rapidcsv: notices in `LICENSES/`. These are build dependencies; their corresponding license texts are retained from the installed packages.
- OpenVR headers/import library are the ones accompanying the official CommonLib v4.39.3 prebuilt bundle. They support CommonLib's multi-runtime compilation; this plugin admits the seven runtimes listed in README.md; additional targets remain untested. See `LICENSES/OpenVR.txt`.

Development testing was reported on Steam 1.5.97 and 1.6.1170, with the main feature-testing environment on 1.6.1170. See README.md for the supported-target/tested-runtime distinction. The implementation was produced with substantial AI assistance; retain this disclosure when preparing the public listing.

References:
- <https://github.com/mwilsnd/SkyrimSE-SmoothCam>
- <https://github.com/ersh1/TrueDirectionalMovement>
- <https://help.nexusmods.com/article/28-file-submission-guidelines>

JSON persistence uses nlohmann/json (MIT); notice: LICENSES/nlohmann-json.txt.


## 2.1.0 equipment tools
Random try-on, part customization, inventory acquisition, name matching and their tests are project code produced with substantial AI assistance. The archive contains no third-party outfit meshes or textures, plugin records, generated user photos, or third-party item-menu implementation. This release adds its own original studio backdrop mesh and constant textures.

## Optional PNG Icon Injector standard assets

This package ships no SkyUI, Psychosteve or PNG Icon Injector artwork.
It optionally reads the user's installed SVG/PNG files at
Data/Interface/PNGIconInjector/base/. PNG Icon Injector must be installed/enabled
separately for those files to be available; no DLL or asset pack is redistributed.
No PNGII API or implementation code is used. Credit: rijosan, SVG and PNG Icon Injector:
https://www.nexusmods.com/skyrimspecialedition/mods/196710
Local raster exports used by earlier appearance trials are excluded from both archives.

## NanoSVG

The SVG parser/rasterizer by Mikko Mononen is bundled under its zlib-style notice
(LICENSES/NanoSVG.txt), with notices retained in both headers. Exact copies come
from Wheeler commit 5124a10a24a841886fa3a16510764325f37c69f8,
src/include/lib/nanosvg.h and nanosvgrast.h. File hashes are retained in
third_party/nanosvg/provenance.json. No changes to these copied headers.
The bounded in-memory loading, centering, texture creation and optional selection
code are Outfit Gallery code. No extracted artwork or conversion output is distributed.

## Hand-specific spell unequip

The engine wrapper signature and SE/AE Address Library pair (37947,38903)
were cross-checked against dTry's Wheeler, BSD-3-Clause, commit
5124a10a24a841886fa3a16510764325f37c69f8,
`src/bin/Utilities/Utils.cpp`, `Utils::Slot::UnEquipSpell`.
Source: https://github.com/D7ry/wheeler/blob/5124a10a24a841886fa3a16510764325f37c69f8/src/bin/Utilities/Utils.cpp
Retained license: `LICENSES/Wheeler-BSD-3-Clause.txt`.
The scoped wrapper uses the existing equipment manager, hand 0=left/1=right;
no dummy item, direct game-field write, spell forgetting, cast or dispel.
No dependency on Wheeler is introduced.

## World-model prototype research

See WORLD-MODEL-RESEARCH.md for primary API and implementation references. The preview modules are project-authored under the existing GPL-3.0 license; no additional source files, models or artwork from those projects are redistributed.

## Integrated photo lighting

`src/PhotoLighting.cpp`, `src/PhotoLighting.h` and `src/PhotoLightingLayout.h` are adapted from Screenshot Lighting Assistant, copyright (c) 2026 kota (@kotaSkyrim), GPL-3.0-or-later. The circular diagram and face-light controls originate from that project's UI.cpp and LightVisual.h. Original notices are retained; the full licence is `LICENSES/ScreenshotLightingAssistant-GPL-3.0.txt`.

Source: <https://github.com/Kota-NoS/ScreenshotLightingAssistant>. Gallery adds master power and independent light selections, a game-thread settings bridge, capture synchronization and a movable face-light settings window. No standalone Screenshot Lighting Assistant DLL is bundled or required.

## Integrated photo effects

`src/PhotoEffects.cpp`, `src/PhotoEffectsUI.inc`, `src/PhotoEffectMotion.h` and `src/PhotoEffectSettings.h` adapt the same project's particle runtime, controls, presets and calculations. The particle meshes and textures also originate in Screenshot Lighting Assistant. Copyright (c) 2026 kota (@kotaSkyrim), GPL-3.0-or-later. See `LICENSES/ScreenshotLightingAssistant-GPL-3.0.txt` and the original asset generator source under `development-history/ScreenshotLightingAssistant-PhotoEffects` in the source archive. Gallery uses separate asset paths and particle names; its optional ParticleWind mappings apply only to the Gallery particle systems.


## Original studio backdrop assets

Meshes/OutfitGallery/StudioBackdrop*.nif and Textures/OutfitGallery/Backdrop/*.dds are original project assets under GPL-3.0. Their generating source is included in tools/backdrop_nif_builder. No Lotus Poser files were copied, modified or redistributed. The standalone development-only mesh generator uses nifly (ousnius and contributors), GPL-3.0, revision 5504832da8009248ff68a9d306973ee1ba61a0a4: https://github.com/ousnius/nifly. See the generator README for rebuilding. No nifly library or generator executable is included in the runtime or linked into OutfitGallery.dll.

## Referenced Whiterun assets

The Whiterun city wall mesh and WRStoneFloor01 diffuse/normal textures are loaded from the user's installed game and are not redistributed. StudioStoneFloor.nif is an original collision-free plane generated by tools/backdrop_nif_builder/create_stone_floor.cpp. Custom.dds is an original immutable RGB666 colour atlas generated by create_textures.py. The independent backdrop light follows the Screenshot Lighting Assistant-derived light-registration implementation credited above.
