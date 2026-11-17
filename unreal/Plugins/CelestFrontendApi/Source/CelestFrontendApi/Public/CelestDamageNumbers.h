#pragma once
#include "CoreMinimal.h"
#include "CelestCombatHit.h"
#include "Blueprint/UserWidget.h"
#include "CelestDamageNumbers.generated.h"

namespace CelestDamageNumbers
{
    constexpr float Lifetime=3.f;
    constexpr float FadeStart=2.5f;
    inline float Opacity(float Age) { return FMath::Clamp((Lifetime-Age)/(Lifetime-FadeStart),0.f,1.f); }
    inline bool Periodic(const FDamageEvent& Event)
    { return Event.IsOfType(FCelestDamageEvent::ClassID)&&static_cast<const FCelestDamageEvent&>(Event).bPeriodic; }
}

UENUM()
enum class ECelestDamageFeedback : uint8
{
    Damage,
    Missed,
    Dodged
};

UCLASS()
class CELESTFRONTENDAPI_API UCelestDamageNumbers : public UUserWidget
{
    GENERATED_BODY()
public:
    void AddNumber(AActor* Target,FVector Anchor,double Damage,bool bPeriodic,bool bIncoming,bool bCritical=false,bool bHealing=false,ECelestDamageFeedback Feedback=ECelestDamageFeedback::Damage);
    int32 ActiveCount() const { return Numbers.Num(); }
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& Geometry,float Delta) override;
private:
    UPROPERTY() TObjectPtr<class UCanvasPanel> Canvas;
    struct FNumber
    {
        TWeakObjectPtr<AActor> Target;
        TWeakObjectPtr<class UTextBlock> Label;
        FVector LastAnchor,RelativeAnchor;
        FVector2D Offset;
        float Age=0;
        bool bIncoming=false;
    };
    struct FLane
    {
        TWeakObjectPtr<AActor> Target;
        bool bPeriodic=false,bIncoming=false,bHealing=false;
        double Starts[5]={-100,-100,-100,-100,-100};
        double LastUsed=0;
    };
    TArray<FNumber> Numbers;
    TArray<FLane> Lanes;
};
