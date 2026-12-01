param(
    [string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '../../..')).Path,
    [Parameter(Mandatory=$true)][string]$OutputDirectory,
    [string]$PreparedExecutable,
    [string]$Compiler="g++",
    [string]$Python="python",
    [string]$CheckpointSave,
    [string]$RouteCsv,
    [switch]$TrollChase,
    [switch]$TraceDoorUse,
    [switch]$TracePlayerLedge,
    [switch]$TraceMirrorScene,
    [ValidateSet('m142-cloak85-door89','m142-ground89','m142-key82','m142-door83','m142-mirror-return')][string]$RecordedRoute,
    [ValidatePattern('^[0-9A-Fa-f]{64}$')][string]$CheckpointSha256,
    [ValidateRange(1,3600)][int]$TimeoutSeconds=1800
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path
$s=Join-Path $root 'tests/fixtures/saves'
$run=[IO.Path]::GetFullPath($OutputDirectory)
if(Test-Path -LiteralPath $run){throw 'Use a new route output directory'}
$seedHash='4809EFB576891E1F1B1B1C34BB40EBF4E88A4B27B86BC1DABFFDB1E2367D6FB8'
if($RecordedRoute -and ($TrollChase -or $RouteCsv)){throw 'RecordedRoute selects its own route and driver'}
if($TrollChase){
    $seedHash='80627b686733f16e7f5016cd144de701ddb13f12bc6173ab09279bc4518fdb35'
    if(!$CheckpointSave){$CheckpointSave=Join-Path $s 'source-m142-postmirror-ready.sav'}
}
if($CheckpointSave){
    $save=(Resolve-Path -LiteralPath $CheckpointSave).Path
    if($CheckpointSha256){$seedHash=$CheckpointSha256}
}else{
    if($CheckpointSha256){throw 'Specify the checkpoint file along with its digest'}
    $save=Join-Path $s 'source-postcloak-door3-m142-ready.sav'
}
if((Get-FileHash -LiteralPath $save).Hash -ne $seedHash){throw 'Source checkpoint differs'}
$driver=Join-Path $PSScriptRoot 'native-main-source-door-route.h'
if(!$RouteCsv){
    $routeName=if($TrollChase){'postmirror-to-troll.csv'}else{'mirror-token-stool.csv'}
    $RouteCsv=Join-Path $PSScriptRoot $routeName
}
$routeCsv=(Resolve-Path -LiteralPath $RouteCsv).Path
if($RecordedRoute){
    if($PreparedExecutable){throw 'RecordedRoute builds its own matching driver'}
    $record=Join-Path $root "docs/verification/$RecordedRoute"
    $driver=Join-Path $record 'route-driver.h'
    $routeCsv=Join-Path $record 'route.csv'
    $evidence=Get-Content -Raw -LiteralPath (Join-Path $record 'run.json') | ConvertFrom-Json
    if($seedHash -ne $evidence.seed_sha256 -or (Get-FileHash -LiteralPath $driver).Hash -ne $evidence.driver_header_sha256 -or (Get-FileHash -LiteralPath $routeCsv).Hash -ne $evidence.route_sha256){throw 'Recorded route, header or seed digest differs'}
}
if(([int]$TrollChase.IsPresent+[int]$TraceDoorUse.IsPresent+[int]$TracePlayerLedge.IsPresent+[int]$TraceMirrorScene.IsPresent) -gt 1){throw 'Select one ASL trace range per run'}
if(!$RecordedRoute){
    $portals=Get-Content -Raw -LiteralPath (Join-Path $PSScriptRoot 'portals.json') | ConvertFrom-Json
    $byChild=@{}
    foreach($portal in $portals.PSObject.Properties.Value){
        $byChild[[int]$portal.child]=$portal
    }
    foreach($step in (Import-Csv -LiteralPath $routeCsv)){
        if($step.kind -ne 'door'){continue}
        $portal=$byChild[[int]$step.record]
        if(!$portal -or [int]$step.dest_x -ne $portal.dest[0] -or [int]$step.dest_z -ne $portal.dest[2]){
            throw "Door $($step.record): route destination differs from the original waypoint"
        }
    }
}
if(!$PreparedExecutable){
    $private=Join-Path ([IO.Path]::GetTempPath()) ('hp1-m142-input-'+[Guid]::NewGuid().ToString('N'))
    [void][IO.Directory]::CreateDirectory($private)
    $source=Join-Path $root 'engine/full-src'
    $build=Join-Path $root 'build'
    $compilerPath=(Get-Command $Compiler -CommandType Application -ErrorAction Stop).Source
    & $Python (Join-Path $root 'tools/build.py') --compiler $compilerPath
    if($LASTEXITCODE){throw 'Build failed'}
    foreach($name in 'native-pc-main.cpp','native-main-dada-lesson.h','native-main-cloak.h'){
        Copy-Item -LiteralPath (Join-Path $source $name) -Destination $private
    }
    Copy-Item -LiteralPath $driver -Destination (Join-Path $private 'native-main-source-door-route.h')
    $mainObject=Join-Path $private 'main.obj'
    & $compilerPath -std=c++17 -O2 -DNDEBUG -DUNICODE -D_UNICODE -DNOMINMAX -I $source -c (Join-Path $private 'native-pc-main.cpp') -o $mainObject
    if($LASTEXITCODE){throw 'Route main compile failed'}
    $objects=Get-Content -LiteralPath (Join-Path $root 'engine/sources.json') -Raw | ConvertFrom-Json
    $lines=foreach($unit in $objects){
        $obj=if($unit -eq 'native-pc-main.cpp'){$mainObject}else{Join-Path $build ($unit+'.obj')}
        '"'+$obj.Replace('\','/')+'"'
    }
    $link=Join-Path $private 'link.rsp'
    [IO.File]::WriteAllLines($link,[string[]]$lines)
    $PreparedExecutable=(Join-Path $private 'mirror-input.exe')
    & $compilerPath -static -static-libgcc -static-libstdc++ ('@'+$link) -o $PreparedExecutable -lbcrypt -ld3d11 -ldxgi -ld3dcompiler -ldwrite -lwindowscodecs -lole32 -luuid -lshell32 -luser32 -lxaudio2_9
    if($LASTEXITCODE){throw 'Route main link failed'}
}
$exe=(Resolve-Path -LiteralPath $PreparedExecutable).Path
$settings=@{
    HP1_SOURCE_DOOR_ROUTE_CHECK='1'
    HP1_SOURCE_DOOR_ROUTE_CSV=$routeCsv
    HP1_SOURCE_DOOR_ROUTE_CONFIG=(Join-Path $PSScriptRoot 'portals.json')
    HP1_TRACE_WORDS=$(if($TrollChase){'313,317,322'}elseif($TraceDoorUse){'1188,1342,1472'}elseif($TracePlayerLedge){'5320,5465,5727'}elseif($TraceMirrorScene){'113,125,267'}else{'14,16,72'})
    HP1_SOURCE_GAMEPLAY_GPU=$null
}
$previous=@{}
foreach($name in $settings.Keys){$previous[$name]=[Environment]::GetEnvironmentVariable($name)}
try {
    foreach($name in $settings.Keys){
        if($null -eq $settings[$name]){Remove-Item -LiteralPath ('Env:'+$name) -ErrorAction SilentlyContinue}
        else{[Environment]::SetEnvironmentVariable($name,$settings[$name])}
    }
    & (Join-Path $root 'tests/scenarios/probe-source-new-game.ps1') -Route DadaLesson -Executable $exe -OutputDirectory $run -CheckpointSave $save -ExportCheckpoints -TraceProgress:($TraceMirrorScene -or $TrollChase) -TimeoutSeconds $TimeoutSeconds
    $routeExit = $LASTEXITCODE
} finally {
    foreach($name in $settings.Keys){
        if($null -eq $previous[$name]){Remove-Item -LiteralPath ('Env:'+$name) -ErrorAction SilentlyContinue}
        else{[Environment]::SetEnvironmentVariable($name,$previous[$name])}
    }
    if (Test-Path -LiteralPath (Join-Path $run 'mirror.csv')) {
        $analyzer=if($TrollChase){'tools/reverse/troll_trace.py'}else{'tools/reverse/mirror_trace.py'}
        & $Python -X utf8 -B (Join-Path $root $analyzer) $run
        $comparisonExit = $LASTEXITCODE
    } else {
        Write-Warning 'No mirror.csv from this run.'
        $comparisonExit = 2
    }
}
if ($routeExit) { exit $routeExit }
exit $comparisonExit

