#include "CelestDedicatedApiSubsystem.h"
#include "CelestFrontendApiSubsystem.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "CelestFrontendApiSettings.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformTime.h"
#include "Engine/GameInstance.h"

class FCelestPlaySequence : public IAutomationLatentCommand
{
public:
    FCelestPlaySequence(FAutomationTestBase* InTest, int32 Port) : Test(InTest)
    {
        auto* Settings = GetMutableDefault<UCelestFrontendApiSettings>(); OldUrl = Settings->BackendBaseUrl;
        Settings->BackendBaseUrl = FString::Printf(TEXT("http://127.0.0.1:%d"), Port);
        Owner = NewObject<UGameInstance>(); Owner->AddToRoot();
        Front = NewObject<UCelestFrontendApiSubsystem>(Owner); Front->AddToRoot();
        Dedicated = NewObject<UCelestDedicatedApiSubsystem>(Owner); Dedicated->AddToRoot();
    }
    virtual ~FCelestPlaySequence()
    {
        if (Dedicated->HasPendingWork()) Dedicated->DiscardForRollback();
        Front->Deinitialize(); Dedicated->Deinitialize(); Front->RemoveFromRoot(); Dedicated->RemoveFromRoot(); Owner->RemoveFromRoot();
        GetMutableDefault<UCelestFrontendApiSettings>()->BackendBaseUrl = OldUrl;
    }
    virtual bool Update() override
    {
        if (bWaiting) { if (FPlatformTime::Seconds() - Started < 25) return false; Test->AddError(TEXT("Play HTTP sequence timeout")); return true; }
        if (Step >= 15) return true;
        bWaiting = true; Started = FPlatformTime::Seconds();
        const TWeakPtr<FCelestPlaySequence> Weak = StaticCastSharedRef<FCelestPlaySequence>(AsShared());
        if (Step < 3)
        {
            FCelestFrontendInput Input; Input.Username = TEXT("play-fixture-user"); Input.Password = TEXT("fixture-password"); Input.CharacterId = TEXT("0123456789abcdef01234567");
            auto Op = Step == 0 ? ECelestFrontendOperation::Login : Step == 1 ? ECelestFrontendOperation::ListCharacters : Step == 2 ? ECelestFrontendOperation::RequestPlayTicket : ECelestFrontendOperation::Logout;
            Front->Execute(Op, Input, [Weak](const FCelestFrontendResult& Result, const FCelestFrontendError& Error)
            {
                if (auto Self = Weak.Pin())
                {
                    Self->Test->TestTrue(*FString::Printf(TEXT("Frontend stage %d: %s"), Self->Step, *Error.Code), Error.Code.IsEmpty());
                    if (Self->Step == 1) Self->Test->TestEqual(TEXT("Allowed classes supplied by backend"), Result.AvailableClasses.Num(), 1);
                    if (Self->Step == 2) Self->Ticket = Result.PlayTicket;
                    if (Self->Step == 7) Self->Test->TestFalse(TEXT("Logout after save ends frontend session"), Result.bAuthenticated);
                    Self->Next();
                }
            });
        }
        else if (Step == 3)
        {
            Dedicated->Admit(Ticket, [Weak](const FGuid& Handle, const FCelestAdmission& Admission, const FCelestFrontendError& Error)
            {
                if (auto Self = Weak.Pin())
                {
                    Self->Test->TestTrue(*FString::Printf(TEXT("Dedicated admission: %s"), *Error.Code), Error.Code.IsEmpty());
                    Self->Handle = Handle; Self->Snapshot = Admission.State; Self->Snapshot.Position = FVector(100,200,300);
                    Self->Snapshot.bHasVitals = true; Self->Snapshot.CurrentHealth = 18.5; Self->Snapshot.CurrentMana = 3.25;
                    Self->Test->TestEqual(TEXT("Stat profile is included in Dedicated admission"), Admission.StatProfile.NeededExperience, static_cast<int64>(6));
                    Self->Test->TestEqual(TEXT("Skills loaded from admission"), Admission.Skills.Num(), 1);
                    if (Admission.Skills.Num()) Self->Test->TestFalse(TEXT("Catalog does not grant learned skills"), Admission.Skills[0].bLearnedLevelKnown);
                    Self->Test->TestEqual(TEXT("Dedicated loaded progression"), Admission.State.Experience, static_cast<int64>(25)); Self->Next();
                }
            });
        }
        else if (Step==11 || Step==13)
        {
            Dedicated->Admit(Ticket,[Weak](const FGuid& Handle,const FCelestAdmission&,const FCelestFrontendError& Error)
            {
                if(auto Self=Weak.Pin())
                {
                    Self->Test->TestFalse(TEXT("Failed admission never exposes a handle"),Handle.IsValid());
                    Self->Test->TestEqual(TEXT("Admission failure reaches caller"),Error.Code,FString(Self->Step==11?TEXT("NETWORK_ERROR"):TEXT("INVALID_RESPONSE")));
                    Self->Next();
                }
            });
        }
        else if (Step==12 || Step==14)
        {
            Test->TestTrue(TEXT("Lost or malformed admission is cancelled, retrying transient abort failure"),Dedicated->Drain(25));
            Test->TestFalse(TEXT("Admission recovery does not remain pending"),Dedicated->HasPendingWork());
            Next();
        }
        else if (Step==9)
        {
            Dedicated->Admit(Ticket,[Weak](const FGuid& Handle,const FCelestAdmission&,const FCelestFrontendError& Error)
            {
                if(auto Self=Weak.Pin()){Self->Test->TestTrue(TEXT("Second fixture lease admitted"),Error.Code.IsEmpty());Self->Handle=Handle;Self->Next();}
            });
        }
        else if (Step==10)
        {
            Dedicated->Save(Handle,Snapshot,false,[Weak](const FCelestFrontendError& Error)
            {
                if(auto Self=Weak.Pin())
                {
                    Self->Test->TestEqual(TEXT("Permanent rejection reaches caller"),Error.HttpStatus,413);
                    Self->Dedicated->Save(Self->Handle,Self->Snapshot,false,[Weak](const FCelestFrontendError& Again)
                    {
                        if(auto Current=Weak.Pin()){Current->Test->TestEqual(TEXT("Permanent rejection is retained without HTTP retry"),Again.HttpStatus,413);Current->Next();}
                    });
                }
            });
        }
        else if (Step==6 || Step==7)
        {
            Dedicated->CheckSessions([Weak](const TArray<FCelestSessionDecision>& Decisions)
            {
                if (auto Self=Weak.Pin())
                {
                    Self->Test->TestEqual(TEXT("Server session check returns one decision"),Decisions.Num(),1);
                    if (Decisions.Num()==1)
                    {
                        Self->Test->TestEqual(TEXT("Decision belongs to the server lease"),Decisions[0].Handle,Self->Handle);
                        Self->Test->TestEqual(TEXT("Ban changes live authorization"),Decisions[0].bAllowed,Self->Step==6);
                        if (Self->Step==7) Self->Test->TestEqual(TEXT("Ban reason reaches game server"),Decisions[0].Reason,FString(TEXT("Fixture ban reason")));
                    }
                    Self->Next();
                }
            });
        }
        else if (Step==8)
        {
            bool Confirmed=false;
            Dedicated->EndSession(Handle,Snapshot,true,[&Confirmed](){Confirmed=true;});
            Test->TestFalse(TEXT("Client completion cannot precede the acknowledged final save"),Confirmed);
            Test->TestTrue(TEXT("Final save drains within test deadline"),Dedicated->Drain(25));
            Test->TestTrue(TEXT("Client completion follows successful revocation and final-save retry"),Confirmed);
            Test->TestFalse(TEXT("Shutdown waits until revocation and failed final save recover"),Dedicated->HasPendingWork());
            Front->InvalidateSession();
            Test->TestFalse(TEXT("Server logout clears both frontend credentials"),Front->CanResumeSession());
            Next();
        }
        else if (Step==5)
        {
            // Retry of the lost acknowledgement is in flight while 100 callers
            // submit successors. Only the newest accepted snapshot is sent.
            Snapshot.Experience=88;
            for(int32 I=0;I<100;++I)
            {
                auto State=Snapshot;State.Experience=25+I;
                Dedicated->Save(Handle,State,false,[Weak,I](const FCelestFrontendError& Error)
                {
                    if(auto Self=Weak.Pin())
                    {
                        if(I<64)Self->Test->TestTrue(TEXT("Accepted coalesced save confirmed"),Error.Code.IsEmpty());
                        else Self->Test->TestEqual(TEXT("Excess callbacks receive bounded backpressure"),Error.Code,FString(TEXT("SAVE_BACKPRESSURE")));
                        if(++Self->SaveCallbacks==100)Self->Next();
                    }
                });
            }
        }
        else Dedicated->Save(Handle, Snapshot, false, [Weak](const FCelestFrontendError& Error)
        {
            if (auto Self = Weak.Pin())
            {
                if (Self->Step == 4) Self->Test->TestEqual(TEXT("Lost acknowledgement is reported"), Error.Code, FString(TEXT("NETWORK_ERROR")));
                else Self->Test->TestTrue(*FString::Printf(TEXT("Save/recovery stage %d: %s"), Self->Step, *Error.Code), Error.Code.IsEmpty());
                Self->Next();
            }
        });
        return false;
    }
private:
    void Next() { Step++; bWaiting = false; }
    FAutomationTestBase* Test;
    UGameInstance* Owner;
    UCelestFrontendApiSubsystem* Front;
    UCelestDedicatedApiSubsystem* Dedicated;
    FString OldUrl, Ticket;
    FGuid Handle;
    FCelestPlayState Snapshot;
    int32 Step = 0;
    int32 SaveCallbacks = 0;
    bool bWaiting = false;
    double Started = 0;
};
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestPlayHttpTest, "Celest.FrontendApi.SyntheticPlayHttp", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCelestPlayHttpTest::RunTest(const FString&)
{
    int32 Port = 0;
    if (!FParse::Value(FCommandLine::Get(), TEXT("CelestFrontendFixturePort="), Port) || Port < 1 || Port > 65535)
    { AddWarning(TEXT("Synthetic play HTTP test skipped; isolated fixture port is required.")); return true; }
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FCelestPlaySequence>(this, Port)); return true;
}
#endif
