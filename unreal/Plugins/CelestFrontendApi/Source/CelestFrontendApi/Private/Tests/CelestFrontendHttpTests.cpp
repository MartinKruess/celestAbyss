#include "CelestFrontendApiSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "CelestFrontendApiSettings.h"
#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformTime.h"

// Requires the explicit synthetic fixture flag. Creates no world, map, game or player.
class FCelestHttpSequence : public IAutomationLatentCommand
{
public:
    FCelestHttpSequence(FAutomationTestBase* InTest, int32 Port) : Test(InTest)
    {
        auto* Settings = GetMutableDefault<UCelestFrontendApiSettings>();
        OldUrl = Settings->BackendBaseUrl;
        Settings->BackendBaseUrl = FString::Printf(TEXT("http://127.0.0.1:%d"), Port);
        Owner = NewObject<UGameInstance>();
        Owner->AddToRoot();
        Api = NewObject<UCelestFrontendApiSubsystem>(Owner);
        Api->AddToRoot();
    }
    virtual ~FCelestHttpSequence()
    {
        Api->Deinitialize();
        Api->RemoveFromRoot();
        Owner->RemoveFromRoot();
        GetMutableDefault<UCelestFrontendApiSettings>()->BackendBaseUrl = OldUrl;
    }
    virtual bool Update() override
    {
        if (bWaiting)
        {
            if (FPlatformTime::Seconds() - Started < 20) return false;
            Test->AddError(TEXT("Synthetic HTTP fixture timed out"));
            return true;
        }
        if (Step >= 10) return true;
        using Op = ECelestFrontendOperation;
        static const Op Sequence[] = { Op::Login, Op::Login, Op::ListCharacters, Op::CreateCharacter,
            Op::GetCharacter, Op::DeleteCharacter, Op::RefreshSession, Op::Logout, Op::ListCharacters, Op::Login };
        FCelestFrontendInput Input;
        Input.Username = TEXT("fixture-user"); Input.Password = Step == 0 ? TEXT("wrong-fixture") : TEXT("fixture-password");
        Input.CharacterName = TEXT("FixtureHero"); Input.ClassKey = TEXT("Hunter");
        Input.CharacterId = TEXT("0123456789abcdef01234567");
        if (Step==6)
        {
            Api->AccessExpiresAt=FDateTime::MinValue();
            Test->TestFalse(TEXT("Expired access token is not authenticated"),Api->IsAuthenticated());
            Test->TestTrue(TEXT("A valid refresh token preserves return-to-roster eligibility"),Api->CanResumeSession());
        }
        const int32 Current = Step;
        bWaiting = true; Started = FPlatformTime::Seconds();
        const TWeakPtr<FCelestHttpSequence> Weak = StaticCastSharedRef<FCelestHttpSequence>(AsShared());
        Api->Execute(Sequence[Step], Input, [Weak, Current](const FCelestFrontendResult& Result, const FCelestFrontendError& Error)
        {
            const auto Self = Weak.Pin();
            if (!Self) return;
            if (Current == 0) Self->Test->TestEqual(TEXT("Wrong password handled"), Error.Code, FString(TEXT("INVALID_CREDENTIALS")));
            else if (Current == 8) Self->Test->TestEqual(TEXT("Logged-out requests rejected locally"), Error.Code, FString(TEXT("INVALID_SESSION")));
            else if (Current == 9) Self->Test->TestEqual(TEXT("Malformed successful login rejected"), Error.Code, FString(TEXT("INVALID_RESPONSE")));
            else Self->Test->TestTrue(*FString::Printf(TEXT("HTTP operation %d completed: %s"), Current, *Error.Code), Error.Code.IsEmpty());
            if (Current == 1 || Current == 6) Self->Test->TestTrue(TEXT("Session active"), Result.bAuthenticated);
            if (Current == 2 || Current == 5) Self->Test->TestEqual(TEXT("Roster empty"), Result.Characters.Num(), 0);
            if (Current == 3) Self->Test->TestEqual(TEXT("Created ID"), Result.CharacterId, FString(TEXT("0123456789abcdef01234567")));
            if (Current == 4) Self->Test->TestTrue(TEXT("Character document loaded"), !Result.CharacterDataJson.IsEmpty());
            if (Current == 7 || Current == 9) Self->Test->TestFalse(TEXT("Session cleared"), Result.bAuthenticated);
            if (Current==6) Self->Test->TestTrue(TEXT("Refresh restores access after expiry"),Self->Api->IsAuthenticated());
            if (Current==7) Self->Test->TestFalse(TEXT("Logout cannot resume the cleared session"),Self->Api->CanResumeSession());
            Self->Step++; Self->bWaiting = false;
        });
        return false;
    }
private:
    FAutomationTestBase* Test;
    UCelestFrontendApiSubsystem* Api;
    UGameInstance* Owner;
    FString OldUrl;
    int32 Step = 0;
    bool bWaiting = false;
    double Started = 0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestFrontendHttpTest, "Celest.FrontendApi.SyntheticHttp", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCelestFrontendHttpTest::RunTest(const FString& Parameters)
{
    int32 Port = 0;
    if (!FParse::Value(FCommandLine::Get(), TEXT("CelestFrontendFixturePort="), Port) || Port < 1 || Port > 65535)
    {
        AddWarning(TEXT("Synthetic HTTP test skipped: supply -CelestFrontendFixturePort=<isolated fixture port>"));
        return true;
    }
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FCelestHttpSequence>(this, Port));
    return true;
}
#endif
