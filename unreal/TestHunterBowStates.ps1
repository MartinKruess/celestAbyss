param([string]$Project='D:/Projects/celestAbyss/unreal/FrontendApiHost/FrontendApiHost.uproject')
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot
$tests=@('Celest.Weapon.PrototypeBow','Celest.Hunter.SmoothFacing','Celest.Hunter.Effects','Celest.Skills.Stealth','Celest.Animation.Breathing.Profiles')
if($Project -notmatch 'FrontendApiHost'){$tests+='Celest.Animation.Breathing.Rig'}
$arguments=@($Project,('-ExecCmds=Automation RunTests '+($tests -join '+')),'-TestExit=Automation Test Queue Empty','-NullRHI','-unattended','-nosound','-nop4','-nosplash',"-abslog=$repo/tmp/bow-states-native.log")
foreach($pair in @(@('Buff','batch-buff-runtime'),@('Learning','skill-learning'),@('Healing','healing-runtime'),@('Debuff','debuff-runtime'),@('Hunter','hunter-runtime'),@('HunterEffects','hunter-effect'))){$arguments+="-Celest$($pair[0])Fixtures=$repo/tmp/$($pair[1])-fixtures.json"}
& 'E:/Unreal_Engine_5.8/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' @arguments *> (Join-Path $repo 'tmp/bow-states-native.stdout.log')
if($LASTEXITCODE -ne 0){throw 'Bow state native process failed'}
$text=Get-Content (Join-Path $repo 'tmp/bow-states-native.log') -Raw
if($text -match 'Result=\{Fail\}'){throw 'Native bow state regression failed'}
foreach($test in $tests[0..3]){if($text -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($test)+'\}')){throw "Missing native success: $test"}}
foreach($name in $tests){if($text -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($name)+'\}')){throw "Missing success: $name"}}
Write-Output 'Bow state, hunter, turning, replication and breathing regressions passed.'
