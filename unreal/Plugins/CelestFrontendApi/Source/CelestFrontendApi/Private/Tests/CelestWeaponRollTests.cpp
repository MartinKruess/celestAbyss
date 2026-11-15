#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestOriginalRoll.h"
#include "Animation/AnimSequence.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/MemoryReader.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestWeaponRollTest,"Celest.Animation.WeaponRolls",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestWeaponRollTest::RunTest(const FString&)
{
 TestEqual(TEXT("Bow class"),CelestOriginalRoll::VariantForClass(TEXT("hunter")),uint8(1));
 TestEqual(TEXT("Crossbow class"),CelestOriginalRoll::VariantForClass(TEXT("summoner")),uint8(2));
 TestEqual(TEXT("Crossbow advanced class"),CelestOriginalRoll::VariantForClass(TEXT("soulseeker")),uint8(2));
 for(const TCHAR* Key:{TEXT("knight"),TEXT("healer"),TEXT("luminet"),TEXT("rogue"),TEXT("unknown")})
  TestEqual(TEXT("Other classes retain original roll"),CelestOriginalRoll::VariantForClass(Key),uint8(0));
 TestEqual(TEXT("Adventurer two-handed roll"),CelestOriginalRoll::VariantForClass(TEXT("adventurer")),uint8(3));
 TestEqual(TEXT("Butcher two-handed roll"),CelestOriginalRoll::VariantForClass(TEXT("butcher")),uint8(3));
 auto* Original=CelestOriginalRoll::Clip();if(!TestNotNull(TEXT("Original fallback"),Original))return false;
 for(uint8 V:{uint8(1),uint8(2),uint8(3)})
 {
  auto* Clip=CelestOriginalRoll::Clip(V);if(!TestNotNull(TEXT("Weapon roll installed"),Clip))return false;
  TestTrue(TEXT("Own weapon asset, not fallback"),Clip!=Original);
  TestEqual(TEXT("Shared character skeleton"),Clip->GetSkeleton(),Original->GetSkeleton());
  TestTrue(TEXT("No initial capsule jump"),CelestOriginalRoll::Travel(0,V).IsNearlyZero());
  TestTrue(TEXT("Authored roll has forward movement"),CelestOriginalRoll::Travel(CelestOriginalRoll::Duration(V),V).Size()>(V==3?1:200));
  for(int32 I=0;I<=60;++I)TestFalse(TEXT("Finite movement throughout roll"),CelestOriginalRoll::Travel(CelestOriginalRoll::Duration(V)*I/60,V).ContainsNaN());
  FRootMotionSource_CelestOriginalRoll Source;Source.Variant=V;Source.Start={20,30,40};Source.Duration=CelestOriginalRoll::Duration(V);
  TArray<uint8> Bytes;FMemoryWriter Writer(Bytes);bool Written=true;Source.NetSerialize(Writer,nullptr,Written);
  FRootMotionSource_CelestOriginalRoll Received;FMemoryReader Reader(Bytes);bool Read=true;Received.NetSerialize(Reader,nullptr,Read);
  TestTrue(TEXT("Movement variant serializes successfully"),Written&&Read);
  TestEqual(TEXT("Client receives selected movement curve"),Received.Variant,V);
  TestTrue(TEXT("Roundtrip movement source matches"),Source.Matches(&Received));
  Received.Variant=0;TestFalse(TEXT("Different roll curves must not reconcile as equal"),Source.Matches(&Received));
 }
 TestEqual(TEXT("Invalid variant retains fallback"),CelestOriginalRoll::Clip(255),Original);
 return true;
}
#endif

