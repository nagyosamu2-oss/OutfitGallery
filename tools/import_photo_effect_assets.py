from pathlib import Path
import shutil
import sys

source, target = map(Path, sys.argv[1:3])
sla = b"ScreenshotLightingAssistant\\effects"
gallery = b"OutfitGallery\\PhotoEffects\\Textures"
assert len(sla) == len(gallery)
old_prefix = b"textures\\" + sla + b"\\"
new_prefix = b"textures\\" + gallery + b"\\"
source_meshes = source / "meshes/ScreenshotLightingAssistant/effects"
source_textures = source / "textures/ScreenshotLightingAssistant/effects"
mesh_dest = target / "Meshes/OutfitGallery/PhotoEffects"
texture_dest = target / "Textures/OutfitGallery/PhotoEffects/Textures"
mesh_dest.mkdir(parents=True, exist_ok=True)
texture_dest.mkdir(parents=True, exist_ok=True)
families = {
    "luminous_motes": ("luminous_mote_twinkle_atlas.dds", 1),
    "sakura_petals": ("sakura_petal_atlas.dds", 1),
    "magic_stars": ("magic_star.dds", 1),
    "autumn_leaves": ("autumn_leaf_atlas.dds", 4),
    "white_feathers": ("white_feather_atlas.dds", 4),
    "pop_stars": ("pop_star_atlas.dds", 4),
    "snow_crystals": ("snow_crystal_atlas.dds", 4),
}
count = 0
for family, (atlas, expected_refs) in families.items():
    shutil.copyfile(source_textures / atlas, texture_dest / atlas)
    for motion in ("", "_orbit_cw", "_orbit_ccw"):
        for lifetime in (50, 75, 100, 125, 150, 175, 200):
            name = f"{family}_high{motion}_l{lifetime:03}.nif"
            content = (source_meshes / name).read_bytes()
            assert content.startswith(b"Gamebryo File Format, Version 20.2.0.7")
            assert content.count(old_prefix) == expected_refs
            assert content.count(old_prefix + atlas.encode()) == expected_refs
            # All substitutions have equal length, preserving serialized string
            # lengths and NIF block offsets. Preserve all particle settings.
            updated = content.replace(old_prefix, new_prefix).replace(b"SLA ", b"OGP ")
            assert len(updated) == len(content)
            (mesh_dest / name).write_bytes(updated)
            count += 1
            if family == "white_feathers":
                black = atlas.replace("white_", "black_")
                assert len(black) == len(atlas)
                updated = updated.replace(new_prefix + atlas.encode(), new_prefix + black.encode())
                assert updated.count(new_prefix + black.encode()) == expected_refs
                (mesh_dest / name.replace("white_", "black_")).write_bytes(updated)
                count += 1
shutil.copyfile(source_textures / "black_feather_atlas.dds", texture_dest / "black_feather_atlas.dds")
wind = target / "SKSE/Plugins/ParticleWind/OutfitGallery_PhotoEffects_NoWind.json"
wind.parent.mkdir(parents=True, exist_ok=True)
original_wind = (source / "config/ParticleWind/SLA_NoWind.json").read_text(encoding="utf-8")
wind.write_text(original_wind.replace('"SLA ', '"OGP '), encoding="utf-8", newline="\n")
assert count == 168
print(f"{count} NIF variants, {len(families) + 1} textures, ParticleWind mappings")
