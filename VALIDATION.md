# Validation — Outfit Gallery 2.3.0 r3

## Release baseline

Based on the user-confirmed badge trial (2.3.1-badge-test1), including the confirmed assignment ordering fix. The release changes only
main.cpp version/footer/log labels, the CMake project version and documentation.
All other functional source, tests, translations, integration headers,
dependencies, licenses and default INI must match the baseline byte-for-byte.
Release metadata is 2.3.0.2; the user-facing version is 2.3.0 r3.

The packaging gate requires a fresh MSVC Release build, 68 passing selected tests,
all three SKSE exports, packed version verification, object/include timestamps,
exact source-scope comparison and ZIP member-byte/CRC/hash checks. The known
TrashVirtualPathSafety junction-fixture environment limitation remains excluded;
it is not counted as passing. See BUILD-CHECKS-2.3.0-r3.txt for the completed checks.

The adopted trial adds upper-right assignment mode controls and optional automatic
source-plugin candidate sorting, default OFF, while retaining manual search.
The user reported these additions working in gameplay. The existing real ImGui
tests cover placement, automatic/manual behavior, selection-change-only discovery,
reset/OFF, persistence, lost selection and legacy six-field layout loading.
Relative to the first 2.3.0 candidate, native equipment/model/cleanup functions
remain unchanged; only the renderer-owned UI/settings and its translations/tests
were added before this release labelling step.

The user confirmed assignment lists now match the main gallery and the larger
weapon badge is easier to see. Relative to r2, only renderer ordering and badge
appearance changed in the adopted trials. Existing UI tests cover saved/unsaved
ordering and both panes; badge appearance was confirmed in the user's screenshot.
No new equipment/model/cleanup operation or save format was introduced.

## Gameplay evidence

User testing confirmed weapon/shield switching and preview, photo assignment,
duplicate individual selection, owned smithing/enchantment/charge preservation,
missing weapon/shield smithing reproduction, generated cleanup and modified-item
protection, save/restart identity, new-game set use, original-weapon return,
tabs/organizer/random filters and the final independent assignment display controls.
Earlier armor-smithing regression, bathing, tail and transmog-retention checks
are retained. This is targeted evidence, not a new exhaustive matrix of all
settings, layouts, runtimes and modlists on the release-labelled binary.

Main new-feature gameplay verification is on Skyrim 1.6.1170. Historical checks
include 1.5.97 and the 1.7.104 transmog fix; this does not establish all new 2.3.0
features on those runtimes. Other accepted targets, including GOG 1.6.1179,
have not received the same gameplay verification. VR is not supported.
The additional FSMP bridge remains limited to the measured 4.1.1 AE AVX image
on 1.6.1170, player only; unknown images disable only that additional bridge.

## Performance evidence and limits

In the latest 12 manual outfit changes, approximately 98% of the measured total
was in model-refresh calls; other work took roughly 4–18ms. Timing was collected
with detailed logging enabled and measures CPU calls, not GPU presentation.
Repeats varied substantially, including a fast second pass and slower third
pass. This does not isolate a resource-cache cause, the exact added-feature
cost, or the model-refresh coalescing change's independent speedup.
Older/newer shared-log comparisons showed no consistent large slowdown,
but are not a controlled baseline with identical per-phase instrumentation.
No comparative fastest-mod or universal speedup claim is made.

Keep the metadata read cache, diagnostic gating and narrowly-scoped existing
model-refresh coalescing. No further native model, camera or node optimization
was added for the release. Inventory/ExtraDataList caching and weakened identity
checks were not used as optimization shortcuts.

## Deferred and separate items

Custom weapon enchantment/charge reproduction and built-in wig-color sync are
not added. The old external 2.2.4 generated-item retention report remains a
separate unresolved investigation, not a claimed fix in this release.

Release preparation creates archives only. It does not deploy into MO2,
edit live user data, launch gameplay, synchronize GitHub or upload the release.
The release-labelled DLL itself has not been gameplay-tested here.
