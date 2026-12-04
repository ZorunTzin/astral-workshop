# MapSense 2.2.14 / Workshop Loader 1.4 adaptation

Upstream: https://github.com/RuffDood/RuffnecKk-D2RLoader-Suite
Commit: aa31b9a5fd4101fba85ffb99617d88b2b93fc83c

The adjacent source ZIP includes the complete source snapshot and pinned dependencies used for the shipped DLL, including these local changes:
- Exact Loader 1.4 client unit lookup transform witness.
- Loader 1.4 Core fingerprint and audited read-only native stat/alignment contracts.
- Updated transform regression fixture. Other native contracts remain rejected.

Build with CMake >= 3.28 and Visual Studio 2019 x64: configure the extracted source, then build target ruffneckk_mapsense in Release. The tests use ruffneckk_mapsense_tests and tracked_native_transform_tests.
Shipped DLL SHA256: 2715a07609f9d2df7fd5fc046569fe6f09cf1ee3c80b0c48a2c4a765ac5e6946
Mapgen remains the previously shipped MS1v3 binary.
