# LensLink design alignment
Reference: byJStudios/MetaClear a608bb69d5b2e39017a77f26c5da4b02f8b8fcd5 (App.xaml, Theme.cs, WindowShell.cs, MainWindow.xaml, MainWindow.Polish.cs). Read-only. LensLink retains Tauri/Svelte/Rust, native HWND and media stack.
A: exact runtime theme tokens, persisted OLED default with Dark/Light, integrated native window controls, original terminal monogram and brand geometry provenance. Reduced motion and high contrast respected. DWM provides OS-controlled native corner clipping; CSS shell radius is 12 logical pixels and 0 maximized. OS resize/snap/drag behavior is not replaced by a custom web simulation.
B: render/interaction, camera and packaging validation to follow. No claim of release readiness before testing.

## RC.1 validation (2026-12-01, ShadeROG)
- Build: frontend checks, production Vite build, 90 regular Rust tests, 2 explicitly run ignored benchmarks and 3 recorded stream fixture tests passed. NSIS build passed; 33 staged files verified. Ten media resources are byte-identical to stable 0.1.0; Android source unchanged.
- Actual HWND renders visually inspected: OLED, Dark, Light in normal (980 x 700 logical window) and maximized (2560-class desktop), each settings screen and opened language dropdown; minimum size 760 x 560. OS-native minimize/restore and close passed. Separate installed UI test verified the custom maximize/restore/minimize/close buttons and theme switching. The screenshot automation uses native ShowWindow for maximized states, not a simulated CSS state. CSS radius 12; OS-native DWM clipping is controlled by Windows. Native border color readback did not confirm the requested color; visible CSS border verified.
- Synthetic 1080p60: Media Foundation 360/360 valid samples at 59.99 FPS; DirectShow x64 294 and x86 293 nonuniform samples; after switching theme, same bridge instance and 240/240 MF valid samples at 59.99 FPS. VB-CABLE endpoint probe passed. This is not a real phone/audio capture test.
- Isolated NSIS installation: seven key file hashes and all three LensLink camera registrations passed. Installed app controls passed; uninstaller passed and prior registrations and settings restored.
- Pending: real phone USB/WLAN, microphone, codecs and companion end-to-end regression, owner visual approval; further physical snap/drag, reduced motion and dialog/interaction states are implemented but not all independently exercised. Existing stable release and installation retained. Not approved for stable release or website update.

## RC.1 real USB regression (2026-12-01, Galaxy S25 Ultra)
All ten previously tested capture mode combinations passed. Actual MF output, source camera ID, size, FPS and codec verified. No camera frames or audio recorded. Short smoke runs, not a repeat of the stable 90-second endurance run.

| Mode | Result |
| --- | --- |
| lens0-5-1080p60-hevc | samples=720 nonuniform=720 changed=648 elapsed_ms=12016; steady FPS=59.99 |
| lens0-5-1080p60-avc | samples=720 nonuniform=720 changed=644 elapsed_ms=12016; steady FPS=59.99 |
| lens0-7-2160p30-hevc | samples=240 nonuniform=240 changed=232 elapsed_ms=8032; steady FPS=29.99 |
| lens1-1080p30-avc | samples=120 nonuniform=120 changed=119 elapsed_ms=4000; steady FPS=29.99 |
| lens0-5-720p24-avc | samples=96 nonuniform=96 changed=95 elapsed_ms=4000; steady FPS=24.03 |
| lens0-5-720p60-hevc | samples=240 nonuniform=240 changed=216 elapsed_ms=4000; steady FPS=59.99 |
| lens0-5-1080p24-hevc | samples=96 nonuniform=96 changed=95 elapsed_ms=4000; steady FPS=24.03 |
| lens0-6-1440p24-hevc | samples=96 nonuniform=96 changed=90 elapsed_ms=4015; steady FPS=24.03 |
| lens0-7-1440p30-avc | samples=120 nonuniform=120 changed=106 elapsed_ms=4015; steady FPS=29.98 |
| lens2-2160p24-avc | samples=96 nonuniform=96 changed=90 elapsed_ms=4031; steady FPS=23.94 |

- Live main camera AVC 1080p30: 540/540 nonuniform samples, 539 changed, 30.00 FPS through all three theme switches and maximize/restore; camera server and MF bridge PIDs unchanged.
- Real DirectShow x64 and x86: 151/151 nonuniform samples each, 150 changed each.
- Real phone microphone through VB-CABLE: 142560 capture frames, 281168 nonzero samples; helper stopped after disabling. Shutdown 79 ms, no remaining media helpers.
- Existing Android companion 0.1.0 present and session broadcasts observed in Android history. APK unchanged; companion UI not independently exercised.
- WLAN and reconnect still pending: wireless debugging disabled and no TLS endpoint advertised. No insecure ADB TCP fallback used. Stable version/installation retained until remaining tests and owner acceptance.

## RC.1 real TLS WLAN regression (2026-12-01, Galaxy S25 Ultra)
- Paired TLS endpoint and matching physical USB device verified before test. WLAN selected explicitly, with USB still connected.
- Main camera AVC 1080p30: 540/540 nonuniform samples, 528 changed, 30.00 FPS through all three theme switches and maximize/restore. Camera server and MF bridge PIDs unchanged.
- Camera stopped, selected TLS transport disconnected and reconnected; restarting the camera yielded 120/120 nonuniform samples, 119 changed, 29.98 FPS. No plaintext ADB fallback.
- Companion 0.1.0 present. Camera stopped, app exited in 55 ms; no remaining MF/audio helpers. No camera or audio recordings saved.
- USB and WLAN smoke regression completed. Physical automatic USB/WLAN failover under active streaming has not been repeated on this RC.1 build; the unchanged implementation was validated in the previous stable release. Awaiting owner's visual approval before replacing stable installation or publishing a release.

## Final 0.1.1 (2026-12-01)
Owner accepted the RC design except dropdown text vertical alignment and card text spacing. Final revision fixes these using centered native customizable selects, consistent 8/12 px row padding and explicit hint insets. No media or Android code changed. Six main views, settings and opened language dropdowns in all three themes, and 760x560 minimum size rendered; inspected dropdowns and OLED main view. 95 automated checks passed, 33 staged file hashes verified. Exact final live USB build: 540/540 valid samples at 30.00 FPS through theme and maximize/restore changes; 151 and 150 valid DirectShow x64/x86 samples respectively; 142080 microphone capture frames, companion version unchanged, clean camera stop and 55 ms shutdown. Final installer exit 0, seven installed file hashes and all three camera registrations verified; installed native window actions and theme changes passed. RC real USB ten-mode and TLS WLAN/reconnect results above apply to unchanged media implementation. Automatic physical failover not repeated on this build. No new Android APK; existing 0.1.0 companion remains compatible. Windows installer unsigned.
