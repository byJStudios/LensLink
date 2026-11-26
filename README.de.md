# LensLink by JStudios

**Dein Smartphone. Deine Webcam.**

LensLink verbindet Android-Kameras über autorisiertes USB-Debugging oder verschlüsseltes kabelloses Debugging (TLS) mit Windows. Die Kamera kann über Media Foundation (Windows 11) oder DirectShow in externen Programmen genutzt werden. Die Android-App ist ein optionaler Companion für Status, Temperatur, Kamerafähigkeiten und Display-Einstellungen; die eigentliche Übertragung steuert Windows.

Unterstützt werden je nach Camera2-Fähigkeiten 720p bis 4K, 24/30/60 FPS, H.264/H.265, physische Objektive, manuelle ISO-/Belichtungs-/Fokus-/Weißabgleichsteuerung, Zoom, Bitrate, lokale Diagnose und ein optionales Mikrofon über separat installiertes VB-CABLE.

Referenzsystem: Windows 11 x64, Galaxy S25 Ultra (Android 17), USB 2.0 und TLS-WLAN. Kameraübertragung ab Android 12 (API 31); der Companion selbst unterstützt API 29+. Andere Geräte und Anwendungen sind nicht pauschal zertifiziert. Die gewählte Bildrate ist die Ziel-/Ausgabefrequenz, nicht zwingend die Anzahl unterschiedlicher Sensorframes. Insbesondere 60 FPS und dunkle Motive können Wiederholungen enthalten. Eine absolute Ende-zu-Ende-Latenz ist nicht gemessen. 4K60 ist kein zugesicherter Modus.

[Installation (DE/EN)](INSTALL.md) · [Build](BUILD.md) · [Datenschutz](SECURITY.md) · [Lizenzhinweise](THIRD_PARTY_NOTICES.md)

LensLink erweitert Plugcam, scrcpy, Softcam und das Microsoft Windows-Camera-Sample. Es ist kein vollständig unabhängig entwickeltes Produkt und keine offizielle Samsung-, Microsoft- oder Genymobile-Anwendung.
