# Build LensLink 0.1.0

## Prerequisites
- Windows 11 x64, Visual Studio 2022 Build Tools with Desktop C++ x64/x86, v143, Windows SDK 26100.
- Rust stable (reference 1.100.0), target x86_64-pc-windows-msvc; Node.js 24, pnpm 11.14.0.
- Android SDK platform 36, Build Tools 36.0.0 and platform-tools from Google; JDK 17. Accept SDK licenses yourself. Git and Python 3.11+ for dependency license collection and optional test tooling.
- Build from x64 VS Developer PowerShell. No administrator privileges are required for compilation.

## Windows
1. Run npm exec --yes --package=pnpm@11.14.0 -- pnpm install --frozen-lockfile from this directory.
2. Run scripts/vcam-build.ps1, then scripts/stage-resources.ps1 -PlatformTools <official platform-tools directory>. The checked-in scrcpy-server resource is pinned by SHA-256; it is the modified Apache-licensed server, not a random download.
3. Run cargo fetch --locked from src-tauri to populate the Cargo cache.
4. Run scripts/lenslink-build.ps1 -Version 0.1.0 -OutputRoot <output directory>. This rebuilds MF, microphone helper, both DirectShow DLLs, checks frontend, runs locked Rust tests, builds the native binary and stages a portable tree. It downloads the two pinned NuGet packages only if absent. For a first online Cargo build pass -Online. The portable register script receives the built DLL's actual SHA-256.
5. For NSIS: copy the staged LensLink.exe to src-tauri/target/release/LensLink.exe, then from this directory run node_modules/.bin/tauri.cmd bundle --bundles nsis --ci --no-sign --no-binary-patching. The installer uses the same staged resources. Build scripts do not sign Windows binaries.
6. Run cargo test --locked --test fixtures and cargo test --locked --lib -- --ignored --nocapture for recorded upstream stream tests and the two optional performance benchmarks. The hardware probes in tests/hardware are standalone C++ programs, compiled in the x64 VS Developer shell; they save only numerical measurements.

## Rebuild modified Android camera server
Run scripts/build-server.ps1 -Sdk <SDK root> -Jdk <JDK 17 root>. It downloads the pinned upstream scrcpy v4.1 archive, verifies its digest, applies the full LensLink patch, compiles AIDL/Java/D8. To replace the checked-in resource and matching Rust hash, add -Stage; review the resulting source diff and repeat all hardware tests. Archive timestamps and toolchains can change binary bytes; this is a reproducible build procedure, not a promise of bit-for-bit reproducibility.

## Android companion
In the android/ companion directory set ANDROID_SDK_ROOT and JAVA_HOME and run scripts/build.ps1. Use a fresh -OutDir for repeated builds. By default this produces a development-signed APK; for distribution pass -ReleaseKey <private keystore> -KeyAlias <alias> with LENSLINK_KEY_PASS set in the process environment. Never commit signing keys/passwords or export local device settings. A new release signing key cannot update an unrelated development certificate.

## Release packaging
Distribute the generated NSIS installer, an optional zipped portable tree, signed companion APK, and SHA256SUMS.txt. Do not include the local toolchain, VB-CABLE, device identifiers, camera/audio samples from personal tests, logs or credentials. See THIRD_PARTY_NOTICES.md. No inherited upstream release workflow is enabled.
