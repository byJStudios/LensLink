param([string]$Sdk=$env:ANDROID_SDK_ROOT,[string]$Jdk=$env:JAVA_HOME,[string]$ReleaseKey,[string]$KeyAlias="lenslink-release",[string]$OutDir)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$base=Split-Path $root
if(!$Jdk){$Jdk="$base\tools\jdk\jdk-17.0.21.1+2"}
$env:JAVA_HOME=$Jdk
$env:Path="$env:JAVA_HOME\bin;$env:Path"
if(!$Sdk){$Sdk="$base\tools\android-sdk"}
$sdk=$Sdk
$bt="$sdk\build-tools\36.0.0"
$jar="$sdk\platforms\android-36\android.jar"
$out=if($OutDir){$OutDir}else{"$root\build"}
if(Test-Path "$out\classes.jar"){throw "Existing build output; choose a fresh OutDir"}
New-Item -ItemType Directory -Force "$out\classes","$out\dex" | Out-Null
function check { param([string]$step) if($LASTEXITCODE -ne 0){throw "$step failed ($LASTEXITCODE)"} }
& "$bt\aapt2.exe" compile --dir "$root\res" -o "$out\resources.zip"
check 'Resource compilation'
& "$bt\aapt2.exe" link -I $jar --manifest "$root\AndroidManifest.xml" -o "$out\resources.apk" "$out\resources.zip"
check 'Resource link'
& "$env:JAVA_HOME\bin\javac.exe" -encoding UTF-8 --release 8 -classpath $jar -d "$out\classes" "$root\src\dev\jstudios\lenslink\MainActivity.java"
check 'Java compile'
& "$env:JAVA_HOME\bin\jar.exe" cf "$out\classes.jar" -C "$out\classes" .
check 'Class archive'
& "$bt\d8.bat" --release --min-api 29 --lib $jar --output "$out\dex" "$out\classes.jar"
check 'DEX'
Copy-Item "$out\resources.apk" "$out\unsigned.apk" -Force
Push-Location "$out\dex"
try { & "$bt\aapt.exe" add "$out\unsigned.apk" classes.dex; check 'DEX packaging' } finally { Pop-Location }
& "$bt\zipalign.exe" -f -p 4 "$out\unsigned.apk" "$out\aligned.apk"
check 'Alignment'
if($ReleaseKey){
 if(!(Test-Path -LiteralPath $ReleaseKey)){throw 'Release signing key missing'}
 if(!$env:LENSLINK_KEY_PASS){throw 'Set LENSLINK_KEY_PASS securely in the process environment'}
 $apk="$out\LensLink-0.1.0.apk"
 & "$bt\apksigner.bat" sign --ks $ReleaseKey --ks-key-alias $KeyAlias --ks-pass env:LENSLINK_KEY_PASS --key-pass env:LENSLINK_KEY_PASS --out $apk "$out\aligned.apk"
 check 'Release signing'
}else{
 $key="$base\tools\lenslink-debug.jks"
 if(!(Test-Path $key)){
  New-Item -ItemType Directory -Force (Split-Path $key)|Out-Null
  & "$env:JAVA_HOME\bin\keytool.exe" -genkeypair -keystore $key -storepass android -keypass android -alias lenslinkdebug -keyalg RSA -keysize 2048 -validity 3650 -dname "CN=LensLink Development,O=JStudios,C=DE" -noprompt
  check 'Development key'
 }
 $apk="$out\LensLink-0.1.0-dev.apk"
 & "$bt\apksigner.bat" sign --ks $key --ks-key-alias lenslinkdebug --ks-pass pass:android --key-pass pass:android --out $apk "$out\aligned.apk"
 check 'Development signing'
}
& "$bt\apksigner.bat" verify --verbose --print-certs $apk
check 'Signature verify'
& "$bt\aapt.exe" dump badging $apk
check 'Package inspection'
Get-FileHash $apk
