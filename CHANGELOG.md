# Changelog

## 0.1.1-rc.1 — MetaClear design alignment (candidate)

- Persisted OLED, Dark and Light themes based on MetaClear a608bb69.
- Native integrated title bar and original animated JStudios LensLink monogram.
- Refined controls, layouts, diagnostics, dropdowns and accessibility states.
- No media engine or Android companion changes. Owner acceptance and regression validation required.

## 0.1.0 — first stable release

- Forked Plugcam 0.2.2; independent LensLink identity, virtual camera CLSID, local UI and diagnostics.
- Pinned modified scrcpy 4.1; physical Camera2 selection, capability-aware manual controls, per-size FPS metadata.
- H.264/H.265 decode; 24/30/60 FPS and up to 4K where supported; configurable bitrate and preview.
- Native Windows 11 Media Foundation output, direct NV12 conversion, persistent IPC and paced samples; DirectShow retained.
- TLS wireless pairing/reconnect, automatic USB preference; legacy plain ADB disabled.
- Optional microphone routed exclusively to independently installed VB-CABLE.
- Optional local Android companion with protected session heartbeat, thermal status and stream-aware app dimming.
- NSIS installation and uninstallation of both camera endpoints.

See release validation notes for actual tested configurations and limitations.
