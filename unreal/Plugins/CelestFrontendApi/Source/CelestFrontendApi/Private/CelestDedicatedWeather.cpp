#include "CelestDedicatedApiSubsystem.h"
#include "CelestFrontendProtocol.h"
#include "CelestWeatherArea.h"
#include "Dom/JsonObject.h"
#include "GenericPlatform/GenericPlatformHttp.h"
#include "Serialization/JsonSerializer.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace
{
bool ParseCelestWeather(const FString& Reply, const FString& BiomeKey, const FString& RegionKey, FCelestWeatherSnapshot& Out)
{
    TSharedPtr<FJsonObject> Root;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Reply), Root) || !Root) return false;
    const TSharedPtr<FJsonObject>* Calendar = nullptr;
    const TSharedPtr<FJsonObject>* Weather = nullptr;
    FString Biome, Region, Season, Precipitation;
    double Day = 0, Days = 0, Temp = 0, Layers = 0;
    FCelestWeatherSnapshot Parsed;
    if (!Root->TryGetStringField(TEXT("biomeKey"), Biome) || Biome != BiomeKey
        || !Root->TryGetStringField(TEXT("regionKey"), Region) || Region != RegionKey
        || !Root->TryGetStringField(TEXT("biomeName"), Parsed.BiomeName) || Parsed.BiomeName.IsEmpty()
        || !Root->TryGetObjectField(TEXT("calendar"), Calendar) || !Calendar->IsValid()
        || !Root->TryGetObjectField(TEXT("weather"), Weather) || !Weather->IsValid()
        || !(*Calendar)->TryGetStringField(TEXT("date"), Parsed.Date) || Parsed.Date.Len() != 10
        || !(*Calendar)->TryGetStringField(TEXT("season"), Season)
        || !(*Calendar)->TryGetNumberField(TEXT("dayIndex"), Day)
        || !(*Calendar)->TryGetNumberField(TEXT("daysInSeason"), Days)
        || !FMath::IsFinite(Day) || !FMath::IsFinite(Days) || Days < 1 || Day < 0 || Day >= Days
        || !(*Weather)->TryGetStringField(TEXT("precipitation"), Precipitation)
        || !(*Weather)->TryGetNumberField(TEXT("airTemperature"), Temp) || !FMath::IsFinite(Temp)
        || !(*Weather)->TryGetNumberField(TEXT("snowLayers"), Layers) || (Layers != 0 && Layers != 1 && Layers != 2)
        || !(*Weather)->TryGetBoolField(TEXT("thawing"), Parsed.bThawing)) return false;

    if (Season == TEXT("summer")) Parsed.Season = ECelestWeatherSeason::Summer;
    else if (Season == TEXT("autumn")) Parsed.Season = ECelestWeatherSeason::Autumn;
    else if (Season == TEXT("winter")) Parsed.Season = ECelestWeatherSeason::Winter;
    else if (Season == TEXT("spring")) Parsed.Season = ECelestWeatherSeason::Spring;
    else return false;

    if (Precipitation == TEXT("rain")) Parsed.Precipitation = ECelestPrecipitation::Rain;
    else if (Precipitation == TEXT("snow")) Parsed.Precipitation = ECelestPrecipitation::Snow;
    else if (Precipitation != TEXT("none")) return false;

    Parsed.SeasonProgress = (Day + 1) / Days;
    Parsed.Temperature = Temp;
    Parsed.SnowLayers = static_cast<uint8>(Layers);
    Out = MoveTemp(Parsed);
    return true;
}
}

void UCelestDedicatedApiSubsystem::FetchWeather(const FString& BiomeKey, const FString& RegionKey, FWeather Done)
{
    const FString Region = RegionKey.IsEmpty() ? BiomeKey : RegionKey;
    const FString Path = TEXT("/dedicated/world/weather?biome=") + FGenericPlatformHttp::UrlEncode(BiomeKey)
        + TEXT("&region=") + FGenericPlatformHttp::UrlEncode(Region);
    Request(TEXT("GET"), Path, TEXT(""), [BiomeKey, Region, Done = MoveTemp(Done)](const FString& Reply, const FCelestFrontendError& Error)
    {
        FCelestWeatherSnapshot Snapshot;
        if (!Error.Code.IsEmpty()) Done(Snapshot, Error);
        else if (!ParseCelestWeather(Reply, BiomeKey, Region, Snapshot))
            Done(Snapshot, CelestFrontendProtocol::Error(TEXT("INVALID_RESPONSE")));
        else Done(Snapshot, FCelestFrontendError());
    });
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestWeatherSnapshotTest, "Celest.Weather.Snapshot",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCelestWeatherSnapshotTest::RunTest(const FString&)
{
    const FString Json = TEXT(R"({"biomeKey":"forest","regionKey":"valley","biomeName":"Wald",)"
        R"("calendar":{"date":"2026-12-06","season":"winter","dayIndex":5,"daysInSeason":90},)"
        R"("weather":{"airTemperature":-8,"precipitation":"snow","snowLayers":1,"thawing":true}})");
    FCelestWeatherSnapshot Snapshot;
    TestTrue(TEXT("Valid regional weather"), ParseCelestWeather(Json, TEXT("forest"), TEXT("valley"), Snapshot));
    TestEqual(TEXT("Winter"), Snapshot.Season, ECelestWeatherSeason::Winter);
    TestEqual(TEXT("Snow showers"), Snapshot.Precipitation, ECelestPrecipitation::Snow);
    TestEqual(TEXT("Snow cover"), Snapshot.SnowLayers, uint8(1));
    TestTrue(TEXT("Patchy thaw"), Snapshot.bThawing);
    TestFalse(TEXT("Wrong region"), ParseCelestWeather(Json, TEXT("forest"), TEXT("ridge"), Snapshot));
    TestFalse(TEXT("Out-of-range snow"), ParseCelestWeather(
        Json.Replace(TEXT("\"snowLayers\":1"), TEXT("\"snowLayers\":8")), TEXT("forest"), TEXT("valley"), Snapshot));
    return true;
}
#endif
