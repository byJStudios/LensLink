# LensLink Android Companion 0.1.0

Optional local companion for LensLink Windows. Camera2 metadata and availability, Android thermal status, battery temperature and level, app-local dim/keep awake settings, USB/TLS wireless pairing guidance and a protected session-status receiver. No INTERNET permission, no background capture or recording. Windows controls the authorized scrcpy stream. API 29+, target 36. Session heartbeat expires after 15 seconds. Automatic dimming is opt-in and affects only this app window.

Validated on Galaxy S25 Ultra / Android 17: live session status, USB/Wi-Fi transition, idle state, app-local 0.02 brightness override while streaming and restoration when stopped. Capture while locked is handled by Windows/ADB, not by this companion.

See Windows INSTALL.md for the user guide and BUILD.md for building. Release signing credentials must be kept outside the repository. Development keys are not release keys.
