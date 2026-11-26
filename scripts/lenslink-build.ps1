# Run in a Visual Studio Developer PowerShell (x64) after installing MSVC and Windows SDK.
param([string]$Version = '0.1.0',[string]$OutputRoot,[switch]$Online)
$ErrorActionPreference = 'Stop'
if ($Version -notmatch '^[0-9]+\.[0-9]+\.[0-9]+(?:-[a-zA-Z0-9.-]+)?$') { throw 'Invalid version' }
$root = (Resolve-Path "$PSScriptRoot\..").Path
$base = Split-Path $root
if(Test-Path "$base\tools\cargo\bin\cargo.exe"){
  $env:CARGO_HOME = "$base\tools\cargo"
  $env:RUSTUP_HOME = "$base\tools\rustup"
  $env:PATH = "$env:CARGO_HOME\bin;$env:PATH"
}
$cargoArgs=@("--locked"); if(!$Online){$cargoArgs += "--offline"}
if (-not (Get-Command link.exe -ErrorAction SilentlyContinue)) { throw 'Start an x64 Visual Studio Developer PowerShell first.' }
$downloads = [Environment]::ExpandEnvironmentVariables((Get-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\User Shell Folders').'{374DE290-123F-4565-9164-39C4925E467B}')
if (-not $downloads) { throw 'Downloads location unavailable' }
$out = if($OutputRoot){Join-Path $OutputRoot "v$Version"}else{Join-Path $downloads "JStudios\LensLink\v$Version"}
if (Test-Path $out) { throw "Output already exists: $out" }
New-Item -ItemType Directory -Force "$out\logs" | Out-Null
Start-Transcript -Path "$out\logs\build.log"
try {
  & "$PSScriptRoot\build-mf.ps1"
  & "$PSScriptRoot\vcam-build.ps1"
  if ($LASTEXITCODE -ne 0) { throw 'Virtual camera build failed' }
  $res = "$root\src-tauri\resources"
  New-Item -ItemType Directory -Force "$res\x86" | Out-Null
  Copy-Item "$root\vcam\dist\bin\x64\plugcam_cam.dll" "$res\plugcam_cam.dll" -Force
  Copy-Item "$root\vcam\dist\bin\Win32\plugcam_cam.dll" "$res\x86\plugcam_cam.dll" -Force
  Push-Location $root
  try {
    & .\node_modules\.bin\svelte-check.cmd --tsconfig ./tsconfig.json
    if ($LASTEXITCODE -ne 0) { throw 'Frontend check failed' }
    & .\node_modules\.bin\vite.cmd build
    if ($LASTEXITCODE -ne 0) { throw 'Frontend build failed' }
    Set-Location "$root\src-tauri"
    & cargo test @cargoArgs --lib
    if ($LASTEXITCODE -ne 0) { throw 'Rust tests failed' }
    & cargo build @cargoArgs --profile release-fast --features tauri/custom-protocol
    if ($LASTEXITCODE -ne 0) { throw 'Native build failed' }
  } finally { Pop-Location }
  & python "$root\scripts\collect-license-texts.py"
  if($LASTEXITCODE -ne 0){throw "License collection failed"}
  $stage = "$out\LensLink"
  New-Item -ItemType Directory -Force "$stage\resources\x86","$stage\licenses" | Out-Null
  Copy-Item "$root\src-tauri\target\release-fast\plugcam.exe" "$stage\LensLink.exe"
  foreach ($f in 'adb.exe','AdbWinApi.dll','AdbWinUsbApi.dll','plugcam_cam.dll','scrcpy-server','scrcpy-server.sha256','lenslink-mf-bridge.exe','LensLinkMediaSource.dll','lenslink-mic-render.exe') { Copy-Item "$res\$f" "$stage\resources\" }
  Copy-Item "$res\x86\plugcam_cam.dll" "$stage\resources\x86\"
  Copy-Item "$res\licenses\*" "$stage\licenses\"
  Copy-Item "$root\LICENSE" "$stage\LICENSE.txt"
  Copy-Item "$root\THIRD_PARTY_NOTICES.md" "$stage\THIRD_PARTY_NOTICES.md"
  'LensLink portable. Read INSTALL.md. Registration requires consent. Unregister both camera endpoints before deleting this folder.' | Set-Content "$stage\portable.txt" -Encoding UTF8
  if (Test-Path "$root\docs\lenslink-server") { Copy-Item "$root\docs\lenslink-server" "$stage\licenses\lenslink-server" -Recurse }
  $digest=(Get-FileHash "$res\LensLinkMediaSource.dll").Hash
  $script=[IO.File]::ReadAllText("$root\mf\register-mf.ps1").Replace('__LENSLINK_MF_SHA256__',$digest)
  [IO.File]::WriteAllText("$stage\register-mf.ps1",$script,(New-Object Text.UTF8Encoding($false)))
  Copy-Item "$root\mf\unregister-mf.ps1" "$stage\unregister-mf.ps1"
  Copy-Item "$root\INSTALL.md","$root\SECURITY.md","$root\README.md","$root\README.de.md" $stage

  Copy-Item "$root\mf\README.md" "$stage\licenses\LensLink-MF-README.md"
  Get-ChildItem $stage -File -Recurse | Get-FileHash -Algorithm SHA256 | Export-Csv "$out\SHA256.csv" -NoTypeInformation
  Write-Host "Built release candidate at $stage (hardware validation pending)"
} finally { Stop-Transcript }
