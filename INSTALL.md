# Installation / Verwendung

## Windows (recommended / empfohlen)

1. Use the x64 installer from the matching release and verify its SHA-256 against SHA256SUMS.txt. The installer is not Authenticode-signed; do not disable SmartScreen or Windows security. If your device or policy prohibits unsigned software, do not install it.
2. Run the installer; administrator approval is required for the DirectShow and Media Foundation COM registrations. On Windows 11 the MF endpoint starts with LensLink; the classic endpoint is named LensLink Camera. Close applications using the camera before uninstall/update.
3. On Android enable Developer options and USB debugging. Connect the phone with a data-capable USB cable and approve the computer's RSA fingerprint. USB 2.0 is sufficient for the compressed stream. Select the phone and camera in LensLink and turn on the camera. Use the camera named LensLink (Windows virtual camera) in modern Windows applications, or LensLink Camera in DirectShow applications.
4. For Wi-Fi, enable Wireless debugging on Android, choose Pair device with QR code and scan the code from LensLink. Keep both devices on the same trusted local network. The application rejects legacy unencrypted TCP/5555. USB is preferred in automatic mode; a brief black interval may occur on transport changes.
5. The optional Android companion APK is not necessary for video. Install only the APK from the matching release, confirm its signature/fingerprint and grant Camera permission only if you want to inspect camera capabilities. The companion displays a local heartbeat; it does not capture or record media.
6. For microphone: independently obtain and install VB-CABLE from https://vb-audio.com/Cable/ under its license. Enable the microphone in LensLink, choose CABLE Output (VB-Audio Virtual Cable) as input in your calling application. LensLink never changes the default sound device and will not route to speakers if the cable is absent. Disable the microphone when no longer needed.

## Deutsch

Installer starten, Administratorabfrage prüfen und bestätigen. USB-Debugging am Smartphone aktivieren, Computer autorisieren, in LensLink Kamera auswählen und einschalten. Für WLAN das kabellose Debugging per QR-Code koppeln. Für das Mikrofon VB-CABLE separat installieren und CABLE Output in der Zielanwendung auswählen. Companion optional; er zeigt Status und Temperatur, steuert aber nicht den Stream. Bei gesperrtem Smartphone ist der Betrieb auf dem Referenzgerät geprüft; Hersteller können das anders begrenzen.

## Portable

Extract the entire archive into one directory. Start LensLink.exe. Register the classic camera in Settings if necessary. For native Windows 11 support use the included register-mf.ps1 from an elevated PowerShell, after checking the release hashes. Restart LensLink. Existing incompatible registrations are deliberately not overwritten. Use the included unregister-mf.ps1 only for its own portable registration, and unregister the classic camera in Settings before deleting the directory. Installer is recommended for normal use.

## Troubleshooting

- No device: use a data cable, check the RSA authorization and device USB mode. Android OEM USB drivers may be required (official manufacturer).
- No MF camera: ensure Windows 11, reinstall/repair the camera registration, restart LensLink and the consuming app. DirectShow remains a separate fallback. Avoid multiple LensLink instances.
- No picture: stop other phone camera apps, select a supported lens and use 1080p30 H.264 as a baseline. Lower bitrate on weak WLAN. H.265 decoding support varies.
- 60 FPS or 4K: select only modes exposed by the camera. Output formats can be negotiated independently by consumers; repeated frames are possible.
- Mic missing: check CABLE Input / CABLE Output, permissions and the microphone toggle. No audio is saved.
- Android signing: if you used a developer-signed build, Android may refuse a release-signed update. Uninstall that developer build first only if you accept losing its local settings. Do not bypass signature checks.
- Debugging access is powerful. Revoke USB debugging authorizations and forget wireless pairing when finished. Do not post unredacted logs.
