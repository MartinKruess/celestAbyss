#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestItemIcons.h"
#include "CelestInventoryProtocol.h"
#include "Dom/JsonObject.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestItemIconTest,"Celest.ItemIcons.AssignedAssets",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestItemIconTest::RunTest(const FString&)
{
    for(const TCHAR* Source:{TEXT("ItemImages/Originals/heal0.png"),TEXT("ItemImages/Originals/heal1.png"),TEXT("ItemImages/Originals/heal2.png"),
        TEXT("ItemImages/Originals/mana0.png"),TEXT("ItemImages/Originals/mana1.png"),TEXT("ItemImages/Originals/mana2.png"),
        TEXT("ItemImages/Originals/gewöhnlich.png"),TEXT("ItemImages/Originals/ungewöhnlich.png"),TEXT("ItemImages/Originals/selten.png"),TEXT("ItemImages/Originals/unique bindungsstein.png")})
    {FSlateBrush Brush;TestTrue(FString(Source),CelestItemIconBrush(Source,Brush));TestNotNull(TEXT("Texture is loaded"),Brush.GetResourceObject());}
    FSlateBrush Small,Medium,Large;
    TestTrue(TEXT("Small brew crop"),CelestItemIconBrush(TEXT("ItemImages/Originals/Elixiere0.png"),Small,FVector4(12,478,360,520)));
    TestTrue(TEXT("Medium brew crop"),CelestItemIconBrush(TEXT("ItemImages/Originals/Elixiere0.png"),Medium,FVector4(410,226,545,770)));
    TestTrue(TEXT("Large brew crop"),CelestItemIconBrush(TEXT("ItemImages/Originals/Elixiere0.png"),Large,FVector4(968,0,568,1024)));
    const FBox2D SmallUV=Small.GetUVRegion(),MediumUV=Medium.GetUVRegion(),LargeUV=Large.GetUVRegion();
    TestTrue(TEXT("Three different sheet regions"),SmallUV!=MediumUV&&MediumUV!=LargeUV);
    TestFalse(TEXT("Unknown catalog reference stays a placeholder"),CelestItemIconBrush(TEXT("unapproved.png"),Small));
    TestFalse(TEXT("Out of bounds crop rejected"),CelestItemIconBrush(TEXT("ItemImages/Originals/Elixiere0.png"),Small,FVector4(1530,0,100,10)));
    auto Root=MakeShared<FJsonObject>(),Character=MakeShared<FJsonObject>(),Definition=MakeShared<FJsonObject>();
    Definition->SetStringField(TEXT("key"),TEXT("small-heal-potion"));Definition->SetStringField(TEXT("name"),TEXT("Potion"));
    Definition->SetNumberField(TEXT("stackLimit"),500);Definition->SetNumberField(TEXT("minimumLevel"),1);
    Definition->SetNumberField(TEXT("health"),25);Definition->SetNumberField(TEXT("mana"),0);Definition->SetNumberField(TEXT("cooldownSeconds"),60);
    Definition->SetStringField(TEXT("thumbnail"),TEXT("ItemImages/Originals/heal0.png"));
    Root->SetArrayField(TEXT("itemCatalog"),{MakeShared<FJsonValueObject>(Definition)});
    FCelestInventoryState Inventory;
    if(TestTrue(TEXT("Backend catalog image reaches inventory definition"),CelestInventoryProtocol::Parse(Root,Character,Inventory)))
    {
        const auto* Item=Inventory.Definition(TEXT("small-heal-potion"));
        if(TestNotNull(TEXT("Catalog definition exists"),Item))TestTrue(TEXT("Parsed catalog reference resolves to approved texture"),CelestItemIconBrush(Item->Thumbnail,Small,Item->ThumbnailRegion));
    }
    Definition->SetNumberField(TEXT("thumbnail"),42);
    TestFalse(TEXT("Malformed image metadata rejected"),CelestInventoryProtocol::Parse(Root,Character,Inventory));
    return true;
}
#endif
