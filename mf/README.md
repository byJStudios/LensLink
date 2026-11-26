# LensLink Media Foundation source
Based on Microsoft Windows-Camera VirtualCamera sample, MIT license, pinned upstream commit 626f8b19c5f367602f2e89c6b314573d3776c9df.
Changes: unique COM identity, local ACL-restricted named pipe, persistent pull connection, BGR-to-NV12 direct conversion, /O2, negotiated media types and paced sample production. No phone capture or network in this component. Black frames when sender unavailable. The bridge lifetime follows the LensLink parent process. Windows 11 only; DirectShow remains supported.
Build with MSVC v143/SDK 26100 and NuGet CppWinRT 3.0.260520.1 and WIL 1.0.260126.7 (packages directory next to project). The pinned local build uses mf-camera-paced. Alpha6 source DLL SHA256: 3803A99FFAB41FC19FF388A83DCF43B0B6E1D8547230492C76F39E8FAE1F60D1

Alpha7: bridge waits up to 6 ms for a new producer frame counter and logs valid/new frames per second. No image content in diagnostic logs. The 60-FPS camera test requires the phone. The microphone helper routes raw PCM only to VB-CABLE; installation is separate.
