# Rebuild scrcpy 4.1 from the pinned upstream commit + full LensLink patch.
param([string]$Sdk=$env:ANDROID_SDK_ROOT,[string]$Jdk=$env:JAVA_HOME,[switch]$Stage)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$base=Split-Path $root
if(!$Sdk){$Sdk="$base\tools\android-sdk"}
if(!$Jdk){$Jdk="$base\tools\jdk\jdk-17.0.21.1+2"}
$env:JAVA_HOME=$Jdk;$env:Path="$Jdk\bin;$env:Path"
$sdk=$Sdk;$bt="$sdk\build-tools\36.0.0";$platform="$sdk\platforms\android-36"
$commit='2926c06c5dc3064ae6d8db706f1a98a37cfcf3f0'
$build="$root\server-build"
if(Test-Path $build){throw 'Move the previous server-build directory aside before rebuilding'}
New-Item -ItemType Directory $build|Out-Null
$zip="$build\upstream.zip"
curl.exe -fsSL --connect-timeout 15 --max-time 120 "https://codeload.github.com/Genymobile/scrcpy/zip/$commit" -o $zip
if($LASTEXITCODE -ne 0){throw 'Upstream download failed'}
if((Get-FileHash $zip).Hash -ne 'BE32068861CC0442483E1715B503AAA59863EA762D70C8991FA898AFF473EBEC'){throw 'Upstream archive digest mismatch'}
Expand-Archive $zip $build
$up="$build\scrcpy-$commit"
Push-Location $up
try{
 & git apply --check "$root\docs\lenslink-server\physical-camera.patch";if($LASTEXITCODE -ne 0){throw 'Patch check failed'}
 & git apply "$root\docs\lenslink-server\physical-camera.patch";if($LASTEXITCODE -ne 0){throw 'Patch failed'}
}finally{Pop-Location}
$src="$up\server\src\main";$out="$build\out"
if(Test-Path $out){throw 'Candidate output already exists'}
New-Item -ItemType Directory -Force "$out\classes","$out\gen\com\genymobile\scrcpy" | Out-Null
function check { param([string]$step) if($LASTEXITCODE -ne 0){throw "$step failed ($LASTEXITCODE)"} }
@'
package com.genymobile.scrcpy;
public final class BuildConfig {
  public static final boolean DEBUG = false;
  public static final String VERSION_NAME = "4.1";
}
'@ | Set-Content "$out\gen\com\genymobile\scrcpy\BuildConfig.java" -Encoding ASCII
Push-Location "$src\aidl"
try {
  & "$bt\aidl.exe" "-o$out\gen" ("-I"+"$src\aidl") ("$src\aidl\android\content\IOnPrimaryClipChangedListener.aidl")
  check 'AIDL clipboard'
  & "$bt\aidl.exe" "-o$out\gen" ("-I"+"$src\aidl") -p "$platform\framework.aidl" ("$src\aidl\android\view\IDisplayWindowListener.aidl")
  check 'AIDL display'
} finally {Pop-Location}
$all=@(Get-ChildItem "$src\java","$out\gen" -Recurse -Filter *.java | ForEach-Object {'"'+$_.FullName.Replace('\','/')+'"'})
$all | Set-Content "$out\javac-sources.txt" -Encoding ASCII
& "$env:JAVA_HOME\bin\javac.exe" -encoding UTF-8 -source 1.8 -target 1.8 -bootclasspath "$platform\android.jar" -cp "$bt\core-lambda-stubs.jar;$out\gen" -d "$out\classes" "@$out\javac-sources.txt"
check 'Java'
& "$env:JAVA_HOME\bin\jar.exe" cf "$out\server-classes.jar" -C "$out\classes" .
check 'JAR'
& "$bt\d8.bat" --min-api 21 --classpath "$platform\android.jar" --output "$out\classes.zip" "$out\server-classes.jar"
check 'D8'
Copy-Item "$out\classes.zip" "$out\scrcpy-server"
Get-FileHash "$out\scrcpy-server"

if($Stage){
 $dest="$root\src-tauri\resources\scrcpy-server"
 Copy-Item "$out\scrcpy-server" $dest -Force
 $digest=(Get-FileHash $dest).Hash.ToLowerInvariant()
 [IO.File]::WriteAllText("$dest.sha256","$digest *scrcpy-server"+[Environment]::NewLine,[Text.Encoding]::ASCII)
 $f="$root\src-tauri\src\scrcpy\server.rs"
 $s=[IO.File]::ReadAllText($f)
 $s=[regex]::Replace($s,'(?<=SERVER_SHA256: &str = ")[0-9a-f]{64}(?=")',$digest)
 [IO.File]::WriteAllText($f,$s,(New-Object Text.UTF8Encoding($false)))
 Write-Host "Staged server hash: $digest. Review the diff and retest before release."
}
