#include "CelestDebuffs.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "CelestCombatHit.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"

bool FCelestDebuffSpec::IsValid() const
{
    for (double V : {Value, Seconds, Chance, Interval, FirstTick})
        if (!FMath::IsFinite(V) || V < 0 || V > 1e9)
            return false;
    if (Key.IsNone() || Key.ToString().Len() > 96 || Seconds <= 0 || Seconds > 86400 || Chance > 1 || Interval <= 0 ||
        FirstTick <= 0)
        return false;
    if (!Status.IsNone() && Status != TEXT("poison") && Status != TEXT("curse"))
        return false;
    if (!DamageSchool.IsNone() && DamageSchool != TEXT("poison") && DamageSchool != TEXT("darkness") &&
        DamageSchool != TEXT("ice") && DamageSchool != TEXT("fire") && DamageSchool != TEXT("electric") &&
        DamageSchool != TEXT("light") && DamageSchool != TEXT("soul"))
        return false;
    if (SourceSkillOverride < 0 || SourceSkillOverride > 263)
        return false;
    if (Kind == TEXT("flatStat"))
        return Stat == TEXT("accuracy");
    if (Kind == TEXT("stat"))
        return Value <= 1 &&
               (Stat == TEXT("physicalAttack") || Stat == TEXT("magicalAttack") || Stat == TEXT("physicalDefense") ||
                Stat == TEXT("magicalDefense") || Stat == TEXT("attackSpeed") || Stat == TEXT("movementSpeed"));
    return Kind == TEXT("dot") ||
           (Value <= 1 &&
            (Kind == TEXT("taunt") || Kind == TEXT("root") || Kind == TEXT("stun") || Kind == TEXT("dazed") ||
             Kind == TEXT("freeze") || Kind == TEXT("paralysis") || Kind == TEXT("spellSuppression") ||
             Kind == TEXT("reduction") || Kind == TEXT("lightVulnerability") || Kind == TEXT("electricVulnerability") ||
             Kind == TEXT("replay")));
}

bool CelestDebuffs::Apply(TArray<FCelestCreatureDebuff> &List, int32 Number, AActor *Actor, AController *Instigator,
                          const FCelestDebuffSpec &Spec, double Now)
{
    if (Number < 1 || !IsValid(Actor) || !Spec.IsValid() || !FMath::IsFinite(Now))
        return false;
    auto *S = Cast<ACelestPlayerState>(Actor);
    if (auto *Pawn = Cast<APawn>(Actor))
        S = Pawn->GetPlayerState<ACelestPlayerState>();
    if (S && !S->bCharacterLoaded)
        return false;
    AActor *Identity = S ? static_cast<AActor *>(S) : Actor;
    auto *D = List.FindByPredicate(
        [&](const auto &V) { return V.Number == Number && V.Key == Spec.Key && V.SourceActor == Identity; });
    if (!D)
    {
        if (List.Num() >= 64)
            return false;
        D = &List.AddDefaulted_GetRef();
        D->NextTick = Now + Spec.FirstTick;
    }
    else if (D->Until < Now)
    {
        D->NextTick = Now + Spec.FirstTick;
        D->PeriodicId = 0;
    }
    D->Number = Number;
    D->Key = Spec.Key;
    D->Source = S;
    D->SourceActor = Identity;
    D->Instigator = Instigator;
    D->SourceName = S ? S->Character.CharacterName : Actor->GetName();
    D->SourceLevel = S ? S->Progress.Level : Cast<ACelestCreature>(Actor) ? Cast<ACelestCreature>(Actor)->Level : 1;
    D->SourceLifeId=S?S->CombatLifeId:0;
    D->Status = Spec.Status;
    D->DamageSchool = Spec.DamageSchool;
    D->Kind = Spec.Kind;
    D->bThornedIceVines = Number == 30 && Spec.Kind == TEXT("root") && Spec.bThornedIceVines;
    D->Group = Spec.Group;
    D->Stat = Spec.Stat;
    D->Value = Spec.Value;
    D->Until = Now + Spec.Seconds;
    D->Interval = Spec.Interval;
    D->DamagePerTick = Spec.Kind == TEXT("dot") ? Spec.Value : 0;
    D->bStun = Spec.Kind == TEXT("stun") || Spec.Kind == TEXT("dazed") || Spec.Kind == TEXT("freeze") ||
               Spec.Kind == TEXT("paralysis");
    D->AttackSlow = 0;
    D->MovementSlow = 0;
    return true;
}
double CelestDebuffs::Reduction(const TArray<FCelestCreatureDebuff> &List, FName Stat, double Now)
{
    TMap<int32, double> BySkill;
    for (const auto &D : List)
        if (D.Until > Now)
        {
            double Value = D.Kind == TEXT("stat") && D.Stat == Stat ? D.Value : 0;
            if (Stat == TEXT("attackSpeed"))
                Value = FMath::Max(Value, D.AttackSlow);
            if (Stat == TEXT("movementSpeed"))
                Value = FMath::Max(Value, D.MovementSlow);
            if (Stat == TEXT("lightVulnerability") && D.Kind == TEXT("lightVulnerability"))
                Value = D.Value;
            if (Stat == TEXT("electricVulnerability") && D.Kind == TEXT("electricVulnerability"))
                Value = D.Value;
            if (Stat == TEXT("damageReduction") && D.Kind == TEXT("reduction"))
                Value = D.Value;
            BySkill.FindOrAdd(D.Number) = FMath::Max(BySkill.FindRef(D.Number), Value);
        }
    double Total = 0;
    for (const auto &P : BySkill)
        Total += P.Value;
    return FMath::Clamp(Total, 0., 1.);
}
bool CelestDebuffs::Control(const TArray<FCelestCreatureDebuff> &List, FName Kind, double Now)
{
    return List.ContainsByPredicate([=](const auto &D) { return D.Until > Now && D.Kind == Kind; });
}
bool CelestDebuffs::Stunned(const TArray<FCelestCreatureDebuff> &List, double Now)
{
    return List.ContainsByPredicate([=](const auto &D) { return D.Until > Now && D.bStun; });
}

void CelestDebuffs::ApplyHitEffects(AActor *Target, AActor *Source, AController *Instigator, int32 Number,
                                    const TArray<FCelestDebuffSpec> &Effects)
{
    if (!IsValid(Target) || !Target->HasAuthority() || !IsValid(Source) || Number < 1 || Effects.Num() > 16)
        return;
    TMap<FName, bool> Groups;
    for (const auto &E : Effects)
    {
        if (!E.IsValid())
            continue;
        const FName Group = E.Group.IsNone() ? E.Key : E.Group;
        const auto *Parent = Effects.FindByPredicate([&](const auto &V) { return V.Key == Group; });
        if (const auto *C = Cast<ACelestCreature>(Target))
            if (C->bBoss && Parent &&
                (Parent->Kind == TEXT("freeze") || Parent->Kind == TEXT("stun") || Parent->Kind == TEXT("dazed") ||
                 Parent->Kind == TEXT("paralysis")))
                continue;
        if (!Groups.Contains(Group))
        {
            Groups.Add(Group, CelestCombat::RandomRoll() < (Parent ? Parent->Chance : E.Chance));
        }
        if (!Groups[Group])
            continue;
        auto Guaranteed = E;
        Guaranteed.Chance = 1;
        const int32 N = E.SourceSkillOverride > 0 ? E.SourceSkillOverride : Number;
        if (auto *C = Cast<ACelestCreature>(Target))
            C->ApplyDebuffEffect(N, Source, Instigator, Guaranteed);
        else if (auto *S = Cast<ACelestPlayerState>(Target))
            S->ApplyDebuffEffect(N, Source, Instigator, Guaranteed);
    }
}

double CelestDebuffs::Now(const AActor *Actor)
{
    auto *W = Actor->GetWorld();
    return W->GetGameState() ? W->GetGameState()->GetServerWorldTimeSeconds() : W->GetTimeSeconds();
}

void CelestDebuffs::TrimDependentEffects(TArray<FCelestCreatureDebuff> &List)
{
    TArray<int32> Remove;
    for (int32 I = 0; I < List.Num(); ++I)
    {
        auto &D = List[I];
        if (D.Group.IsNone() || D.Group == D.Key)
            continue;
        const auto *Parent =
            List.FindByPredicate([&](const auto &P) { return P.Key == D.Group && P.SourceActor == D.SourceActor; });
        if (!Parent)
            Remove.Add(I);
        else
            D.Until = FMath::Min(D.Until, Parent->Until);
    }
    for (int32 I = Remove.Num() - 1; I >= 0; --I)
        List.RemoveAt(Remove[I]);
}

bool CelestDebuffs::ProcessPeriodic(TArray<FCelestCreatureDebuff> &List, double Now,
                                    TFunctionRef<bool(const FCelestCreatureDebuff &)> ApplyTick)
{
    TrimDependentEffects(List);
    static uint64 NextPeriodicId = 0; // Gameplay processing runs on the game thread.
    TArray<uint64, TInlineAllocator<64>> Pending;
    for (auto &Effect : List)
        if (Effect.DamagePerTick > 0)
        {
            if (!Effect.PeriodicId)
                Effect.PeriodicId = ++NextPeriodicId;
            Pending.Add(Effect.PeriodicId);
        }
    for (uint64 Id : Pending)
    {
        for (int32 CatchUp = 0; CatchUp < 64; ++CatchUp)
        {
            // Callbacks may remove, reorder or replace entries. Never retain an index/pointer across one.
            auto *Current = List.FindByPredicate([=](const auto &Effect) { return Effect.PeriodicId == Id; });
            if (!Current || Current->DamagePerTick <= 0 || Current->NextTick > Now + 1e-6 ||
                Current->NextTick > Current->Until + 1e-6)
                break;
            const auto Effect = *Current;
            Current->NextTick += Effect.Interval;
            if (!ApplyTick(Effect))return false;
        }
    }
    return true;
}

double CelestDebuffs::CurrentRandomDamageBonus(const FCelestCreatureDebuff& Effect)
{return IsValid(Effect.Source)&&Effect.Source->bCharacterLoaded&&Effect.Source->CombatLifeId==Effect.SourceLifeId?Effect.Source->RandomSkillDamageBonus():0;}
