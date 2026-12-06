# Cleanup test 1 validation

Baseline: published-source Outfit Gallery 2.4.0. This test build adds cleanup
after verified equipment removal, reuses that actual removal-verification branch
in a test with game-call substitutes, and tests no cleanup during wait/failure,
one-shot cleanup, explicit ID targets, callback order and weapon-return status.
It also adds English ASCII case-insensitive Gallery outfit-name search with
mixed-case/renamed/UTF-8/empty/missing-query coverage. Runtime documentation
is packaged under Docs/OutfitGallery; source README layout stays unchanged.

The existing ManagedItems.cpp ledger, serialization, instance identity and
protection rules are byte-identical to 2.4.0. These tests do not simulate actual
Skyrim inventory events or claim to prove save/load persistence on the reporting
user's environment. 90 selected tests must pass before packaging; the existing
TrashVirtualPathSafety fixture limitation remains excluded, not counted passing.
The new DLL has not been tested in game. See BUILD-CHECKS-cleanup-test1.txt.
