# Building Outfit Gallery 2.6.5

Use Windows x64, Visual Studio 2022 Build Tools, CMake/Ninja, and the compatible
CommonLibSSE-NG 10.1.0 source or static bundle used by this project. Do not switch
CommonLib lineage or runtime ABI as part of a release rebuild. The matching
CommonLib source archive is included at dependencies/CommonLibSSE-NG-10.1.0.zip.

Dependencies: spdlog, nlohmann-json, DirectXTK, the Windows SDK and the CommonLib
dependencies. The actual ImGui-based editor tests also need compatible Dear
ImGui sources selected with GALLERY_IMGUI_TEST_SOURCE. Public integration
headers/provenance are retained in third_party and THIRD_PARTY.md.

From a VS2022 x64 developer command prompt, configure with the paths appropriate
to your environment:

```bat
set VSLANG=1033
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_DEFAULT_CMP0141=NEW -DCMAKE_MSVC_DEBUG_INFORMATION_FORMAT=Embedded -DSKSE_SUPPORT_PATCH_SAFETY=OFF -DCOMMONLIB_SOURCE=C:/deps/CommonLibSSE-NG -DCMAKE_PREFIX_PATH=C:/deps/vcpkg-installed/x64-windows-static-md -DGALLERY_IMGUI_TEST_SOURCE=C:/deps/imgui
cmake --build build --parallel 3
ctest --test-dir build --output-on-failure
```

Alternatively use COMMONLIB_BUNDLE pointing to the matching prebuilt bundle,
instead of COMMONLIB_SOURCE. Do not set both. The project uses /Zc:preprocessor,
a game-header PCH and dynamic MSVC runtime, and links the required Windows libs.
Provide a writable TEMP for persistence tests. In the validated managed workspace,
TrashVirtualPathSafety is excluded because its junction fixture is unavailable:

```bat
ctest --test-dir build --output-on-failure -E "^TrashVirtualPathSafety$"
```

This selected run contains 90 tests. Run the junction test separately in a suitable
environment; exclusion is not a success. No software test simulates every actual
Skyrim equip event, physics combination or runtime. See VALIDATION.md.

Output is build/bin/OutfitGallery.dll. Install it and OutfitGallery.ini under
Data/SKSE/Plugins. No ESP/PEX is required. PDBs are optional debug artifacts and
are not needed in the normal runtime archive.

The accepted-runtime list in main.cpp remains intentionally restricted; compiling
with CommonLib multi-runtime headers does not enable VR. Keep native callsite,
binary-image and hook-chain checks when rebuilding.

MSVC localized /showIncludes output can prevent Ninja from recognizing header
dependencies. After changing .h/.inc files, ensure their owning .cpp files are
rebuilt and compare object timestamps, or use a fresh build directory.

Publish matching runtime and source ZIPs with the included license notices.
Exclude generated photos, user JSON, saves, local logs and build outputs.
The source archive retains previous development documents as history, rather
than presenting trial-only instructions as the current README.

NanoSVG parser/rasterizer headers are vendored in third_party/nanosvg with their license/provenance. PNGII itself and its assets are not build dependencies or redistribution contents. The optional standard SVG test uses synthetic artwork by default; installed-art checks are local-only and never packaged.


Original studio backdrop asset generators are in tools/backdrop_nif_builder. See its README for the development-only nifly dependency and rebuild commands. Runtime requires all packaged meshes/textures, not the generator executable.


Matching photo-effect generators and provenance are included in development-history/ScreenshotLightingAssistant-PhotoEffects. See THIRD_PARTY.md and LICENSES/ScreenshotLightingAssistant-GPL-3.0.txt.
