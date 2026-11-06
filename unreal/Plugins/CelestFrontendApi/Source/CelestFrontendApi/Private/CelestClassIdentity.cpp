#include "CelestClassIdentity.h"
namespace
{
struct FLineage {FString Key,BaseName,AdvancedName;TArray<FString> Names;};
#include "CelestClassLineages.inl"
const FLineage* Find(const FString& Name)
{return Lineages.FindByPredicate([&](const auto& C){return C.Names.ContainsByPredicate([&](const FString& N){return N.Equals(Name,ESearchCase::IgnoreCase);});});}
}
FString CelestClasses::LineageKey(const FString& Name)
{const auto* C=Find(Name);return C?C->Key:Name.ToLower();}
FString CelestClasses::DisplayName(const FString& Name,bool bAdvanced)
{const auto* C=Find(Name);return C?(bAdvanced?C->AdvancedName:C->BaseName):Name;}
bool CelestClasses::IsAdvanced(int32 HighestLevel,const TArray<FString>& Quests)
{return HighestLevel>=40&&Quests.Contains(TEXT("foundation"))&&Quests.Contains(TEXT("specialization"));}
