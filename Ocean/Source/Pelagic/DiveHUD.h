#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DiveHUD.generated.h"

class UAudioComponent;
class UFont;
class USoundWaveProcedural;
struct FShipSettings;

UCLASS()
class PELAGIC_API APelagicHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void DrawHUD() override;
    void UpdateDive(float Depth, float Speed, FVector BeaconWorldCm, float DistanceM,
                    float PulseAge, bool bFound, bool bLamp, int Style, bool bHiddenUI, bool bMute);

private:
    UPROPERTY(Transient)
    TObjectPtr<UFont> DialFont;

    enum class ECue : uint8 { Sonar, Beacon, Switch, Return, Impact, Sample, Console, Count };
    static constexpr int CueCount=int(ECue::Count);
    void StreamOcean(const FShipSettings& Mix);
    UPROPERTY(Transient) TObjectPtr<USoundWaveProcedural> OceanWave;
    TWeakObjectPtr<UAudioComponent> OceanVoice;
    uint32 Random=53181;
    float Surge=0, Hiss=0, Phase=0, Bubble=0, BubblePhase=0, BubblePitch=0, Revolutions=0;
    float MasterGain=1, SonarGain=1, EffectsGain=1;
    double LastImpact=-10;
    int LastSample=0, LastTab=0;
    bool bMissed=false, bWasOpen=false;
    float CueLevel(ECue Cue) const
    {
        return (Cue==ECue::Sonar || Cue==ECue::Return || Cue==ECue::Beacon)?SonarGain:EffectsGain;
    }
    void PlayCue(ECue Cue);
    void StopCues();
    TWeakObjectPtr<UAudioComponent> Voices[CueCount];
    TArray<int16> Samples[CueCount];

    FVector Target = FVector::ZeroVector;
    float DepthM = 0, SpeedMps = 0, RangeM = 0, PingAge = 100;
    double GuideStart = 0, ContactTime = -100;
    int32 Look = 0;
    bool bReady = false, bContact = false, bLight = false, bSuppressed = false, bSilent = false;
};
