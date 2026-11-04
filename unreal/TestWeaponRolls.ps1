$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot
$tests=@('Celest.Animation.WeaponRolls','Celest.Skills.BoundShot','Celest.Skills.GoodReflexesDash','Celest.Skills.Stealth','Celest.AutoAttack.Crossbow','Celest.Arrow.Execution','Celest.Animation.WeaponLocomotion','Celest.LevelUp.Threshold')
$argsList=@("$PSScriptRoot/FrontendApiHost/FrontendApiHost.uproject",('-ExecCmds=Automation RunTests '+($tests -join '+')),'-TestExit=Automation Test Queue Empty','-NullRHI','-unattended','-nosound','-nop4','-nosplash',"-abslog=$repo/tmp/weapon-roll-native.log")
foreach($pair in @(@('Learning','skill-learning'),@('Hunter','hunter-runtime'),@('HunterEffects','hunter-effect'),@('Debuff','debuff-runtime'))){$argsList+="-Celest$($pair[0])Fixtures=$repo/tmp/$($pair[1])-fixtures.json"}
& 'E:/Unreal_Engine_5.8/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' @argsList *> "$repo/tmp/weapon-roll-native.stdout.log"
if($LASTEXITCODE -ne 0){throw 'Weapon roll test process failed'}
$log=Get-Content "$repo/tmp/weapon-roll-native.log" -Raw
if($log -match 'Result=\{Fail\}'){throw 'Native regression failure'}
foreach($name in $tests){if($log -notmatch ('Result=\{Success\}[^\r\n]*Path=\{'+[regex]::Escape($name)+'\}')){throw "Missing test success: $name"}}
Write-Output 'Weapon rolls and seven existing animation/combat/replication groups passed.'
