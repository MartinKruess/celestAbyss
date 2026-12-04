#include "CelestWorldGridCoordinates.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestWorldGridAddressTest, "Celest.WorldGrid.Addresses",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCelestWorldGridAddressTest::RunTest(const FString& Parameters)
{
    using namespace CelestWorldGrid;
    const FGrid Reference(200);
    TestEqual(TEXT("Northwest origin"), Reference.Address(Reference.FieldAt({North, West, 0})), FString(TEXT("A1")));
    TestEqual(TEXT("East advances the column"), Reference.Address(Reference.FieldAt({North, West - 20000, 0})),
        FString(TEXT("B1")));
    TestEqual(TEXT("South advances the row"), Reference.Address(Reference.FieldAt({North + 20000, West, 0})),
        FString(TEXT("A2")));
    TestEqual(TEXT("Northwest of the world has no address"), Reference.Address(Reference.FieldAt({North - 1, West + 1, 0})),
        FString());
    TestEqual(TEXT("Column after Z"), Reference.Address({26, 0}), FString(TEXT("AA1")));
    TestEqual(TEXT("Partial last field"), Reference.Address(Reference.FieldAt({South - 1, East + 1, 0})),
        FString(TEXT("FJ166")));
    TestEqual(TEXT("East outer edge is not inside the map"), Reference.ContainsPosition({North, East, 0}), false);
    TestEqual(TEXT("South outer edge is not inside the map"), Reference.ContainsPosition({South, West, 0}), false);
    const FVector Village(700000, -750000, 0);
    TestEqual(TEXT("200 m village address"), Reference.Address(Reference.FieldAt(Village)), FString(TEXT("DQ118")));
    const FIntPoint VillageField = Reference.FieldAt(Village);
    TestEqual(TEXT("Changing altitude keeps the field"),
        Reference.Address(Reference.FieldAt(Village + FVector(0, 0, 50000))), FString(TEXT("DQ118")));
    const double VillageEastEdge = Reference.Y(VillageField.X + 1);
    TestEqual(TEXT("One centimeter before the east edge stays in the village field"),
        Reference.Address(Reference.FieldAt({Village.X, VillageEastEdge + 1.0, 0})), FString(TEXT("DQ118")));
    TestEqual(TEXT("Crossing the east edge changes the field to its neighbor"),
        Reference.Address(Reference.FieldAt({Village.X, VillageEastEdge - 1.0, 0})), FString(TEXT("DR118")));
    const FGrid Medium(250);
    const FGrid Large(500);
    TestEqual(TEXT("250 m village address"), Medium.Address(Medium.FieldAt(Village)), FString(TEXT("CS95")));
    TestEqual(TEXT("500 m village address"), Large.Address(Large.FieldAt(Village)), FString(TEXT("AW48")));
    return true;
}
#endif
