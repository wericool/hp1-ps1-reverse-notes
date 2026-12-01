param([string]$OutputDirectory=(Join-Path ([IO.Path]::GetTempPath()) ('source-new-game-'+(Get-Date -Format 'yyyyMMdd_HHmmss'))),[ValidateSet('NewGame','Library','LibraryPortal','LibraryItems','LibraryTower','JinxDoor','JinxBlock','JinxLedge','JinxUpper','UpperBlock','WestBalcony','EastBalcony','UpperFeather','FlyingBooks','FlyingBooksResume','BooksExitResume','SaveLoad','SaveWalk','LibraryReturn','LibraryGate','LibraryExit','HubBroom','HubDoor','PostCharmsDoor','CastleFront','CastleHall','MalfoyBoss','MalfoyFight','MalfoyExit','HousePoints','HerbologyRoute','HerbologyCourse','HerbologyLearn','HerbologyPractice','HerbologyCast','HerbologyCastle','HerbologyFull','QuidditchStart','QuidditchCourse','ForestEntry','HagridRoute','FireseedEntry','GargoyleFight','GargoyleGate','FireseedsStart','FireseedsContinue','FireseedsLever','FireseedsHigh','FireseedsCollect','FireseedsReturn','HagridReturn','RemembrallEntry','RemembrallRace','FirstQuidditchStart','FirstQuidditchMatch','SewerBrain','ForgottenLever','HorklumpEntry','HorklumpBrain','SlothReturn','DungeonsEntry','PotionsOnward','PotionsPortrait','PotionsClass','DadaLesson','PotionsSnape','BroomIntro','BroomFlight','BroomCourse','BroomLesson','BroomTrial','PostLesson','NextLesson','CharmsRoute','CharmsHall','CharmsClass','CharmsLearn','CharmsPractice','CharmsDemo','CharmsCast','CharmsPostCast')][string]$Route='NewGame',[string]$CheckpointSave,[switch]$ExportCheckpoints,[switch]$DetailedCapture,[ValidateRange(120,36000)][int]$SaveLoadFrames=120,[switch]$FirefliesRoute,[switch]$Puffapod,[switch]$FirefliesDungeon,[ValidateRange(9,13)][int]$LastCauldron=13,[switch]$PotionsMix,[switch]$ProfileActorHistory,[switch]$ProfileSourceAudio,[switch]$TraceProgress,[ValidateRange(0,3600)][int]$TimeoutSeconds=0,[string]$Executable=(Join-Path $PSScriptRoot '../../build/native-pc-main.exe'))
$ErrorActionPreference='Stop'
$taskExecutable=(Resolve-Path -LiteralPath $Executable -ErrorAction Stop).Path
$taskRoot=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$taskOut=[IO.Path]::GetFullPath($OutputDirectory)
if(Test-Path -LiteralPath $taskOut){throw 'Source new-game probe requires a NEW output directory'}
if($Route -in @('FlyingBooksResume','BooksExitResume','SaveLoad','SaveWalk','LibraryReturn','LibraryGate','LibraryExit','HubBroom','HubDoor','PostCharmsDoor','CastleFront','CastleHall','MalfoyBoss','MalfoyFight','MalfoyExit','HousePoints','HerbologyRoute','HerbologyCourse','HerbologyLearn','HerbologyPractice','HerbologyCast','HerbologyCastle','HerbologyFull','QuidditchStart','QuidditchCourse','ForestEntry','HagridRoute','FireseedEntry','GargoyleFight','GargoyleGate','FireseedsStart','FireseedsContinue','FireseedsLever','FireseedsHigh','FireseedsCollect','FireseedsReturn','HagridReturn','RemembrallEntry','RemembrallRace','FirstQuidditchStart','FirstQuidditchMatch','SewerBrain','ForgottenLever','HorklumpEntry','HorklumpBrain','SlothReturn','DungeonsEntry','PotionsOnward','PotionsPortrait','PotionsClass','DadaLesson','PotionsSnape','BroomIntro','BroomFlight','BroomCourse','BroomLesson','BroomTrial','PostLesson','NextLesson','CharmsRoute','CharmsHall','CharmsClass','CharmsLearn','CharmsPractice','CharmsDemo','CharmsCast','CharmsPostCast') -and (!$CheckpointSave -or !(Test-Path -LiteralPath $CheckpointSave -PathType Leaf))){throw 'Resume requires an actual exported native save file'}
New-Item -ItemType Directory -Path $taskOut | Out-Null
if($Route -in @('FlyingBooksResume','BooksExitResume','SaveLoad','SaveWalk','LibraryReturn','LibraryGate','LibraryExit','HubBroom','HubDoor','PostCharmsDoor','CastleFront','CastleHall','MalfoyBoss','MalfoyFight','MalfoyExit','HousePoints','HerbologyRoute','HerbologyCourse','HerbologyLearn','HerbologyPractice','HerbologyCast','HerbologyCastle','HerbologyFull','QuidditchStart','QuidditchCourse','ForestEntry','HagridRoute','FireseedEntry','GargoyleFight','GargoyleGate','FireseedsStart','FireseedsContinue','FireseedsLever','FireseedsHigh','FireseedsCollect','FireseedsReturn','HagridReturn','RemembrallEntry','RemembrallRace','FirstQuidditchStart','FirstQuidditchMatch','SewerBrain','ForgottenLever','HorklumpEntry','HorklumpBrain','SlothReturn','DungeonsEntry','PotionsOnward','PotionsPortrait','PotionsClass','DadaLesson','PotionsSnape','BroomIntro','BroomFlight','BroomCourse','BroomLesson','BroomTrial','PostLesson','NextLesson','CharmsRoute','CharmsHall','CharmsClass','CharmsLearn','CharmsPractice','CharmsDemo','CharmsCast','CharmsPostCast')){Copy-Item -LiteralPath $CheckpointSave -Destination (Join-Path $taskOut 'working.sav')}
$taskFlags=@{HP1_FIREFLIES_CAULDRON_LAST=if($FirefliesDungeon){[string]$LastCauldron}else{$null};HP1_FIREFLIES_DUNGEON_CHECK=if($FirefliesDungeon){'1'}else{$null};HP1_SOURCE_AUDIO_JOIN_REFUSAL=Join-Path $taskOut 'audio-join-refusal';HP1_PUFFAPOD_CHECK=if($Puffapod){'1'}else{$null};HP1_FIREFLIES_ROUTE_CHECK=if($FirefliesRoute){'1'}else{$null};HP1_POTIONS_MIX_CHECK=if($PotionsMix){'1'}else{$null};HP1_SAVED_SCENE_CHECK_FRAMES=if($Route -eq 'SaveLoad'){[string]$SaveLoadFrames}else{$null};HP1_SOURCE_AUDIO_FRONT_MAIN='1';HP1_SOURCE_AUDIO_LIVE_MAIN='1';HP1_SOURCE_AUDIO_MENU_BANK='1';HP1_SOURCE_AUDIO_MASTER_INPUT_CHECK='1';HP1_SOURCE_AUDIO_IRQ_FIXTURE=if($DetailedCapture){Join-Path $taskOut 'irq-pending'}else{$null};HP1_SOURCE_AUDIO_GAIN_FIXTURE=if($DetailedCapture){Join-Path $taskOut 'gain-pending'}else{$null};HP1_SOURCE_AUDIO_LIVE_FIXTURES=if($DetailedCapture){Join-Path $taskOut 'fixtures'}else{$null};HP1_SOURCE_AUDIO_FRONT_RETURN_CHECK=$null;HP1_SOURCE_AUDIO_MENU_INPUT_CHECK=$null;HP1_SOURCE_AUDIO_SAVE_INPUT_CHECK=$null;HP1_SOURCE_AUDIO_FOCUS_INPUT_CHECK=$null;HP1_SOURCE_AUDIO_PAUSE_CYCLE=$null;HP1_SOURCE_AUDIO_UI_FIXTURES=$null}
$taskFlags.HP1_MAIN_ROUTE_SAVE_CHECKPOINTS=if($ExportCheckpoints){'1'}else{$null}
$taskFlags.HP1_LOG_PROGRESS=if($TraceProgress){'1'}else{$null}
$taskFlags.HP1_CAPTURE_RENDER_FAILURE=(Join-Path $taskOut 'render-failure')
$taskPrior=@{}
$taskFlags.HP1_PROFILE_ACTOR_HISTORY=if($ProfileActorHistory){'1'}else{$null}
$taskFlags.HP1_PROFILE_SOURCE_AUDIO=if($ProfileSourceAudio){'1'}else{$null}
$taskFlags.HP1_MAIN_CHECK_TIMEOUT_SECONDS=if($TimeoutSeconds){[string]$TimeoutSeconds}else{$null}
$taskMode=switch($Route){'Library'{'--library-check'};'LibraryPortal'{'--library-portal-check'};'LibraryItems'{'--library-items-check'};'LibraryTower'{'--library-tower-check'};'JinxDoor'{'--jinx-door-check'};'JinxBlock'{'--jinx-block-check'};'JinxLedge'{'--jinx-ledge-check'};'JinxUpper'{'--jinx-upper-check'};'UpperBlock'{'--upper-block-check'};'WestBalcony'{'--west-balcony-check'};'EastBalcony'{'--east-balcony-check'};'UpperFeather'{'--upper-feather-check'};'FlyingBooks'{'--flying-books-check'};'FlyingBooksResume'{'--flying-books-resume'};'BooksExitResume'{'--books-exit-resume'};'SaveLoad'{'--saved-scene-check'};'SaveWalk'{'--saved-scene-walk-check'};'LibraryReturn'{'--library-return-resume'};'LibraryGate'{'--library-gate-resume'};'LibraryExit'{'--library-exit-resume'};'HubBroom'{'--hub-broom-resume'};'HubDoor'{'--hub-door-resume'};'PostCharmsDoor'{'--post-charms-door-resume'};'CastleFront'{'--castle-front-resume'};'CastleHall'{'--castle-hall-resume'};'MalfoyBoss'{'--malfoy-boss-resume'};'MalfoyFight'{'--malfoy-fight-resume'};'MalfoyExit'{'--malfoy-exit-resume'};'HousePoints'{'--house-points-resume'};'HerbologyRoute'{'--herbology-route-resume'};'HerbologyCourse'{'--herbology-course-resume'};'HerbologyLearn'{'--herbology-learn-resume'};'HerbologyPractice'{'--herbology-practice-resume'};'HerbologyCast'{'--herbology-cast-resume'};'HerbologyCastle'{'--herbology-castle-resume'};'HerbologyFull'{'--herbology-full-resume'};'QuidditchStart'{'--quidditch-start-resume'};'QuidditchCourse'{'--quidditch-course-resume'};'ForestEntry'{'--forest-entry-resume'};'HagridRoute'{'--hagrid-route-resume'};'FireseedEntry'{'--fireseed-entry-resume'};'GargoyleFight'{'--gargoyle-fight-resume'};'GargoyleGate'{'--gargoyle-gate-resume'};'FireseedsStart'{'--fireseeds-start-resume'};'FireseedsContinue'{'--fireseeds-continue-resume'};'FireseedsLever'{'--fireseeds-lever-resume'};'FireseedsHigh'{'--fireseeds-high-resume'};'FireseedsCollect'{'--fireseeds-collect-resume'};'FireseedsReturn'{'--fireseeds-return-resume'};'HagridReturn'{'--hagrid-return-resume'};'RemembrallEntry'{'--remembrall-entry-resume'};'RemembrallRace'{'--remembrall-race-resume'};'FirstQuidditchStart'{'--first-quidditch-resume'};'FirstQuidditchMatch'{'--first-match-resume'};'SewerBrain'{'--sewer-brain-resume'};'ForgottenLever'{'--forgotten-lever-resume'};'HorklumpEntry'{'--horklump-entry-resume'};'HorklumpBrain'{'--horklump-brain-resume'};'SlothReturn'{'--sloth-return-resume'};'DungeonsEntry'{'--dungeons-entry-resume'};'PotionsSnape'{'--potions-snape-resume'};'PotionsOnward'{'--potions-onward-resume'};'DadaLesson'{'--dada-lesson-resume'};'PotionsPortrait'{'--potions-portrait-resume'};'PotionsClass'{'--potions-class-resume'};'BroomIntro'{'--broom-intro-resume'};'BroomFlight'{'--broom-flight-resume'};'BroomCourse'{'--broom-course-resume'};'BroomLesson'{'--broom-lesson-resume'};'BroomTrial'{'--broom-trial-resume'};'PostLesson'{'--post-lesson-resume'};'NextLesson'{'--next-lesson-resume'};'CharmsRoute'{'--charms-route-resume'};'CharmsHall'{'--charms-hall-resume'};'CharmsClass'{'--charms-class-resume'};'CharmsLearn'{'--charms-learn-resume'};'CharmsPractice'{'--charms-practice-resume'};'CharmsDemo'{'--charms-demo-resume'};'CharmsCast'{'--charms-cast-resume'};'CharmsPostCast'{'--charms-post-cast-resume'};default{'--new-game-check'}}
if($Route -eq 'DadaLesson' -and $env:HP1_SOURCE_DOOR_ROUTE_CHECK -eq '1'){
 $taskRouteFile=Join-Path $taskOut 'route.csv'
 Copy-Item -LiteralPath $env:HP1_SOURCE_DOOR_ROUTE_CSV -Destination $taskRouteFile
 $taskFlags.HP1_SOURCE_DOOR_ROUTE_CSV=$taskRouteFile
}
foreach($taskName in $taskFlags.Keys){$taskPrior[$taskName]=[Environment]::GetEnvironmentVariable($taskName,'Process')}
try{
 foreach($taskName in $taskFlags.Keys){
  # PowerShell converts a null string argument to an empty environment value.
  # C++ getenv still sees that as present and would enable the check.
  if($null -eq $taskFlags[$taskName]){Remove-Item -LiteralPath ('Env:/'+$taskName) -ErrorAction SilentlyContinue}
  else{[Environment]::SetEnvironmentVariable($taskName,$taskFlags[$taskName],'Process')}
 }
 $taskActual=@{}
 foreach($taskName in $taskFlags.Keys){
  if($null -eq $taskFlags[$taskName] -and (Test-Path -LiteralPath ('Env:/'+$taskName))){throw ('Disabled probe flag still exists: '+$taskName)}
  $taskActual[$taskName]=[Environment]::GetEnvironmentVariable($taskName,'Process')
 }
 @{mode=$taskMode;executable=$taskExecutable;executable_sha256=(Get-FileHash -LiteralPath $taskExecutable -Algorithm SHA256).Hash;environment=$taskActual} | ConvertTo-Json -Depth 3 | Set-Content -LiteralPath (Join-Path $taskOut 'launch.json') -Encoding utf8
 # Drain both native streams concurrently to disk so profiling is visible
 # while the process runs, with no shell argument or encoding conversion.
 $taskStart=[Diagnostics.ProcessStartInfo]::new()
 $taskStart.FileName=$taskExecutable
 $taskStart.UseShellExecute=$false
 $taskStart.CreateNoWindow=$true
 $taskStart.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden
 $taskStart.RedirectStandardOutput=$true
 $taskStart.RedirectStandardError=$true
 foreach($taskArgument in @($taskRoot,$taskMode,$taskOut)){$taskStart.ArgumentList.Add($taskArgument)}
 $taskStdout=[IO.File]::Open((Join-Path $taskOut 'stdout.log'),[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::Read)
 $taskStderr=$null
 $taskProcess=$null
 try{
  $taskStderr=[IO.File]::Open((Join-Path $taskOut 'stderr.log'),[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::Read)
  $taskProcess=[Diagnostics.Process]::Start($taskStart)
  $taskCopyOut=$taskProcess.StandardOutput.BaseStream.CopyToAsync($taskStdout)
  $taskCopyErr=$taskProcess.StandardError.BaseStream.CopyToAsync($taskStderr)
  $taskProcess.WaitForExit()
  [void]$taskCopyOut.GetAwaiter().GetResult()
  [void]$taskCopyErr.GetAwaiter().GetResult()
  $taskCode=$taskProcess.ExitCode
 }finally{
  if($taskProcess){$taskProcess.Dispose()}
  if($taskStderr){$taskStderr.Dispose()}
  $taskStdout.Dispose()
 }
}finally{foreach($taskName in $taskPrior.Keys){
 if($null -eq $taskPrior[$taskName]){Remove-Item -LiteralPath ('Env:/'+$taskName) -ErrorAction SilentlyContinue}
 else{[Environment]::SetEnvironmentVariable($taskName,$taskPrior[$taskName],'Process')}
}}
Write-Output ('SOURCE_NEW_GAME_EXIT='+$taskCode)
if($taskCode -ne 0){Get-Content -LiteralPath (Join-Path $taskOut 'stderr.log') -Tail 4}
exit $taskCode

