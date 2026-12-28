#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "Dive.h"
#include "ShipSettings.h"
#include "PelagicMode.generated.h"

class FSignalMeter;
class UTexture2D;
class UCameraComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class PELAGIC_API APelagicMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    APelagicMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& Error) override;
};

UCLASS()
class PELAGIC_API ASurveyBoat : public APawn
{
    GENERATED_BODY()
public:
    ASurveyBoat();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    FShipSettings Settings;
    const Sea::Dive& GetDive() const { return Dive; }
private:
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Parts;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Water;
    UPROPERTY() TObjectPtr<UTexture2D> Projector;
    Sea::V LastAim, LastLamp;
    void UpdateProjector();
    Sea::Dive Dive;
    void StreamLife();
    Sea::Mesh Living;
    TArray<FVector> LivingPositions, LivingNormals;
    TArray<FVector2D> LivingSurface, LeafCoordinates;
    TArray<FColor> LivingPaint;
    uint32 LifeTick=MAX_uint32, Revision=MAX_uint32;
    bool bHideUI=false;
    bool bMute=false;
    bool bBenchmark=false;
    bool bInputReady=false, bBoostLatch=false, bChecking=false;
    TSharedPtr<FSignalMeter,ESPMode::ThreadSafe> Meter;
    void CheckInput(APlayerController* PC);
    int32 Frame=0, AudioStart=0;
    TArray<double> Samples;
    float Rotor=0;
    double LastTime=0;
    void Present();
    bool bGallery=false, bFilm=false;
    void CaptureGallery();
    void Sample();
};
