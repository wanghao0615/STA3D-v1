# Third-party source references

This private evaluation package includes OpenROAD, OpenSTA and supporting runtime libraries.

| Component | Source |
| --- | --- |
| OpenROAD, OpenSTA, ABC, GKlib, METIS | See [upstream versions](../docs/versions.md). The integrated build includes local modifications. |
| OR-Tools 9.14.6206 and bundled solver dependencies | [OR-Tools v9.14](https://github.com/google/or-tools/tree/v9.14), with dependency recipes under `cmake/dependencies`. The prebuilt Ubuntu archive is pinned in [dependency archives](../docs/dependency-archives.tsv). |
| Boost 1.89.0, CUDD 3.0.0, LEMON 1.3.1, spdlog 1.15.0 | Source archive URLs and SHA-256 values are listed in [dependency archives](../docs/dependency-archives.tsv). |
| Ubuntu runtime libraries | [Ubuntu 22.04 package archive](https://archive.ubuntu.com/ubuntu/). |

OpenSTA's GPL text and the OpenROAD BSD notice accompany the library. Individual source files and bundled dependencies carry their own notices. Before public distribution, confirm the applicable distribution terms for the integrated modules and each bundled runtime library, and make the corresponding source available with the binary.
