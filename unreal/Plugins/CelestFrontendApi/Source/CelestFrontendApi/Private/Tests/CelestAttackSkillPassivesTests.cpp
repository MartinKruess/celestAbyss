#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestMagicProjectile.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestAttackSkillPassivesTest,"Celest.Skills.AttackPassives",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestAttackSkillPassivesTest::RunTest(const FString&)
{
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);
 auto* C=W->SpawnActor<ACelestCharacter>(FVector(0,0,150),FRotator::ZeroRotator);
 auto* S=W->SpawnActor<ACelestPlayerState>();C->SetPlayerState(S);
 S->bCharacterLoaded=true;S->Character.ClassKey=TEXT("ritualist");S->Health=CelestStats::ClampVital(5000,5000);S->Mana=CelestStats::ClampVital(100,100);
 FCelestSkillSummary P;P.Number=83;P.Type=TEXT("passive");P.LearnedLevel=10;P.bLearnedLevelKnown=true;
 for(int32 I=1;I<=10;++I){P.SacrificeHealthFractions.Add(.0005*I);P.SacrificeDamageFractions.Add(.001*I);}S->Skills.Add(P);
 FCelestSkillSummary Attack;Attack.Number=232;Attack.Type=TEXT("skill");Attack.LearnedLevel=1;Attack.bLearnedLevelKnown=true;
 FCelestProjectileRank Rank;Rank.BaseDamage=100;Rank.Mana=10;Rank.CastSeconds=.1;Rank.CooldownSeconds=12;Attack.ProjectileRanks.Add(Rank);S->Skills.Add(Attack);
 FCelestStatValue Stat;Stat.Key=TEXT("magicalAttack");Stat.Value=100;S->Stats.Values.Add(Stat);
 FCelestToolbarSkill Binding;Binding.Bar=1;Binding.Index=0;Binding.Number=232;S->Progress.ToolbarSkills.Add(Binding);
 auto* T=W->SpawnActor<ACelestCreature>(FVector(500,0,150),FRotator::ZeroRotator);T->InitializeCreature(1,10000,0,0);
 double Cost,Multiplier;TestTrue(TEXT("Learned rank resolves"),S->AttackSkillModifier(Cost,Multiplier));TestEqual(TEXT("Rank ten costs 25 of 5000 HP"),Cost,25.);TestEqual(TEXT("Rank ten adds one percent"),Multiplier,1.01);
 for(double HP:{24.,25.}){S->Health.Current=HP;C->ServerCastToolbarSkill_Implementation(1,0,T);TestEqual(TEXT("Lethal or insufficient HP blocks before windup"),C->CastingSkill,0);TestEqual(TEXT("Rejected skill spends no Mana"),S->Mana.Current,100.);TestTrue(TEXT("Rejected skill has no cooldown"),S->SkillCooldowns.IsEmpty());}
 S->Health.Current=26;C->ServerCastToolbarSkill_Implementation(1,0,T);TestEqual(TEXT("More than cost starts cast"),C->CastingSkill,232);TestEqual(TEXT("Windup has no HP cost"),S->Health.Current,26.);
 S->Health.Current=25;C->CompleteSkillCast();TestEqual(TEXT("HP checked again at release"),C->CastingSkill,0);TestEqual(TEXT("Failed release is free"),S->Mana.Current,100.);TestTrue(TEXT("Failed release creates no cooldown"),S->SkillCooldowns.IsEmpty());
 S->Health.Current=5000;C->ServerCastToolbarSkill_Implementation(1,0,T);C->CancelSkillCast();TestEqual(TEXT("Cancelled cast has no sacrifice"),S->Health.Current,5000.);
 C->ServerCastToolbarSkill_Implementation(1,0,T);C->CompleteSkillCast();
 TestEqual(TEXT("Successful release pays HP once"),S->Health.Current,4975.);TestEqual(TEXT("Successful release pays Mana once"),S->Mana.Current,90.);TestFalse(TEXT("Resource cost does not pause normal regeneration"),S->bHealthRegenerationPaused);
 ACelestSkillProjectile* Shot=nullptr;for(TActorIterator<ACelestSkillProjectile> It(W);It;++It)if(!It->IsActorBeingDestroyed())Shot=*It;
 TestNotNull(TEXT("Successful attack creates projectile"),Shot);if(Shot)TestEqual(TEXT("Bonus applies to base plus character attack"),Shot->DamageSnapshot,202.);
 C->CompleteSkillCast();TestEqual(TEXT("Duplicate completion cannot pay again"),S->Health.Current,4975.);
 TestFalse(TEXT("Insufficient Mana rejects atomic payment"),S->PayAttackSkill(91));TestEqual(TEXT("Failed Mana payment preserves HP"),S->Health.Current,4975.);
 TestTrue(TEXT("Non-offensive Mana payment remains ordinary"),S->SpendMana(10));TestEqual(TEXT("Non-offensive payment has no sacrifice"),S->Health.Current,4975.);
 // A multi-wave attack pays once for the application, not once per arrow/wave.
 S->Character.ClassKey=TEXT("hunter");S->Skills[1].Number=37;S->Progress.ToolbarSkills[0].Number=37;
 auto& ArrowRank=S->Skills[1].ProjectileRanks[0];ArrowRank.ArrowWaves={1,1};ArrowRank.CastSeconds=0;
 C->ServerCastToolbarSkill_Implementation(1,0,T);TestEqual(TEXT("First arrow wave pays one sacrifice"),S->Health.Current,4950.);
 C->ReleaseArrowWave();TestEqual(TEXT("Second arrow wave is not another application"),S->Health.Current,4950.);
 C->ReleaseArrowWave();TestEqual(TEXT("Duplicate wave release cannot pay again"),S->Health.Current,4950.);
 S->Skills[0].LearnedLevel=0;TestTrue(TEXT("Unlearned passive does not charge"),S->AttackSkillModifier(Cost,Multiplier));TestEqual(TEXT("Unlearned cost zero"),Cost,0.);TestEqual(TEXT("Unlearned multiplier one"),Multiplier,1.);
 S->Skills[0].LearnedLevel=10;S->Skills[0].SacrificeHealthFractions.Reset();TestFalse(TEXT("Missing executable passive data fails closed"),S->PayAttackSkill(0));

 ACelestCharacter::FPendingHeal Heal;Heal.Number=108;Heal.bAura=true;Heal.At=100;Heal.Amount=10;
 C->PendingHeals.Add(Heal);FCelestCreatureDebuff D;D.Kind=TEXT("root");D.Until=100;S->Debuffs.Add(D);
 C->EnforceDebuffControls();C->ProcessHealing();TestEqual(TEXT("Movement-only root retains aura"),C->PendingHeals.Num(),1);
 S->Debuffs[0].Kind=TEXT("stun");S->Debuffs[0].bStun=true;C->EnforceDebuffControls();C->ProcessHealing();TestTrue(TEXT("Stun cancels remaining aura healing"),C->PendingHeals.IsEmpty());
 S->Debuffs.Reset();C->PendingHeals.Add(Heal);D.Kind=TEXT("spellSuppression");S->Debuffs.Add(D);C->ProcessHealing();TestTrue(TEXT("Ability suppression cancels aura"),C->PendingHeals.IsEmpty());
 S->Debuffs.Reset();C->PendingHeals.Add(Heal);FCelestSkillSummary Buff;Buff.Number=191;Buff.Type=TEXT("buff");Buff.bLearnedLevelKnown=true;Buff.LearnedLevel=1;
 FCelestMovementBuffRank BuffRank;BuffRank.Mana=0;BuffRank.CastSeconds=.1;BuffRank.DurationSeconds=10;Buff.MovementBuffRanks.Add(BuffRank);
 S->Skills.Add(Buff);S->Progress.ToolbarSkills[0].Number=191;
 C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestTrue(TEXT("Another active ability cancels aura"),C->PendingHeals.IsEmpty());
 W->DestroyWorld(false);return true;
}
#endif
