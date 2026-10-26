#include "CelestPlayerState.h"
#include "Net/UnrealNetwork.h"
void ACelestPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACelestPlayerState, Character);
    DOREPLIFETIME_CONDITION(ACelestPlayerState, Progress, COND_OwnerOnly);
    DOREPLIFETIME(ACelestPlayerState, bCharacterLoaded);
    DOREPLIFETIME_CONDITION(ACelestPlayerState, Stats, COND_OwnerOnly);
    DOREPLIFETIME(ACelestPlayerState, Health);
    DOREPLIFETIME_CONDITION(ACelestPlayerState, Mana, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestPlayerState, Skills, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestPlayerState, bSkillsLoaded, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestPlayerState, SkillCatalogCount, COND_OwnerOnly);
}
void ACelestPlayerState::OnStatsChanged() { StatsChanged.Broadcast(); }
void ACelestPlayerState::Load(const FCelestAdmission& Admission)
{
    if (!HasAuthority()) return;
    Character = Admission.Character; Progress = Admission.State; Profile = Admission.StatProfile;
    Sources.Empty(); SourceKinds.Empty(); Health = {}; Mana = {};
    if (!Recalculate()) return;
    Health = CelestStats::ClampVital(Progress.bHasVitals ? Progress.CurrentHealth : Health.Maximum, Health.Maximum);
    Mana = CelestStats::ClampVital(Progress.bHasVitals ? Progress.CurrentMana : Mana.Maximum, Mana.Maximum);
    Skills.Empty(); PendingSkills=Admission.Skills; RevealSkills(); bSkillsLoaded = true;
    bCharacterLoaded = true; SetPlayerName(Character.CharacterName); OnStatsChanged(); ForceNetUpdate();
}
bool ACelestPlayerState::Recalculate()
{
    FCelestStatsSnapshot New;
    if (!CelestStats::Calculate(Profile, Progress.Level, Sources, New)) return false;
    New.Revision = Stats.Revision + 1; Stats = MoveTemp(New);
    Health = CelestStats::ClampVital(Health.bReady ? Health.Current : Stats.Get(TEXT("maxHealth")), Stats.Get(TEXT("maxHealth")));
    Mana = CelestStats::ClampVital(Mana.bReady ? Mana.Current : Stats.Get(TEXT("maxMana")), Stats.Get(TEXT("maxMana")));
    OnStatsChanged(); ForceNetUpdate(); return true;
}
FCelestPlayState ACelestPlayerState::Snapshot() const
{
    auto Result = Progress; Result.bHasVitals = Health.bReady && Mana.bReady;
    Result.CurrentHealth = Health.Current; Result.CurrentMana = Mana.Current; return Result;
}
bool ACelestPlayerState::SetStatSource(FName ID, ECelestBonusSource Kind, const TArray<FCelestStatBonus>& Bonuses)
{
    if (!HasAuthority() || !bCharacterLoaded || ID.IsNone() || Bonuses.Num() > 64 || (!Sources.Contains(ID) && Sources.Num() >= 256)) return false;
    auto Proposed = Sources; Proposed.Add(ID, Bonuses);
    FCelestStatsSnapshot Test; if (!CelestStats::Calculate(Profile, Progress.Level, Proposed, Test)) return false;
    Sources = MoveTemp(Proposed); SourceKinds.Add(ID, Kind); return Recalculate();
}
void ACelestPlayerState::RemoveStatSource(FName ID)
{ if (HasAuthority() && Sources.Remove(ID)) { SourceKinds.Remove(ID); Recalculate(); } }
void ACelestPlayerState::ChangeHealth(double Amount)
{
    if (!HasAuthority() || !bCharacterLoaded || !FMath::IsFinite(Amount) || FMath::Abs(Amount) > 1e12) return;
    Health = CelestStats::ClampVital(Health.Current + Amount, Health.Maximum); OnStatsChanged(); ForceNetUpdate();
}
bool ACelestPlayerState::SpendMana(double Amount)
{
    if (!HasAuthority() || !bCharacterLoaded || !FMath::IsFinite(Amount) || Amount < 0 || Amount > Mana.Current) return false;
    Mana.Current -= Amount; OnStatsChanged(); ForceNetUpdate(); return true;
}
void ACelestPlayerState::RestoreMana(double Amount)
{
    if (!HasAuthority() || !bCharacterLoaded || !FMath::IsFinite(Amount) || Amount < 0 || Amount > 1e12) return;
    Mana = CelestStats::ClampVital(Mana.Current + Amount, Mana.Maximum); OnStatsChanged(); ForceNetUpdate();
}
FString ACelestPlayerState::CharacterDataReport() const
{
    FString Report = FString::Printf(TEXT("Character data: %s | Level %d | Stats ready=%d | Skills loaded=%d count=%d\n"), *Character.CharacterName, Progress.Level, Stats.Revision > 0, bSkillsLoaded, Skills.Num());
    for (const auto& V : Stats.Values) Report += FString::Printf(TEXT("STAT %s = %.4f [%s]\n"), *V.Key.ToString(), V.Value, V.bKnown ? TEXT("known") : TEXT("base pending; added value"));
    Report += FString::Printf(TEXT("HP %.2f/%.2f | Mana %.2f/%.2f\n"), Health.Current, Health.Maximum, Mana.Current, Mana.Maximum);
    for (const auto& S : Skills) Report += FString::Printf(TEXT("SKILL #%d %s | %s | minCharacterLevel=%d | maxRank=%d | firstSP=%d | learned=%s\n"), S.Number, *S.Name, *S.Type, S.MinimumCharacterLevel, S.MaximumLevel, S.FirstPointCost, S.bLearnedLevelKnown ? *FString::FromInt(S.LearnedLevel) : TEXT("unknown"));
    return Report;
}

bool ACelestPlayerState::GrantExperience(int64 Amount)
{
    if (!HasAuthority() || !bCharacterLoaded) return false;
    int32 Level=Progress.Level; int64 Xp=Progress.Experience;
    if (!CelestStats::AddExperience(Profile,Amount,Level,Xp)) return false;
    FCelestStatsSnapshot Check;
    if (!CelestStats::Calculate(Profile,Level,Sources,Check)) return false;
    Progress.Level=Level; Progress.Experience=Xp; Character.Level=Level;
    RevealSkills();
    return Recalculate();
}

void ACelestPlayerState::RevealSkills()
{
    for (const auto& Skill:PendingSkills)
        if (Skill.LearnedLevel>0 || (Skill.DiscoveryLevel>=1 && Progress.Level>=Skill.DiscoveryLevel)) Skills.Add(Skill);
    PendingSkills.RemoveAll([this](const auto& S){return Skills.ContainsByPredicate([&S](const auto& V){return V.Number==S.Number;});});
    Skills.Sort([](const auto& A,const auto& B){return A.Number<B.Number;});
    SkillCatalogCount=Skills.Num();
}
