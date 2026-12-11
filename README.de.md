<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/presentation/banner-dark.svg"><img src="docs/presentation/banner-light.svg" alt="LensLink – JStudios" width="900"></picture></p>

# LensLink by JStudios

**Dein Smartphone. Deine Webcam.**

Nutze die Kameras deines Android-Smartphones als lokale Windows-Webcam – mit direkter Objektivwahl, manueller Kamerasteuerung und Übertragung per USB oder verschlüsseltem WLAN.

**Windows v0.1.1 Stable · Android-Companion v0.1.0 · Apache-2.0**

[Downloads](https://github.com/byJStudios/LensLink/releases/latest) · [Installationsanleitung](INSTALL.md) · [Website](https://jstudios.pages.dev/projects/lenslink/) · [Changelog](CHANGELOG.md)

<p align="center"><a href="https://raw.githubusercontent.com/byJStudios/LensLink/main/docs/presentation/ll011-hero-full.jpg"><img src="docs/presentation/ll011-hero-crop.jpg" alt="LensLink – Live-Übertragung und Kameraeinstellungen" width="800"></a></p>

## Die neue Oberfläche

Die Windows-Version v0.1.1 übernimmt den freigegebenen MetaClear-Designstandard: OLED als Standard, vollständige Dark- und Light-Mode-Varianten, native Titelleiste, animiertes JStudios-Monogramm und überarbeitete Bedienelemente. Das Theme lässt sich während der Übertragung ohne Stream-Neustart wechseln. Medienengine und Android-Companion blieben unverändert.

<p align="center"><a href="https://raw.githubusercontent.com/byJStudios/LensLink/main/docs/presentation/ll011-home-full.jpg"><img src="docs/presentation/ll011-home-crop.jpg" alt="LensLink – Hauptansicht" width="800"></a></p>

## Kamera und Objektivwahl

Bei kompatiblen Smartphones lassen sich physische Objektive direkt auswählen, neben logischen Kameras und Front-/Rückkamera. Das Galaxy S25 Ultra besitzt beispielsweise vier Rückkameras. Automatische Objektivwahl, Zoom und Taschenlampe sind abhängig von den Camera2-Fähigkeiten verfügbar.

<p align="center"><a href="https://raw.githubusercontent.com/byJStudios/LensLink/main/docs/presentation/ll011-lenses-full.jpg"><img src="docs/presentation/ll011-lenses-crop.jpg" alt="Auswahl physischer Objektive" width="800"></a></p>

## Bildqualität und manuelle Steuerung

| Einstellung | Unterstützung |
| --- | --- |
| Auflösung | 720p, 1080p, 1440p, 2160p |
| Bildrate | 24/30/60 FPS je nach Gerät; regulär 4K mit 24/30 FPS |
| Codec | H.264 (AVC), H.265 (HEVC), hardwarebeschleunigte Windows-Decodierung soweit verfügbar |
| Zielbitrate | 4–60 Mbit/s |
| Kamera | ISO, Belichtungszeit, Fokus, Weißabgleich, Zoom, Taschenlampe, Drehung und Spiegelung |

<p align="center"><a href="https://raw.githubusercontent.com/byJStudios/LensLink/main/docs/presentation/ll011-controls-full.jpg"><img src="docs/presentation/ll011-controls-crop.jpg" alt="Manuelle Kamera- und Videoeinstellungen" width="800"></a></p>

## Verbindung und Windows-Integration

- **USB und WLAN:** autorisiertes USB-Debugging oder verschlüsseltes kabelloses Debugging (TLS), QR-Kopplung, automatische Wiederverbindung und USB-Priorität. Beim Wechsel auf eine bereits eingerichtete WLAN-Verbindung sind kurze Unterbrechungen möglich.
- **Virtuelle Kamera:** Media Foundation unter Windows 11 und DirectShow für x64-/x86-Anwendungen. Der Installer registriert die Kameras.
- **Android-Companion:** optional, ab Android 10 (API 29), zeigt Status, Auflösung, Codec, aktives Objektiv, Temperatur und Geräteinformationen; unterstützt app-internes Dimmen und benötigt keine Internetberechtigung. Der eigentliche Stream wird von Windows gesteuert.
- **Mikrofon:** optional über separat installiertes VB-CABLE. LensLink verändert das Standard-Audiogerät nicht und zeichnet selbst keine Kamera- oder Mikrofoninhalte auf.
- **Live-Diagnose:** empfangene Bitrate, Verarbeitungszeit, relative Warteschlangenverzögerung, übersprungene Frames und Akkutemperatur.

Keine Cloud-Konten, Relays oder Telemetrie erforderlich.

## Leistung und Validierung

Referenzsystem: Galaxy S25 Ultra (Android 17), Windows 11 x64, Ryzen 7 7800X3D, Radeon RX 9070, USB 2.0 und TLS-WLAN.

| Messung (v0.1.0) | Ergebnis |
| --- | --- |
| 1080p60 HEVC, 90 s | 59,99 FPS; 5.400/5.400 gültige Samples, 4.891 verändert (90,6 %) |
| 4K30 HEVC, 60 s | 29,73 FPS; 1.800/1.800 gültige Samples, 1.733 verändert (96,3 %) |

v0.1.1: 90 Rust-Tests, zwei Benchmarks und drei Integrationstests. Im Release Candidate wurden zehn reale Kameramodi, beide Codecs, USB/TLS-WLAN mit Reconnect, Media Foundation, DirectShow x64/x86 und das virtuelle Mikrofon geprüft. Der finale Build wurde zusätzlich mit USB-Übertragung und Mikrofon getestet; Installer und Release-Dateien wurden verifiziert. Der physische automatische USB-/WLAN-Wechsel wurde in v0.1.0 geprüft und im finalen v0.1.1 nicht erneut getestet.

Die Ausgabefrequenz ist nicht zwingend die Anzahl unterschiedlicher Sensorframes. Insbesondere bei geringer Beleuchtung oder thermischen Grenzen können Frames wiederholt werden. Die absolute Ende-zu-Ende-Latenz ist nicht gemessen; 4K60 ist kein zugesicherter Modus.

[Langzeitmessungen v0.1.0](https://github.com/byJStudios/LensLink/blob/v0.1.0/docs/VALIDATION.md) · [Design- und Regressionstests v0.1.1](docs/DESIGN-METACLEAR.md) · [Validierung](docs/VALIDATION.md)

## Downloads und Einrichtung

[Windows-Installer](https://github.com/byJStudios/LensLink/releases/download/v0.1.1/LensLink-0.1.1-x64-setup.exe) · [Portable-Version](https://github.com/byJStudios/LensLink/releases/download/v0.1.1/LensLink-0.1.1-windows-x64-portable.zip) · [Android-Companion](https://github.com/byJStudios/LensLink/releases/download/v0.1.1/LensLink-0.1.0-android.apk) · [Quellcodearchiv](https://github.com/byJStudios/LensLink/releases/download/v0.1.1/LensLink-0.1.1-source.zip) · [SHA-256-Prüfsummen](https://github.com/byJStudios/LensLink/releases/download/v0.1.1/SHA256SUMS.txt)

1. LensLink unter Windows 11 x64 installieren.
2. Auf Android 12+ USB-Debugging oder kabelloses Debugging aktivieren und den eigenen PC autorisieren.
3. Übertragung starten und LensLink als Kamera in der Windows-Anwendung auswählen.

Der Windows-Installer ist noch nicht Authenticode-signiert. Windows 10 mit DirectShow ist Best Effort; andere Geräte und Programme wurden nicht pauschal zertifiziert. LensLink ist keine native USB-UVC-Kamera.

[Installationsanleitung](INSTALL.md) · [Sicherheit und Datenschutz](SECURITY.md)

## Entwicklung und Herkunft

Die Entwicklung begann am 26. November 2026 auf Basis von Plugcam und scrcpy. v0.1.0 erschien am selben Tag, v0.1.1 am 1. Dezember 2026. Zu den JStudios-Erweiterungen gehören physische Objektivwahl, Camera2-Steuerung, HEVC, Media Foundation, automatischer Verbindungswechsel, Diagnose, Mikrofon und Android-Companion.

Rust, Tauri, Svelte und TypeScript bilden die Desktop-Anwendung. Java, Camera2 und MediaCodec übernehmen Android; C++, Direct3D, DirectShow, Media Foundation und WASAPI integrieren Bild und Ton unter Windows.

[Build](BUILD.md) · [Sicherheit](SECURITY.md) · [Changelog](CHANGELOG.md) · [Validierung](docs/VALIDATION.md)

## Lizenz

JStudios-eigener Windows-Code: [Apache-2.0](LICENSE). Plugcam 0.2.2 und scrcpy 4.1 stehen unter Apache-2.0, Softcam und Microsoft Windows-Camera Samples behalten MIT. Der modifizierte scrcpy-Quellcode ist über den fixierten Upstream-Commit und den vollständigen Patch in docs/lenslink-server nachvollziehbar. Urheberrechts- und Drittanbieterhinweise bleiben erhalten. LensLink ist kein offizielles Produkt von Genymobile, Microsoft, Samsung oder VB-Audio.

[Drittanbieter-Lizenzen](THIRD_PARTY_NOTICES.md)

Entwickelt von Julian Schmitz / JStudios.
