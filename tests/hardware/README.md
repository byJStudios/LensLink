# Hardware probes
Run with a real, authorized phone and LensLink streaming; do not capture personal content.
- mf-release-probe.cpp: compile with cl /EHsc /O2 /MT and link mf.lib mfplat.lib mfuuid.lib mfreadwrite.lib ole32.lib. Arguments: width height fps seconds.
- dshow-release-probe.cpp: link strmiids.lib ole32.lib oleaut32.lib; opens only LensLink Camera, receives frames for 5 seconds.
- mic-capture-check.cpp: link ole32.lib propsys.lib; only use after explicit mic activation and consent, reads numerical statistics from VB-CABLE capture endpoint, never saves PCM.
- camera-enum.cpp: link ole32.lib oleaut32.lib strmiids.lib mf.lib mfplat.lib mfuuid.lib.
A changed sampled checksum is not a guaranteed sensor frame identity; tests report valid samples, cadence and content changes separately. No images/audio are saved.
