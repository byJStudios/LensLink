# Source provenance

This repository is a clean release-source snapshot of the two independently maintained LensLink development trees. Their original local histories are retained in verified backups; this public tree intentionally excludes personal settings, test logs, build caches, signing material and the inherited upstream website/workflows.

- Windows development commit: 1809a44b22459798d399d78fe2392fb660fc70e9
- Android companion development commit: 85bb9ddccd90849e988f8b7c62b842bc89d69251
- Plugcam 0.2.2 base: 4e979eadde93e9dacc0678e36ef68622fd0d2726 (https://github.com/Qwinty/plugcam)
- scrcpy 4.1: 2926c06c5dc3064ae6d8db706f1a98a37cfcf3f0 (https://github.com/Genymobile/scrcpy)
- Microsoft Windows-Camera: 626f8b19c5f367602f2e89c6b314573d3776c9df (https://github.com/microsoft/Windows-Camera)

The original internal Rust crate name and DLL filename are preserved for build compatibility; the actual product and independent COM identities are LensLink. See BUILD.md and THIRD_PARTY_NOTICES.md. No inherited deployment or release workflow is enabled.
