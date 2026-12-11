# Outfit Gallery 2.6.4 validation

Base: user-confirmed 2.6.3-stonefloor-test1, metadata 2.6.3.6. Public metadata: 2.6.4.0. Production code differs only in main.cpp version labels; tests and all assets match the confirmed base byte-for-byte. The Cinematic DoF API, PreviewFocus.h and start/close lifecycle are preserved.

The user confirmed completion and provided in-game evidence of the combined stone wall/cobblestone floor. Earlier trial evidence showed custom studio colours, independent background lighting without a backdrop, colour/preset controls and the compact lighting window. This is not exhaustive coverage of every rendering configuration or effect combination.

The public build runs 104 selected CTest checks, excluding the existing TrashVirtualPathSafety fixture. BUILD-CHECKS-2.6.4.txt records the final build/packaging result. Verify SKSE's three exports plus OutfitGallery_GetPreviewTargetV1, packed version, translation registry, source/asset parity, ZIP CRC/content and personal-data exclusion.

Most gameplay evidence is on Steam 1.6.1170. GOG remains untested and VR is unsupported. No independent in-game launch of the public-labelled rebuild is claimed. Packaging does not deploy to MO2 or publish to Nexus/GitHub.
