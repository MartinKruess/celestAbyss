#include "CelestPlayTypes.h"

bool CelestToolbarSkills::CanUseSlot(const FCelestSkillSummary& Skill,int32 Bar,int32 Index)
{
    if (Bar<0 || Bar>3 || Index<0 || Index>=(Bar<2?10:Bar==2?5:4) || Skill.Type==TEXT("passive")) return false;
    if (Bar!=2) return true;
    return Index==4?(Skill.Number==226 || Skill.Number==244):(Skill.Number==133 || Skill.Number==136 || Skill.Number==137);
}

bool CelestToolbarSkills::Assign(FCelestPlayState& State,const TArray<FCelestSkillSummary>& Catalog,int32 Number,int32 Bar,int32 Index)
{
    if (State.ToolbarSettings.bIsLocked) return false;
    const auto* Skill=Catalog.FindByPredicate([Number](const auto& S){return S.Number==Number;});
    if (!Skill || !Skill->bLearnedLevelKnown || Skill->LearnedLevel<1 || !CanUseSlot(*Skill,Bar,Index)) return false;
    auto* Source=State.ToolbarSkills.FindByPredicate([=](const auto& B){return B.Number==Number;});
    auto* Destination=State.ToolbarSkills.FindByPredicate([=](const auto& B){return B.Bar==Bar&&B.Index==Index;});
    if(Source&&Destination&&Source!=Destination)
    {
        const auto* Other=Catalog.FindByPredicate([&](const auto& S){return S.Number==Destination->Number;});
        if(!Other||!Other->bLearnedLevelKnown||Other->LearnedLevel<1||!CanUseSlot(*Other,Source->Bar,Source->Index))return false;
        // Validate both directions before touching either binding. No skill is lost.
        const int32 OldBar=Source->Bar,OldIndex=Source->Index;
        Source->Bar=Bar;Source->Index=Index;Destination->Bar=OldBar;Destination->Index=OldIndex;
        return true;
    }
    State.ToolbarSkills.RemoveAll([=](const auto& B){return B.Number==Number || (B.Bar==Bar && B.Index==Index);});
    FCelestToolbarSkill Binding; Binding.Bar=Bar; Binding.Index=Index; Binding.Number=Number; State.ToolbarSkills.Add(Binding);
    if (Bar==0) State.Inventory.Toolbar[Index].Reset();
    return true;
}

bool CelestToolbarSkills::Remove(FCelestPlayState& State,int32 Bar,int32 Index,int32 Number,const FString& InstanceId)
{
    if (State.ToolbarSettings.bIsLocked || Bar<0 || Bar>3 || Index<0 || Index>=(Bar<2?10:Bar==2?5:4)) return false;
    if (Number>0)
    {
        if (!InstanceId.IsEmpty()) return false;
        return State.ToolbarSkills.RemoveAll([=](const auto& B){return B.Bar==Bar && B.Index==Index && B.Number==Number;})==1;
    }
    if (Bar!=0 || InstanceId.IsEmpty() || State.Inventory.Toolbar[Index]!=InstanceId) return false;
    State.Inventory.Toolbar[Index].Reset(); return true;
}
