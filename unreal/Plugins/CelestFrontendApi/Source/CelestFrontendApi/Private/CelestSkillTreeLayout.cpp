#include "CelestSkillTreeLayout.h"
namespace
{
constexpr float BranchMargin=600;
int32 Order(const FCelestSkillSummary& S)
{
    if (S.Number==201) return -20;
    if (S.Number==139) return -10;
    if (S.Number==144) return -5;
    if (S.TreeBranch==TEXT("taming")) return 50;
    if (S.TreeBranch==TEXT("companion")) return 40;
    if (S.TreeBranch==TEXT("souls")) return 30;
    if (S.TreeBranch==TEXT("fire")) return 20;
    if (S.TreeBranch==TEXT("wind")) return 15;
    return 0;
}
}
FCelestSkillLayout CelestSkillTree::Arrange(const TArray<FCelestSkillSummary>& Skills)
{
    FCelestSkillLayout Result; Result.Dimensions={3600,500};
    const bool bHunter=Skills.ContainsByPredicate([](const auto& S){return S.Number==51;})
        && Skills.ContainsByPredicate([](const auto& S){return S.Number==63;})
        && Skills.ContainsByPredicate([](const auto& S){return S.Number==18;});
    const bool bAdventurer=Skills.ContainsByPredicate([](const auto& S){return S.Number==248;});
    const bool bGladiator=Skills.ContainsByPredicate([](const auto& S){return S.Number==61;});
    const bool bHealer=Skills.ContainsByPredicate([](const auto& S){return S.Number==197;});
    const bool bDruid=Skills.ContainsByPredicate([](const auto& S){return S.Number==244;});
    const bool bLuminet=Skills.ContainsByPredicate([](const auto& S){return S.Number==260;});
    const bool bSummoner=Skills.ContainsByPredicate([](const auto& S){return S.Number==184;});
    const bool bRitualist=Skills.ContainsByPredicate([](const auto& S){return S.Number==232;});
    const bool bButcher=Skills.ContainsByPredicate([](const auto& S){return S.Number==87;});
    const bool bShaman=Skills.ContainsByPredicate([](const auto& S){return S.Number==258;});
    const bool bRogue=Skills.ContainsByPredicate([](const auto& S){return S.Number==27;})
        && Skills.ContainsByPredicate([](const auto& S){return S.Number==188;});
    const bool bKnight=Skills.ContainsByPredicate([](const auto& S){return S.Number==93;})
        && Skills.ContainsByPredicate([](const auto& S){return S.Number==102;});
    const bool bHerbalist=Skills.ContainsByPredicate([](const auto& S){return S.Number==16;})
        && Skills.ContainsByPredicate([](const auto& S){return S.Number==31;});
    TArray<int32> Levels; TMap<int32,TArray<const FCelestSkillSummary*>> Rows;
    for (const auto& Skill:Skills)
    {
        const int32 Level=Skill.bRaceCore?1:Skill.MinimumCharacterLevel;
        if (!Rows.Contains(Level)) Levels.Add(Level);
        Rows.FindOrAdd(Level).Add(&Skill);
    }
    Levels.Sort([](int32 A,int32 B){return A<0?false:B<0?true:A<B;});
    for (int32 Row=0;Row<Levels.Num();++Row)
    {
        auto& Nodes=Rows[Levels[Row]];
        Nodes.Sort([](const auto& A,const auto& B){return A.bRaceCore!=B.bRaceCore?A.bRaceCore:Order(A)!=Order(B)?Order(A)<Order(B):A.Number<B.Number;});
        for (int32 Col=0;Col<Nodes.Num();++Col)
        {
            const auto& S=*Nodes[Col]; float X=1200+(Col-(Nodes.Num()-1)*.5f)*240;
            // Keep the starter attack/training path left and the pet foundations right.
            if (S.bRaceCore) X=1200;
            else if (S.MinimumCharacterLevel<=10)
            {
                if (S.Number==201 || (S.MinimumCharacterLevel==6 && S.Type==TEXT("skill"))) X=400;
                if (S.Number==139) X=1200;
                if (S.Number==144) X=800;
                if (S.Number==43 || S.Number==44 || S.Number==45) X=700;
                if (S.Number==142) X=1200;
                if (S.Number==14) X=1090;
                if (S.Number==25) X=1310;
                if (S.Number==21) X=1530;
                if (S.Number>=133 && S.Number<=138)
                {
                    const int32 Lane=S.Number==134||S.Number==133?0:S.Number==135||S.Number==136?1:2;
                    X=1660+Lane*220;
                }
            }
            if ((S.Number==30 && Skills.ContainsByPredicate([](const auto& V){return V.Number==36;}))
                || (S.Number==77 && Skills.ContainsByPredicate([](const auto& V){return V.Number==61;}))) X=400;
            // Reserve room on both sides without stretching the existing starter branches.
            if (bHunter && S.MinimumCharacterLevel>10)
            {
                switch (S.Number)
                {
                case 18: X=160; break;
                case 63: case 53: case 97: case 37: case 121: X=400; break;
                case 122: case 153: case 154: case 10: case 150: X=640; break;
                case 152: case 86: X=880; break;
                case 156: X=1120; break;
                case 157: X=1360; break;
                case 88: X=400; break;
                default: break;
                }
            }
            if (bAdventurer)
            {
                switch (S.Number)
                {
                case 245: case 106: X=160; break;
                case 248: case 251: case 21: X=400; break;
                case 249: X=-80; break;
                case 126: X=160; break;
                case 247: case 145: case 67: X=700; break;
                case 75: case 114: X=940; break;
                case 147: case 148: case 149: X=1180; break;
                case 41: X=1440; break;
                case 250: X=1880; break;
                case 150: X=2320; break;
                case 246: X=2560; break;
                default: break;
                }
            }
            if (bGladiator)
            {
                switch (S.Number)
                {
                case 26: case 162: X=160; break;
                case 61: case 77: case 96: case 106: case 233: case 230: X=400; break;
                case 140: X=700; break;
                case 75: case 145: case 114: X=1180; break;
                case 34: X=1420; break;
                case 161: case 109: X=-240; break;
                case 128: case 127: case 163: case 52: X=0; break;
                case 13: X=-480; break;
                case 158: X=1440; break;
                default: break;
                }
            }
            if (bDruid)
            {
                switch (S.Number)
                {
                case 132: X=160; break;
                case 261: X=280; break;
                case 36: case 30: case 29: case 125: case 221: case 219: X=400; break;
                case 118: X=640; break;
                case 193: X=700; break;
                case 225: case 204: case 222: X=940; break;
                case 220: X=1060; break;
                case 6: case 9: case 194: case 212: X=1200; break;
                case 203: X=1440; break;
                case 253: X=1550; break;
                default: break;
                }
            }
            if (bHealer)
            {
                switch (S.Number)
                {
                case 36: case 30: case 29: case 240: case 239: X=400; break;
                case 68: case 54: X=160; break;
                case 143: case 64: case 124: X=700; break;
                case 60: case 217: case 101: X=940; break;
                case 197: case 206: X=1180; break;
                case 108: case 78: X=1420; break;
                case 207: X=1660; break;
                case 58: X=1900; break;
                case 242: X=2140; break;
                case 208: X=2380; break;
                default: break;
                }
            }
            if (bLuminet)
            {
                switch (S.Number)
                {
                case 231: X=160; break;
                case 36: case 29: X=400; break;
                case 60: case 215: case 216: case 217: case 213: X=700; break;
                case 218: case 117: X=940; break;
                case 212: X=1180; break;
                case 41: case 260: case 165: X=1440; break;
                case 116: case 228: case 101: X=1660; break;
                case 8: case 211: X=2140; break;
                case 208: X=2380; break;
                case 74: X=2620; break;
                default: break;
                }
            }
            if (bSummoner)
            {
                switch (S.Number)
                {
                case 7: case 66: X=160; break;
                case 51: case 184: case 24: case 47: case 262: X=400; break;
                case 187: case 148: X=700; break;
                case 190: X=940; break;
                case 119: X=-80; break;
                case 147: X=940; break;
                case 185: X=2140; break;
                case 186: case 229: X=2380; break;
                case 142: case 191: X=1200; break;
                case 21: case 63: X=1440; break;
                case 183: case 80: X=1550; break;
                default: break;
                }
            }
            if (bRitualist)
            {
                switch (S.Number)
                {
                case 100: case 241: case 104: X=160; break;
                case 105: X=-80; break;
                case 49: case 232: case 235: X=400; break;
                case 120: case 236: X=700; break;
                case 178: case 110: case 48: case 83: case 99: X=940; break;
                case 214: case 103: case 209: case 180: X=1180; break;
                case 181: X=1420; break;
                case 72: X=1550; break;
                default: break;
                }
            }
            if (bButcher)
            {
                switch (S.Number)
                {
                case 131: case 172: case 174: X=160; break;
                case 87: case 77: case 38: case 39: X=400; break;
                case 96: X=520; break;
                case 140: case 173: case 12: X=700; break;
                case 11: case 3: case 35: case 98: case 227: X=880; break;
                case 89: case 234: X=400; break;
                case 175: case 176: case 177: X=1200; break;
                default: break;
                }
            }
            if (bShaman)
            {
                switch (S.Number)
                {
                case 252: X=160; break;
                case 106: X=-80; break;
                case 258: case 15: case 38: case 255: case 256: X=400; break;
                case 263: case 33: X=700; break;
                case 50: case 202: X=940; break;
                case 192: X=1180; break;
                case 224: X=1420; break;
                case 76: X=1200; break;
                case 149: case 257: case 62: X=1440; break;
                case 6: case 223: case 254: X=1680; break;
                case 259: X=1920; break;
                default: break;
                }
            }
            if (bRogue)
            {
                switch (S.Number)
                {
                case 22: case 20: X=-80; break;
                case 70: X=400; break;
                case 115: X=700; break;
                case 243: X=280; break;
                case 27: case 17: case 111: case 126: X=400; break;
                case 188: case 92: case 65: case 113: X=700; break;
                case 91: X=940; break;
                case 90: X=1180; break;
                case 146: case 189: X=1420; break;
                case 191: case 80: case 238: X=1550; break;
                case 67: X=1920; break;
                default: break;
                }
            }
            if (bKnight)
            {
                switch (S.Number)
                {
                case 93: case 94: case 59: X=160; break;
                case 95: case 28: case 141: X=-80; break;
                case 77: case 23: X=400; break;
                case 102: case 160: X=640; break;
                case 140: case 75: case 114: X=940; break;
                case 158: case 19: case 55: case 42: X=1200; break;
                case 40: X=1440; break;
                case 171: case 107: case 82: X=-320; break;
                default: break;
                }
            }
            if (bHerbalist)
            {
                switch (S.Number)
                {
                case 4: case 166: X=-80; break;
                case 46: X=160; break;
                case 16: case 31: case 29: case 221: X=400; break;
                case 69: case 56: case 84: case 57: case 112: X=640; break;
                case 165: case 71: case 81: X=940; break;
                case 123: case 205: case 32: X=1180; break;
                case 169: X=1420; break;
                case 167: case 164: X=1550; break;
                default: break;
                }
            }
            float Y=16.f+Row*120.f+(S.bRaceCore?0.f:172.f);
            if (bAdventurer && S.Number==21)
            {
                const auto* JumpStrike=Skills.FindByPredicate([](const auto& V){return V.Number==106;});
                if (JumpStrike) Y=16.f+Levels.IndexOfByKey(JumpStrike->MinimumCharacterLevel)*120.f+292.f;
            }
            if (S.Number==144)
            {
                const auto* Stamina=Skills.FindByPredicate([](const auto& V){return V.Number==139;});
                if (Stamina) Y=16.f+Levels.IndexOfByKey(Stamina->MinimumCharacterLevel)*120.f+172.f;
            }
            if (S.Number==226 || S.Number==237 || S.Number==244)
            {
                // A special companion is revealed by its original quest/level, but displayed next to binding.
                X=1440;
                const auto* Binding=Skills.FindByPredicate([](const auto& V){return V.Number==134;});
                if (Binding) Y=16.f+Levels.IndexOfByKey(Binding->MinimumCharacterLevel)*120.f+172.f;
            }
            Result.Nodes.Add({S.Number,Levels[Row],{X+BranchMargin-92,Y}});
        }
    }
    Result.Dimensions.Y=FMath::Max(500.f,Levels.Num()*120.f+212);
    return Result;
}

TArray<FCelestSkillTreeEdge> CelestSkillTree::Connect(const FCelestSkillLayout& Layout,const TArray<FCelestSkillSummary>& Skills)
{
    TArray<FCelestSkillTreeEdge> Edges;
    auto Find=[&Layout](int32 Number)->const FCelestSkillPlacement* {return Layout.Nodes.FindByPredicate([Number](const auto& N){return N.Number==Number;});};
    float ForkY=0;
    for (int32 Number:{134,135,138}) if (const auto* N=Find(Number)) ForkY=N->Position.Y-24;
    for (const auto& Skill:Skills)
    {
        const auto* Node=Find(Skill.Number); if (!Node) continue;
        for (const auto& Requirement:Skill.Requirements)
        {
            const auto* Parent=Find(Requirement.Number); if (!Parent) continue;
            FCelestSkillTreeEdge Edge{Parent->Position+FVector2D(92,88),Node->Position+FVector2D(92,16),Skill.Number,0};
            const auto* ParentSkill=Skills.FindByPredicate([&Requirement](const auto& S){return S.Number==Requirement.Number;});
            if (ParentSkill && ParentSkill->bRaceCore)
            {
                const FVector2D Stem(Edge.Start.X,Edge.Start.Y+100);
                Edge.Junctions.Add(Stem);
                if (Skill.Number==134 || Skill.Number==135 || Skill.Number==138)
                {
                    const FVector2D PetFork(1880+BranchMargin,ForkY);
                    Edge.Route={Edge.Start,Stem,{PetFork.X,Stem.Y},PetFork,Edge.End}; Edge.Junctions.Add(PetFork);
                }
                else Edge.Route={Edge.Start,Stem,{Edge.End.X,Stem.Y},Edge.End};
            }
            else if (Requirement.Number==139 && (Skill.Number==144 || Skill.Number==14 || Skill.Number==25 || Skill.Number==142))
            {
                const FVector2D Hub(1200+BranchMargin,Edge.Start.Y+4);
                Edge.Junctions.Add(Hub);
                if (Skill.Number==144)
                {
                    Edge.Start=Parent->Position+FVector2D(56,52); Edge.End=Node->Position+FVector2D(128,52);
                }
                else
                {
                    const auto* Roll=Find(14); const auto* Jump=Find(25);
                    const float SplitY=Roll?Roll->Position.Y+52:Jump?Jump->Position.Y+52:Node->Position.Y-4;
                    const FVector2D Split(1200+BranchMargin,SplitY);
                    if (Skill.Number==14 || Skill.Number==25)
                        Edge.End=Node->Position+FVector2D(Node->Position.X+92<Split.X?128:56,52);
                    Edge.Route={Edge.Start,Hub,Split,Edge.End};
                    Edge.Junctions.Add(Split);
                }
            }
            else if (Skill.Number==45 && Requirement.Number==144)
            {
                // Connect the armor column directly to the side of the body icon, without a floating merge stub.
                Edge.End=Node->Position+FVector2D(128,52);
                Edge.Route={Edge.Start,{Edge.Start.X,Edge.End.Y},Edge.End};
            }
            else if (Skill.Number==45 && Requirement.Number==201)
            {
                // Meet the body icon directly from above; armor already enters from its right side.
                Edge.Start=Parent->Position+FVector2D(128,52);
                Edge.Route={Edge.Start,{Edge.End.X,Edge.Start.Y},Edge.End};
            }
            else if (Skill.Number==43 || Skill.Number==44 || Skill.Number==45)
            {
                const FVector2D Merge(700+BranchMargin,Node->Position.Y-4);
                // Weapon-to-senses runs inside the gap between attack and armor, not outside the attack branch.
                const float Rail=(Requirement.Number==201?600:800)+BranchMargin;
                if (Requirement.Number==201) Edge.Start=Parent->Position+FVector2D(128,52);
                Edge.Route={Edge.Start,{Rail,Edge.Start.Y},{Rail,Merge.Y},Merge,Edge.End};
                Edge.Junctions.Add(Merge);
            }
            else if (Skill.Number==18 && Requirement.Number==201)
            {
                const float Rail=Node->Position.X+92;
                Edge.Route={Edge.Start,{Rail,Edge.Start.Y},{Rail,Edge.End.Y},Edge.End};
            }
            else if (Requirement.Number==134 && (Skill.Number==150 || Skill.Number==246))
            {
                // Later binding branches leave below the foundation row and stay outside the tame/summon lanes.
                const FVector2D Hub(Edge.Start.X,Edge.Start.Y+40);
                Edge.Route={Edge.Start,Hub,{Edge.End.X,Hub.Y},Edge.End}; Edge.Junctions.Add(Hub);
            }
            else if (Skill.Number==48 && Requirement.Number==120)
            {
                // Reaper joins from the gap beside the fire lane, bypassing the two intervening fire skills.
                const float Rail=820+BranchMargin;
                Edge.Start=Parent->Position+FVector2D(128,52); Edge.End=Node->Position+FVector2D(56,52);
                Edge.Route={Edge.Start,{Rail,Edge.Start.Y},{Rail,Edge.End.Y},Edge.End};
            }
            else if (Skill.Number==112 && Requirement.Number==81)
            {
                // Nature force feeds storm from the right on its own straight vertical rail.
                Edge.End=Node->Position+FVector2D(128,52);
                Edge.Route={Edge.Start,{Edge.Start.X,Edge.End.Y},Edge.End};
            }
            else if (Skill.Number==102 && Requirement.Number==201)
            {
                // Sword training bypasses body expansion and the first attack.
                Edge.Start=Parent->Position+FVector2D(128,52);
                const float Rail=520+BranchMargin, JoinY=Node->Position.Y-24;
                Edge.Route={Edge.Start,{Rail,Edge.Start.Y},{Rail,JoinY},{Edge.End.X,JoinY},Edge.End};
            }
            else if (Skill.Number==171 && Requirement.Number==144)
            {
                // Turn into the outer defense lane just below training, then descend straight into the icon.
                const float DefenseForkY=Parent->Position.Y+118;
                Edge.Route={Edge.Start,{Edge.Start.X,DefenseForkY},{Edge.End.X,DefenseForkY},Edge.End};
            }
            else if (Skill.Number==181 && Requirement.Number==44)
            {
                // A single direct elbow from spirit expansion to the top of arcane charge.
                Edge.Start=Parent->Position+FVector2D(128,52);
                Edge.Route={Edge.Start,{Edge.End.X,Edge.Start.Y},Edge.End};
            }
            else if (Skill.Number==17 && Requirement.Number==139 && Find(27))
            {
                // Blood blade leaves stamina to the left, avoiding armor and the opening attack.
                Edge.Start=Parent->Position+FVector2D(56,52);
                const float Rail=1000+BranchMargin;
                const float TurnY=Node->Position.Y-2; // Stay below Kunai's full node bounds in the preceding row.
                Edge.Route={Edge.Start,{Rail,Edge.Start.Y},{Rail,TurnY},{Edge.End.X,TurnY},Edge.End};
            }
            else if (Skill.Number==191 && Requirement.Number==139 && Find(27))
            {
                Edge.Start=Parent->Position+FVector2D(128,52);
                Edge.Route={Edge.Start,{Edge.End.X,Edge.Start.Y},Edge.End};
            }
            else if (Skill.Number==243 && Requirement.Number==70)
            {
                // Technical perfection sits directly beneath the bypass rail.
                Edge.Start=Parent->Position+FVector2D(56,52);
                const float Rail=280+BranchMargin;
                Edge.Route={Edge.Start,{Rail,Edge.Start.Y},Edge.End};
            }
            else if (Skill.Number==6 && Skills.ContainsByPredicate([](const auto& S){return S.Number==258;}) && Requirement.Number==139)
            {
                // Leave stamina sideways and pass the early creature row before reaching the outer lane.
                Edge.Start=Parent->Position+FVector2D(128,52);
                const float Rail=1550+BranchMargin;
                float TurnY=Edge.Start.Y+120;
                for (int32 Number:{133,136,137}) if (const auto* Pet=Find(Number)) TurnY=FMath::Max(TurnY,Pet->Position.Y+136);
                Edge.Route={Edge.Start,{Rail,Edge.Start.Y},{Rail,TurnY},{Edge.End.X,TurnY},Edge.End};
            }
            else if (Skill.Number==223 && Requirement.Number==149)
            {
                // Leave below the shared level row so this branch cannot run through Adrenalin.
                const float TurnY=Parent->Position.Y+136;
                Edge.Route={Edge.Start,{Edge.Start.X,TurnY},{Edge.End.X,TurnY},Edge.End};
            }
            else if (Skill.Number==183 && Requirement.Number==139)
            {
                // Extend the existing side branch from stamina; the reflex nodes sit on this same rail.
                Edge.Start=Parent->Position+FVector2D(128,52);
                Edge.Route={Edge.Start,{Edge.End.X,Edge.Start.Y},Edge.End};
            }
            else if (Skill.Number==72 && Requirement.Number==139)
            {
                // Life drain sits directly beneath its side branch, with no final sideways jog.
                Edge.Start=Parent->Position+FVector2D(128,52);
                Edge.Route={Edge.Start,{Edge.End.X,Edge.Start.Y},Edge.End};
            }
            else if (Skill.Number==145 && Requirement.Number==45)
            {
                // The direct body-to-endurance link skirts Beharrlichkeit without suggesting a dependency on it.
                const float Rail=820+BranchMargin; const float JoinY=Node->Position.Y-24;
                Edge.Start=Parent->Position+FVector2D(128,52);
                Edge.Route={Edge.Start,{Rail,Edge.Start.Y},{Rail,JoinY},{Edge.End.X,JoinY},Edge.End};
            }
            else if (Skill.Number==127 && Requirement.Number==161)
            {
                // This branch leaves below Wutklinge's row instead of crossing that sibling icon.
                const FVector2D Fork(Edge.Start.X,Parent->Position.Y+118);
                Edge.Route={Edge.Start,Fork,{Edge.End.X,Fork.Y},Edge.End}; Edge.Junctions.Add(Fork);
            }
            else if (Skill.Number==261 && Requirement.Number==30)
            {
                const float Rail=280+BranchMargin;
                Edge.Start=Parent->Position+FVector2D(56,52);
                Edge.Route={Edge.Start,{Rail,Edge.Start.Y},Edge.End};
            }
            else if (Skill.Number==253 && Requirement.Number==244)
            {
                const FVector2D Fork(Edge.Start.X,Parent->Position.Y+118);
                Edge.Route={Edge.Start,Fork,{Edge.End.X,Fork.Y},Edge.End};
            }
            else if (Skill.Number==86 && Requirement.Number==153)
            {
                // Route around the poison-arrow lane instead of through its icon.
                const float Rail=1000+BranchMargin;
                Edge.Start=Parent->Position+FVector2D(128,52); Edge.End=Node->Position+FVector2D(128,52);
                Edge.Route={Edge.Start,{Rail,Edge.Start.Y},{Rail,Edge.End.Y},Edge.End};
            }
            else if (Skill.Number==88 && Requirement.Number==18)
            {
                // Bow training joins volley from the outer left; the other requirement stays on the attack lane.
                const float Rail=BranchMargin; const float JoinY=Node->Position.Y-24;
                Edge.Start=Parent->Position+FVector2D(56,52);
                Edge.Route={Edge.Start,{Rail,Edge.Start.Y},{Rail,JoinY},{Edge.End.X,JoinY},Edge.End};
            }
            else if (FMath::IsNearlyEqual(Parent->Position.Y,Node->Position.Y))
            {
                const bool Right=Node->Position.X>Parent->Position.X;
                Edge.Start=Parent->Position+FVector2D(Right?128:56,52); Edge.End=Node->Position+FVector2D(Right?56:128,52);
            }
            else
            {
                if (!FMath::IsNearlyEqual(Edge.Start.X,Edge.End.X))
                {
                    Edge.Start=Parent->Position+FVector2D(Edge.End.X>Edge.Start.X?128:56,52);
                    Edge.Route={Edge.Start,{Edge.End.X,Edge.Start.Y},Edge.End};
                }
                // Vertical connections stay in their own lane. Side branches leave the icon horizontally.

            }
            Edges.Add(MoveTemp(Edge));
        }
    }
    return Edges;
}
