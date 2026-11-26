# Run only after deciding to enable the Windows 11 Media Foundation endpoint.
# Launch this script in an elevated PowerShell. No signing/OS security changes.
$ErrorActionPreference='Stop'
$source=Join-Path $PSScriptRoot 'resources\LensLinkMediaSource.dll'
$expected='__LENSLINK_MF_SHA256__'
if((Get-FileHash $source).Hash -ne $expected){throw 'Source hash mismatch'}
$dir=Join-Path $env:ProgramFiles 'JStudios\LensLink\MF-Portable'
$dll=Join-Path $dir 'LensLinkMediaSource.dll'
$cls='Registry::HKEY_LOCAL_MACHINE\SOFTWARE\Classes\CLSID\{C21E8B73-D1C6-4D65-9F3F-823B04F6CCB1}'
if(Test-Path $cls){
    if((Get-Item "$cls\InprocServer32").GetValue('') -eq $dll -and (Get-FileHash $dll).Hash -eq $expected){
        'Already registered';exit 0
    }
    throw 'Existing registration differs; refusing overwrite'
}
if(Test-Path $dir){throw 'Existing installation directory; refusing overwrite'}
New-Item -ItemType Directory -Force $dir|Out-Null
Copy-Item $source $dll
Copy-Item (Join-Path $PSScriptRoot 'licenses\Windows-Camera-MIT.txt') (Join-Path $dir 'LICENSE.txt')
if((Get-FileHash $dll).Hash -ne $expected){throw 'Installed hash mismatch'}
try{
    New-Item -Path $cls -Value 'LensLink Media Foundation source' -Force|Out-Null
    New-Item -Path "$cls\InprocServer32" -Value $dll -Force|Out-Null
    New-ItemProperty -Path "$cls\InprocServer32" -Name ThreadingModel -Value Both -PropertyType String -Force|Out-Null
}catch{if(Test-Path $cls){Remove-Item -LiteralPath $cls -Recurse -Force};throw}
'LensLink Media Foundation source registered. Restart LensLink.'
