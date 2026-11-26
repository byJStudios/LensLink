# Third-party notices

LensLink is a modified distribution of Plugcam, licensed under the Apache License 2.0 (see [LICENSE](LICENSE)). It ships with or is
built from the following third-party software. The installer puts the full license texts of the
bundled programs in its `licenses` folder.

## Bundled programs

| Component | Version | License | Source |
| --- | --- | --- | --- |
| scrcpy-server (runs on the phone, pushed over adb) | 4.1 | Apache-2.0, © Genymobile, © Romain Vimont | https://github.com/Genymobile/scrcpy |
| adb, AdbWinApi.dll, AdbWinUsbApi.dll (Android SDK Platform-Tools) | 36.0.1-13811061 (reference release) | Apache-2.0 and others, see `platform-tools-NOTICE.txt` | https://developer.android.com/tools/releases/platform-tools |
| Softcam (the virtual camera, forked as plugcam_cam.dll) | fork of 1.x | MIT, © 2020 tshino | https://github.com/tshino/softcam |

The bundled scrcpy server is modified by JStudios; source changes and the pinned upstream commit are in docs/lenslink-server. The Softcam fork changes the camera name, class ID and shared
memory names (see [vcam/PLUGCAM.md](vcam/PLUGCAM.md)).

## Additional LensLink components

| Component | Version | License | Source |
| --- | --- | --- | --- |
| Plugcam | 0.2.2, commit 4e979eadde93e9dacc0678e36ef68622fd0d2726 | Apache-2.0 | https://github.com/Qwinty/plugcam |
| Windows-Camera VirtualCamera sample | commit 626f8b19c5f367602f2e89c6b314573d3776c9df | MIT | https://github.com/microsoft/Windows-Camera |
| Windows Implementation Library (WIL) | 1.0.260126.7 | MIT | https://github.com/microsoft/wil |
| C++/WinRT | 3.0.260520.1 | MIT | https://github.com/microsoft/cppwinrt |
| Android Debug Bridge source | Platform Tools; upstream open-source components | See bundled NOTICE | https://android.googlesource.com/platform/packages/modules/adb/ |

VB-CABLE is an optional independently installed third-party product from VB-Audio. LensLink does not distribute it or modify its driver. Users must obtain it from https://vb-audio.com/Cable/ and comply with the applicable license.

The pinned Cargo.lock and pnpm-lock.yaml identify the dependency sources. License texts are included in the release's licenses directory, where available from the dependency distributions; source code for the open-source dependencies is obtainable from the listed upstream repositories and package registries.

## Exact dependency inventory

The original upstream dependency table described an older lockfile and is intentionally replaced by the current inventory. The authoritative package versions are the checked-in Cargo.lock and pnpm-lock.yaml.

Release builds generate licenses/third-party-license-texts.zip from the resolved local package distributions. INDEX.tsv lists package versions, declared licenses, upstream repository/source links and counts of separately included license/notice texts. The inventory includes build/dev and platform-specific packages as well as runtime dependencies; it is not a claim that every lockfile entry is linked into LensLink.exe. A missing standalone text entry does not imply a package is unlicensed: the package metadata and original source distribution identify its applicable terms. The root Apache-2.0 text and separate Softcam, scrcpy, Windows-Camera, C++/WinRT, WIL and Android platform-tools notices are also included.

To inspect or rebuild the inventory, resolve dependencies with the checked-in lockfiles, then run scripts/collect-license-texts.py. Exact open-source package distributions and sources can be obtained from crates.io and npm using those lockfiles. Do not remove upstream copyright or license notices.
