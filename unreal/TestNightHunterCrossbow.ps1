param([string]$Project='D:/Projects/celestAbyss/unreal/FrontendApiHost/FrontendApiHost.uproject')
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot
$tests=@('Celest.Animation.WeaponLocomotion','Celest.Debuffs.Targets','Celest.AutoAttack.Crossbow','Celest.AutoAttack.Melee','Celest.AutoAttack.Timing','Celest.Arrow.Execution','Celest.Weapon.PrototypeBow','Celest.Skills.Stealth','Celest.Animation.Breathing.Profiles')
$arguments=@($Project,('-ExecCmds=Automation RunTests '+($tests -join '+')),'-TestExit=Automation Test Queue Empty','-NullRHI','-unattended','-nosound','-nop4','-nosplash',"-abslog=$repo/tmp/night-hunter-crossbow-native.log")
foreach($pair in @(@('Learning','skill-learning'),@('Hunter','hunter-runtime'),@('HunterEffects','hunter-effect'),@('Debuff','debuff-runtime'))){$arguments+="-Celest$($pair[0])Fixtures=$repo/tmp/$($pair[1])-fixtures.json"}
& 'E:/Unreal_Engine_5.8/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' @arguments *> (Join-Path $repo 'tmp/night-hunter-crossbow-native.stdout.log')
if($LASTEXITCODE -ne 0){throw 'Native test process failed'}
$log=Get-Content (Join-Path $repo 'tmp/night-hunter-crossbow-native.log') -Raw
if($log -match 'Result=\{Fail\}|Provide -CelestHunterFixtures'){throw 'Native regressions failed or fixtures skipped'}
foreach($name in $tests){if($log -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($name)+'\}')){throw "Missing native success: $name"}}
Write-Output 'Night hunter and existing combat/replication/animation regressions passed.'
