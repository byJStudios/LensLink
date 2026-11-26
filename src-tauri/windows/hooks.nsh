; Registers "LensLink Camera" (the DirectShow filter in plugcam_cam.dll) after install and
; removes it before uninstall: the x64 DLL for 64-bit apps, the x86 one for 32-bit apps.
; The installer is a 32-bit process, so 64-bit regsvr32 is reached through Sysnative.

!macro PLUGCAM_REGSVR32 FLAGS
  ${If} ${FileExists} "$WINDIR\Sysnative\regsvr32.exe"
    StrCpy $R9 "$WINDIR\Sysnative\regsvr32.exe"
  ${Else}
    StrCpy $R9 "$WINDIR\System32\regsvr32.exe"
  ${EndIf}
  ExecWait '"$R9" ${FLAGS} "$INSTDIR\resources\plugcam_cam.dll"'
  ${If} ${FileExists} "$WINDIR\SysWOW64\regsvr32.exe"
    ExecWait '"$WINDIR\SysWOW64\regsvr32.exe" ${FLAGS} "$INSTDIR\resources\x86\plugcam_cam.dll"'
  ${EndIf}
!macroend

; A video app that has the camera open keeps plugcam_cam.dll loaded, so it cannot be
; overwritten, but it can be renamed: move the old one aside and delete it now or after a reboot.
!macro PLUGCAM_MOVE_ASIDE FILE
  ${If} ${FileExists} "${FILE}"
    Delete "${FILE}.old"
    Rename "${FILE}" "${FILE}.old"
  ${EndIf}
!macroend

; The adb server Plugcam started keeps running after the app exits and holds adb.exe and its
; DLLs open. Ask it to exit; if it does not, its files are moved aside like the camera DLL.
!macro PLUGCAM_STOP_ADB
  ; Do not stop a shared ADB server used by other applications.
  !insertmacro PLUGCAM_MOVE_ASIDE "$INSTDIR\resources\adb.exe"
  !insertmacro PLUGCAM_MOVE_ASIDE "$INSTDIR\resources\AdbWinApi.dll"
  !insertmacro PLUGCAM_MOVE_ASIDE "$INSTDIR\resources\AdbWinUsbApi.dll"
!macroend

!macro PLUGCAM_DELETE_OLD
  Delete /REBOOTOK "$INSTDIR\resources\LensLinkMediaSource.dll.old"
  Delete /REBOOTOK "$INSTDIR\resources\plugcam_cam.dll.old"
  Delete /REBOOTOK "$INSTDIR\resources\x86\plugcam_cam.dll.old"
  Delete /REBOOTOK "$INSTDIR\resources\adb.exe.old"
  Delete /REBOOTOK "$INSTDIR\resources\AdbWinApi.dll.old"
  Delete /REBOOTOK "$INSTDIR\resources\AdbWinUsbApi.dll.old"
!macroend


; Native Media Foundation source is a regular COM in-process server, not a kernel driver.
; Use the installed protected Program Files path. Do not remove any unrelated COM class.
!macro LENSLINK_MF_REGISTER
  SetRegView 64
  ClearErrors
  WriteRegStr HKLM "Software\Classes\CLSID\{C21E8B73-D1C6-4D65-9F3F-823B04F6CCB1}" "" "LensLink Media Foundation source"
  WriteRegStr HKLM "Software\Classes\CLSID\{C21E8B73-D1C6-4D65-9F3F-823B04F6CCB1}\InprocServer32" "" "$INSTDIR\resources\LensLinkMediaSource.dll"
  WriteRegStr HKLM "Software\Classes\CLSID\{C21E8B73-D1C6-4D65-9F3F-823B04F6CCB1}\InprocServer32" "ThreadingModel" "Both"
  ${If} ${Errors}
    DetailPrint "LensLink Media Foundation registration failed; DirectShow may still be available."
  ${EndIf}
  SetRegView 64
!macroend

!macro LENSLINK_MF_UNREGISTER
  SetRegView 64
  ReadRegStr $R8 HKLM "Software\Classes\CLSID\{C21E8B73-D1C6-4D65-9F3F-823B04F6CCB1}\InprocServer32" ""
  ${If} $R8 == "$INSTDIR\resources\LensLinkMediaSource.dll"
    DeleteRegKey HKLM "Software\Classes\CLSID\{C21E8B73-D1C6-4D65-9F3F-823B04F6CCB1}"
  ${EndIf}
  SetRegView 64
!macroend

!macro NSIS_HOOK_PREINSTALL
  !insertmacro PLUGCAM_STOP_ADB
  !insertmacro PLUGCAM_MOVE_ASIDE "$INSTDIR\resources\plugcam_cam.dll"
  !insertmacro PLUGCAM_MOVE_ASIDE "$INSTDIR\resources\x86\plugcam_cam.dll"
  !insertmacro PLUGCAM_MOVE_ASIDE "$INSTDIR\resources\LensLinkMediaSource.dll"
!macroend

!macro NSIS_HOOK_POSTINSTALL
  !insertmacro PLUGCAM_REGSVR32 "/s"
  !insertmacro LENSLINK_MF_REGISTER
  !insertmacro PLUGCAM_DELETE_OLD
!macroend

!macro NSIS_HOOK_PREUNINSTALL
  !insertmacro LENSLINK_MF_UNREGISTER
  !insertmacro PLUGCAM_REGSVR32 "/u /s"
  !insertmacro PLUGCAM_STOP_ADB
!macroend

!macro NSIS_HOOK_POSTUNINSTALL
  !insertmacro PLUGCAM_DELETE_OLD
!macroend
