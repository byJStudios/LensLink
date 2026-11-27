# LensLink by JStudios

[![Platform: Windows / Android](https://img.shields.io/badge/Platform-Windows%20%2F%20Android-7656b5.svg)](https://jstudios.pages.dev/projects/lenslink/)
[![Language: Rust / TypeScript / Java](https://img.shields.io/badge/Language-Rust%20%2F%20TypeScript%20%2F%20Java-b85f38.svg)](https://github.com/byJStudios/LensLink)
[![Framework: Tauri / Svelte](https://img.shields.io/badge/Framework-Tauri%20%2F%20Svelte-16889c.svg)](https://tauri.app/)
[![Version: 0.1.0](https://img.shields.io/badge/Version-0.1.0-2869ad.svg)](https://github.com/byJStudios/LensLink/releases/tag/v0.1.0)
[![Status: Stable](https://img.shields.io/badge/Status-Stable-34841d.svg)](https://jstudios.pages.dev/projects/lenslink/)
[![License: Apache-2.0](https://img.shields.io/badge/License-Apache--2.0-356bb4.svg)](LICENSE)

**Dein Smartphone. Deine Webcam.**

LensLink verbindet Android-Kameras über autorisiertes USB-Debugging oder verschlüsseltes kabelloses Debugging (TLS) mit Windows. Die Kamera kann über Media Foundation (Windows 11) oder DirectShow in externen Programmen genutzt werden. Die Android-App ist ein optionaler Companion für Status, Temperatur, Kamerafähigkeiten und Display-Einstellungen; die eigentliche Übertragung steuert Windows.

Unterstützt werden je nach Camera2-Fähigkeiten 720p bis 4K, 24/30/60 FPS, H.264/H.265, physische Objektive, manuelle ISO-/Belichtungs-/Fokus-/Weißabgleichsteuerung, Zoom, Bitrate, lokale Diagnose und ein optionales Mikrofon über separat installiertes VB-CABLE.

Referenzsystem: Windows 11 x64, Galaxy S25 Ultra (Android 17), USB 2.0 und TLS-WLAN. Kameraübertragung ab Android 12 (API 31); der Companion selbst unterstützt API 29+. Andere Geräte und Anwendungen sind nicht pauschal zertifiziert. Die gewählte Bildrate ist die Ziel-/Ausgabefrequenz, nicht zwingend die Anzahl unterschiedlicher Sensorframes. Insbesondere 60 FPS und dunkle Motive können Wiederholungen enthalten. Eine absolute Ende-zu-Ende-Latenz ist nicht gemessen. 4K60 ist kein zugesicherter Modus.

[Projektseite](https://jstudios.pages.dev/projects/lenslink/) · [Downloads](https://github.com/byJStudios/LensLink/releases/tag/v0.1.0) · [Installation (DE/EN)](INSTALL.md) · [Build](BUILD.md) · [Datenschutz](SECURITY.md) · [Lizenzhinweise](THIRD_PARTY_NOTICES.md)

LensLink erweitert Plugcam, scrcpy, Softcam und das Microsoft Windows-Camera-Sample. Es ist kein vollständig unabhängig entwickeltes Produkt und keine offizielle Samsung-, Microsoft- oder Genymobile-Anwendung.
