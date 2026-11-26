# Run elevated, after closing LensLink and all camera consumers.
$ErrorActionPreference='Stop'
$dir=Join-Path $env:ProgramFiles 'JStudios\LensLink\MF-Portable'
$dll=Join-Path $dir 'LensLinkMediaSource.dll'
$cls='Registry::HKEY_LOCAL_MACHINE\SOFTWARE\Classes\CLSID\{C21E8B73-D1C6-4D65-9F3F-823B04F6CCB1}'
if(Test-Path $cls){
 if((Get-Item "$cls\InprocServer32").GetValue('') -ne $dll){throw 'Not a LensLink portable registration; refusing to remove it'}
 Remove-Item -LiteralPath $cls -Recurse -Force
}
foreach($file in $dll,(Join-Path $dir 'LICENSE.txt')){
 if(Test-Path -LiteralPath $file){Remove-Item -LiteralPath $file -Force}
}
if((Test-Path $dir) -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
'Portable MF registration removed. The DirectShow registration is managed separately in LensLink Settings.'
