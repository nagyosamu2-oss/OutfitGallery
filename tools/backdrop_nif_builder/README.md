# Original studio backdrop asset builder

`create_stone_floor` builds the original collision-free floor plane used with the
Whiterun wall. Run `create_stone_floor.exe Meshes/OutfitGallery/StudioStoneFloor.nif`.
It references the game's WRStoneFloor01 diffuse/normal textures; those Bethesda
textures are not redistributed. The generator uses the same nifly dependency.

The backdrop models and constant textures are original Outfit Gallery assets,
provided under the project's GPL-3.0 license. No Lotus Poser geometry, textures,
animation or plugin records are copied or required.

The build tool uses nifly (GPL-3.0), upstream https://github.com/ousnius/nifly,
revision `5504832da8009248ff68a9d306973ee1ba61a0a4` from the existing PyNifly
submodule checkout. This dependency is a development tool only: neither its
library nor a builder executable is linked into/distributed with OutfitGallery.dll.
Obtain that dependency to rebuild this standalone tool. Its license is in
the dependency's LICENSE file; the project also includes GPL-3.0 in LICENSE.

With MSVC and CMake, from the source root:

```
cmake -S tools/backdrop_nif_builder -B build-backdrop-assets -DNIFLY_ROOT=<nifly-source>
cmake --build build-backdrop-assets --config Release
build-backdrop-assets/Release/create_backdrop.exe Meshes/OutfitGallery/StudioBackdrop.nif
python tools/backdrop_nif_builder/create_textures.py
```

The model is Skyrim SE format (20.2.0.7, user 12, stream 100), 40 vertices,
36 triangles, two unskinned BSTriShapes. The wall is 8 m wide and 4 m high,
at local y=2 m, with a 0.6 m quarter-circle join. The flat floor is separately
hideable. The scene has no animation, collision or alpha blending. Materials
test/write depth and are double-sided, non-emissive and non-specular; they
receive scene lighting/shadows but do not cast shadows. Textures are deliberately
constant grey and flat-normal samples. Actual shading and visibility in Skyrim
must still be tested; no render-mod compatibility is guaranteed by asset read-back.


Colour variants: run create_textures.py for Grey.dds, Black.dds (#181818), Pink.dds (#EEAAB2), White.dds (#E0E0E0) and Flat_n.dds. Run the mesh generator as `create_backdrop.exe <output.nif> Black` or `... Pink` / `... White` to create StudioBackdropBlack.nif / StudioBackdropPink.nif / StudioBackdropWhite.nif with the matching diffuse path. Without the optional colour argument, the original grey output is unchanged. Each generated mesh is loaded back and its vertex/texture data checked.
