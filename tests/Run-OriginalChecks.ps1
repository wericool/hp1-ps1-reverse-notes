param([string]$Compiler="g++", [string]$Python="python", [string]$OutputDirectory = (Join-Path ([IO.Path]::GetTempPath()) ('hp1-reference-'+[guid]::NewGuid().ToString('N'))))
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$result=[IO.Path]::GetFullPath($OutputDirectory,$PWD.Path)
if(Test-Path -LiteralPath $result){throw "Choose a fresh output directory: $result"}
$null=New-Item $result -ItemType Directory
$compilerPath=(Get-Command $Compiler -CommandType Application -ErrorAction Stop).Source
& $Python "$root/tools/build.py" --compiler $compilerPath
if($LASTEXITCODE){throw 'Build failed'}
$sources=Get-Content "$root/engine/sources.json" -Raw | ConvertFrom-Json
$rsp=Join-Path $result 'objects.rsp'
$sources | Where-Object {$_ -ne 'native-pc-main.cpp'} | ForEach-Object {'"'+(Join-Path $root "build/$_.obj").Replace('\','/')+'"'} | Set-Content -LiteralPath $rsp -Encoding utf8
foreach($name in 'check-load-menu-entry-original','check-load-menu-screen-init-original','signed-remainder-check'){
    $exe=Join-Path $result "$name.exe"
    & $compilerPath -std=c++17 -O2 -DNDEBUG -DUNICODE -D_UNICODE -DNOMINMAX -I "$root/engine/full-src" "$PSScriptRoot/native/$name.cpp" "@$rsp" -static -o $exe -lbcrypt -ld3d11 -ldxgi -ld3dcompiler -ldwrite -lwindowscodecs -lole32 -luuid -lshell32 -luser32 -lxaudio2_9
    if($LASTEXITCODE){throw "Compilation failed: $name"}
    & $exe "$root/extracted/disc/EURO1.GAM" | Tee-Object -FilePath (Join-Path $result "$name.log")
    if($LASTEXITCODE){throw "Original comparison failed: $name"}
}
