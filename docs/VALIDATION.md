# Reference-system validation — 0.1.0 stable

Windows 11 x64 (build 26300), Ryzen 7 7800X3D, Radeon RX 9070, Galaxy S25 Ultra / Android 17. Tests use authorized USB or TLS wireless debugging; no personal images or PCM saved.

## Final Windows binary: real Media Foundation output

| Lens | Requested mode | Codec | Valid samples | Changed samples | Measured output |
|---|---|---|---:|---:|---:|
| 0:5 | 720p24 | H.264 | 96/96 | 95 | 23.94 FPS |
| 0:5 | 720p60 | H.265 | 240/240 | 217 | 60.22 FPS |
| 0:5 | 1080p24 | H.265 | 96/96 | 95 | 24.03 FPS |
| 0:5 | 1080p60 | H.265 | 5400/5400 | 4891 | 59.99 FPS |
| 0:5 | 1080p60 | H.264 | 720/720 | 637 | 59.99 FPS |
| 0:6 | 1440p24 | H.265 | 96/96 | 92 | 24.03 FPS |
| 0:7 | 1440p30 | H.264 | 120/120 | 118 | 29.98 FPS |
| 2 | 2160p24 | H.264 | 96/96 | 94 | 24.03 FPS |
| 0:7 | 2160p30 | H.265 | 1800/1800 | 1733 | 29.73 FPS |
| 1 | 1080p30 | H.264 | 120/120 | 116 | 29.98 FPS |

90-second HEVC 1080p60 run and 60-second HEVC 4K30 run passed. Changed sampled content is a proxy, not a sensor-frame identity guarantee. The frame-pacing and bridge optimization reduces repetitions but cannot eliminate every repeat.

## Additional checks

- 89 Rust unit tests, 2 explicitly executed performance benchmarks, 3 recorded-stream integration tests: all passed; frontend type check and production build passed.
- Pinned scrcpy source rebuilt from the complete patch; resulting SHA-256 exactly matched the checked-in server.
- Final installer: installed resources and all three COM registrations verified; installed MF 1080p30: 150/150 valid samples, 149 changed, 29.99 FPS. x64 and x86 DirectShow probes received 152 valid samples each over five seconds.
- Installed microphone: 142,080 capture frames over three seconds, nonzero audio samples; only numerical statistics retained, helper stopped afterwards.
- Installed shutdown 344 ms; Android camera clients empty; final uninstaller exit 0, registrations removed, prior registrations restored.
- Earlier alpha9 hardware tests on the same transport/companion code: USB unplug automatically switched to TLS WLAN (29.99 FPS, 299/299 valid); USB replug returned automatically to USB (29.99 FPS, 299/299 valid). Scoped TLS disconnect/reconnect restored the stream. Android Dozing while locked: 30.03 FPS, 299/299 valid. Live companion session status and opt-in app-local brightness 0.02/normal restoration verified.
- Earlier physical-camera tests on the same pinned server: main, 3x and 5x manual ISO/exposure/focus/WB metadata confirmed; 20 physical-lens/mode combinations verified across the S25 Ultra rear cameras. Device support gates manual controls.
- Final Android APK version 0.1.0 (versionCode 4), RSA-3072 v3 signature verified, Camera permission only; SHA-256 certificate fingerprint 5cf9455343152d4cb5061c6754a85963f5aad26e10c9a68f078d2af21f775bec. Existing development-signed companion cannot be upgraded in place (Android signature mismatch). Owner-authorized clean installation of the release APK succeeded. The installed package reported versionCode 4/versionName 0.1.0; its explicit idle status receiver returned RESULT_OK, and Windows live-session broadcasts were delivered. The integrated MF stream produced 150/150 valid samples at 29.99 FPS. Stopping the stream left no active Android camera clients; the microphone was off. The prior development app settings were removed with the old app. The exact final companion UI was not visually inspected while the device was locked; the same UI and dimming logic were validated on alpha9/Android alpha3 before the version/signing-only changes.

## Release boundaries

No absolute end-to-end latency measurement, multi-hour endurance certification or universal device/application compatibility claim. Windows binaries are unsigned; VB-CABLE is separate and not redistributed. The first stable release is scoped to the documented reference configuration and implemented feature set; broader compatibility and longer endurance testing remain ongoing validation tasks, not universal support guarantees.
