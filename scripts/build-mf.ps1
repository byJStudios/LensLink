# Run in an x64 Visual Studio Developer PowerShell.
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$mf="$root\mf";$packages="$mf\packages";$res="$root\src-tauri\resources"
foreach($tool in 'cl.exe','msbuild.exe'){if(!(Get-Command $tool -ErrorAction SilentlyContinue)){throw "Missing $tool (x64 VS developer shell required)"}}
New-Item -ItemType Directory -Force $packages,"$mf\bin","$mf\obj","$res\licenses"|Out-Null
$deps=@(
 @{id='Microsoft.Windows.CppWinRT';version='3.0.260520.1';hash='D22E2E26133D63217AE26E91B1685FB024B03A508A78AF645F8347A3126C8435'},
 @{id='Microsoft.Windows.ImplementationLibrary';version='1.0.260126.7';hash='7D67BC71DD0EDC342DB44EA0334AC9B6A1776514F81694B0B5B3C7AC9D608E42'}
)
foreach($dep in $deps){
 $id=$dep.id.ToLowerInvariant();$v=$dep.version;$name="$id.$v"
 $zip="$packages\$name.zip";$dst="$packages\$($dep.id).$v"
 if(!(Test-Path $zip)){
   curl.exe -fsSL --connect-timeout 15 --max-time 120 "https://api.nuget.org/v3-flatcontainer/$id/$v/$name.nupkg" -o $zip
   if($LASTEXITCODE -ne 0){throw "NuGet download failed: $id"}
 }
 if((Get-FileHash $zip).Hash -ne $dep.hash){throw "NuGet digest mismatch: $id"}
 # Extract verified packages to an isolated build directory.
 if(!(Test-Path $dst)){Expand-Archive $zip $dst}
 Copy-Item "$dst\LICENSE" "$res\licenses\$($dep.id)-NuGet-LICENSE.txt" -Force
}
Push-Location $mf
try{
 & cl.exe /nologo /EHsc /O2 /MT /std:c++17 bridge.cpp /link mfplat.lib mfsensorgroup.lib mfuuid.lib ole32.lib advapi32.lib /OUT:bin\lenslink-mf-bridge.exe
 if($LASTEXITCODE -ne 0){throw 'Bridge build failed'}
 & cl.exe /nologo /EHsc /O2 /MT /std:c++17 mic-render.cpp /link ole32.lib propsys.lib /OUT:bin\lenslink-mic-render.exe
 if($LASTEXITCODE -ne 0){throw 'Microphone helper build failed'}
 & msbuild.exe VirtualCameraMediaSource\VirtualCameraMediaSource.vcxproj "/p:SolutionDir=$mf\" "/p:OutDir=$mf\bin\" "/p:IntDir=$mf\obj\" /p:Configuration=Release /p:Platform=x64 /m /v:minimal
 if($LASTEXITCODE -ne 0){throw 'Media source build failed'}
 foreach($f in 'lenslink-mf-bridge.exe','lenslink-mic-render.exe'){Copy-Item "$mf\bin\$f" "$res\$f" -Force}
 Copy-Item "$mf\bin\VirtualCameraMediaSource.dll" "$res\LensLinkMediaSource.dll" -Force
 Copy-Item "$mf\LICENSE" "$res\licenses\Windows-Camera-MIT.txt" -Force
 Get-FileHash "$res\lenslink-mf-bridge.exe","$res\lenslink-mic-render.exe","$res\LensLinkMediaSource.dll"
}finally{Pop-Location}
