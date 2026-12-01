# LensLink by JStudios

[![Platform: Windows / Android](https://img.shields.io/badge/Platform-Windows%20%2F%20Android-7656b5.svg)](https://jstudios.pages.dev/projects/lenslink/)
[![Language: Rust / TypeScript / Java](https://img.shields.io/badge/Language-Rust%20%2F%20TypeScript%20%2F%20Java-b85f38.svg)](https://github.com/byJStudios/LensLink)
[![Framework: Tauri / Svelte](https://img.shields.io/badge/Framework-Tauri%20%2F%20Svelte-16889c.svg)](https://tauri.app/)
[![Version: 0.1.1](https://img.shields.io/badge/Version-0.1.1-2869ad.svg)](https://github.com/byJStudios/LensLink/releases/latest)
[![Status: Stable](https://img.shields.io/badge/Status-Stable-34841d.svg)](https://jstudios.pages.dev/projects/lenslink/)
[![License: Apache-2.0](https://img.shields.io/badge/License-Apache--2.0-356bb4.svg)](LICENSE)

**Your smartphone. Your webcam.**

LensLink turns an authorized Android phone into a local Windows webcam. Built on Plugcam, scrcpy, Softcam and Microsoft's Windows-Camera sample; extended by JStudios with physical lens selection, manual Camera2 controls, HEVC, Media Foundation, microphone routing, diagnostics and an Android companion.

[Website](https://jstudios.pages.dev/projects/lenslink/) · [Downloads](https://github.com/byJStudios/LensLink/releases/latest) · [Deutsch](README.de.md) · [Installation](INSTALL.md) · [Build](BUILD.md) · [Security and privacy](SECURITY.md) · [Changelog](CHANGELOG.md) · [Validation](docs/VALIDATION.md)

**Windows 0.1.1:** MetaClear-aligned OLED, Dark and Light themes, original animated JStudios monogram and polished native window controls. Android companion remains at 0.1.0. [Design and regression validation](docs/DESIGN-METACLEAR.md).

## Features

- USB and encrypted Android wireless debugging (TLS), automatic reconnect and USB preference.
- Camera2 logical, front/rear and compatible physical lens selection; zoom and torch where supported.
- Device-dependent 720p, 1080p, 1440p and 2160p modes at 24/30/60 FPS. Regular 4K modes are currently limited to 24/30 FPS.
- H.264 and H.265 with hardware-accelerated Windows decoding where available; configurable target bitrate.
- Capability-aware manual ISO, shutter, focus and white-balance modes.
- Windows 11 Media Foundation virtual camera and legacy DirectShow camera.
- Optional phone microphone via a separately installed VB-CABLE endpoint.
- Local diagnostics: received bitrate, processing time, relative queue delay, skipped-frame count and battery temperature.
- Optional Android companion for session status, app-local dimming, battery/thermal status and camera metadata.

## Support boundary

The validated reference is Windows 11 x64 and Samsung Galaxy S25 Ultra (Android 17), USB 2.0 and local TLS Wi-Fi. Camera streaming requires Android 12 (API 31) or later; the optional Android companion itself supports API 29+. Other devices expose different Camera2 capabilities and have not all been tested. Windows 10 DirectShow-only is best effort, not a validated support target. USB debugging requires device authorization; Wi-Fi requires Android wireless-debugging pairing. LensLink is not native USB UVC.

Frame rate selection is a requested/negotiated cadence, not a guarantee of unique sensor frames: low light, thermal limits, camera HAL, codec and consumer can introduce repeats. Absolute end-to-end latency has not been measured. Specific third-party meeting applications are not certified; choose the camera in the application and test. No cloud account, remote relay or telemetry is required.

The Windows installer is unsigned. The Android companion is optional, not the capture engine. No VB-CABLE driver is bundled. See the installation and security documents before use.

## Source and credits

Copyright and license notices for upstream components remain intact. The main Windows code is Apache-2.0; Softcam and the Microsoft sample retain their MIT licenses. Modified scrcpy 4.1 source is represented by its pinned upstream commit and the complete patch in docs/lenslink-server. See THIRD_PARTY_NOTICES.md. This is not an official product of Genymobile, Microsoft, Samsung or VB-Audio.

Made with ❤️ by Julian Schmitz from JStudios.
