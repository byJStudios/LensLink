# Security and privacy

LensLink requires an explicitly authorized Android Debug Bridge transport. ADB grants powerful access to a device; use only a computer you trust. Wireless debugging must be paired and uses Android TLS; legacy adb tcpip/5555 is not used by LensLink. The user's ADB authorizations persist until revoked in Android. The program does not enable debugging itself.

The video and optional microphone stream are local. The Media Foundation bridge uses a local named pipe restricted to the current user, Windows FrameServer and SYSTEM; remote clients are rejected. Camera and microphone content is not recorded by LensLink. External applications can capture the virtual camera or microphone, so only grant those applications access intentionally. When there is no live sender the MF endpoint returns black frames. The optional companion has no INTERNET permission; its explicit status receiver is protected by Android's DUMP permission and does not execute remote commands. It expires its session status after 15 seconds.

No required account, telemetry, upstream automatic updater or cloud relay. Diagnostic logs are local and may contain device/network identifiers; review and redact them before sharing. Do not upload signing keys, ADB keys, local settings, private IP addresses or logs with bug reports.

Windows binaries in the initial release are unsigned. The installer registers regular COM camera components with administrator consent. VB-CABLE is an optional separate driver, obtained from its publisher. Do not bypass SmartScreen, driver-signature or Android signature enforcement.

Report a vulnerability privately through GitHub's private vulnerability reporting if enabled; otherwise contact the maintainer through the repository without posting exploitable details publicly. Include affected version and reproduction steps; never include private camera/audio data.
