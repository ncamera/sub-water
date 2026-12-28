#include "PelagicMode.h"
#include "AudioDevice.h"
#include "ISubmixBufferListener.h"
#include "Camera/CameraComponent.h"
#include <atomic>
#include "DiveHUD.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerInput.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Pelagic, "Pelagic");

// Measure only this game's main mix during automation. No device samples leave the mixer.
class FSignalMeter final : public ISubmixBufferListener
{
public:
    std::atomic<int> Peak{0}, Buffers{0}, Audible{0}, LastSignal{0};
    void OnNewSubmixBuffer(const USoundSubmix*,float* Audio,int32 Count,int32,const int32,double) override
    {
        float Level=0;
        for(int32 I=0;I<Count;++I) Level=FMath::Max(Level,FMath::Abs(Audio[I]));
        const int Value=int(Level*10000);
        if(Value>Peak.load()) Peak.store(Value);
        if(Value>10) { ++Audible; LastSignal.store(Buffers.load()+1); }
        ++Buffers;
    }
};

namespace
{
FVector Vector(Sea::V V) { return FVector(V.x,V.y,V.z); }
FVector Cm(Sea::V V) { return Vector(V)*100; }
FLinearColor Parameter(Sea::V V) { return {V.x,V.y,V.z,1}; }

void Upload(UProceduralMeshComponent& Component,int32 Id)
{
    Sea::Mesh Mesh;
    Sea::BuildPart(Mesh,Id);
    TArray<FVector> Points,Normals;
    TArray<FVector2D> Surface,LocalXY,LocalZ;
    TArray<FColor> Paint;
    TArray<int32> Faces;
    for(const auto& V : Mesh.vertices)
    {
        Points.Add(Cm(V.p));
        Normals.Add(Vector(V.n));
        Paint.Emplace(uint8(V.rgb>>16),uint8(V.rgb>>8),uint8(V.rgb),255);
        Surface.Emplace(V.glow,Id);
        LocalXY.Emplace(V.p.x,V.p.y);
        LocalZ.Emplace(V.p.z,V.motion);
    }
    Faces.Append(Mesh.indices.data(),int32(Mesh.indices.size()));
    Component.CreateMeshSection(0,Points,Faces,Normals,Surface,LocalXY,LocalZ,{},Paint,{},false);
    Component.SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Component.SetCastShadow(false);
    if(Id>=Sea::Ray) Component.SetBoundsScale(1.6f);
}
}

APelagicMode::APelagicMode()
{
    DefaultPawnClass=ASurveyBoat::StaticClass();
    HUDClass=APelagicHUD::StaticClass();
}
void APelagicMode::InitGame(const FString& MapName,const FString& Options,FString& Error)
{
    Super::InitGame(MapName,Options,Error);
    GetWorld()->SpawnActor<APlayerStart>();
}

ASurveyBoat::ASurveyBoat()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Sea")));
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Lens"));
    Camera->SetupAttachment(RootComponent);
    Camera->FieldOfView=83;
    Camera->PostProcessSettings.bOverride_BloomIntensity=true;
    Camera->PostProcessSettings.BloomIntensity=.47f;
    Camera->PostProcessSettings.bOverride_VignetteIntensity=true;
    Camera->PostProcessSettings.VignetteIntensity=.28f;
}

void ASurveyBoat::BeginPlay()
{
    Super::BeginPlay();
    SetActorTransform(FTransform::Identity);
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Pelagic.M_Pelagic"));
    if(!Material)
    {
        UE_LOG(LogTemp,Error,TEXT("Missing ocean material. Run Ocean/dev.ps1 prepare."));
        return;
    }
    Water=UMaterialInstanceDynamic::Create(Material,this);
    for(int32 Id=0; Id<Sea::PartCount; ++Id)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(this);
        Part->SetupAttachment(RootComponent);
        Part->RegisterComponent();
        Parts.Add(Part);
        Upload(*Part,Id);
        Part->SetMaterial(0,Water);
    }
    bBenchmark=FParse::Param(FCommandLine::Get(),TEXT("DiveBench"));
    if(bBenchmark)
    {
        FParse::Value(FCommandLine::Get(),TEXT("WaterDetail="),Settings.Detail);
        Settings.Detail=FMath::Clamp(Settings.Detail,0,2);
        UE_LOG(LogTemp,Display,TEXT("Pelagic benchmark water detail %d"),Settings.Detail);
    }
    bChecking=FParse::Param(FCommandLine::Get(),TEXT("DiveCheck"));
    bMute=bHideUI=bBenchmark && !FParse::Param(FCommandLine::Get(),TEXT("DiveInstruments"));
    // A saved mute or zero gain must be in force before the first sound is started.
    if(bBenchmark) Present();
    UE_LOG(LogTemp,Display,TEXT("Pelagic scene ready"));
}

void ASurveyBoat::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!Water) return;
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC) return;
    if(bBenchmark)
    {
        Sample();
        return;
    }
    if(!PC->PlayerInput) return;
    if(!bInputReady)
    {
        if(!bChecking) Settings.Load(PC);
        else
        {
            Settings.Mute=true;
            LastTime=FPlatformTime::Seconds();
            if(auto Audio=GetWorld()->GetAudioDevice())
            {
                Meter=MakeShared<FSignalMeter,ESPMode::ThreadSafe>();
                Audio->RegisterSubmixBufferListener(Meter.ToSharedRef(),Audio->GetMainSubmixObject());
            }
        }
        PC->SetInputMode(FInputModeGameOnly());
        // Isolate synthetic controller events from live desktop motion during automation.
        if(bChecking) GetWorld()->GetGameViewport()->SetIgnoreInput(true);
        PC->bShowMouseCursor=false;
        bInputReady=true;
        Present();
        return;
    }
    if(bChecking)
    {
        CheckInput(PC);
        if(Frame<4) {Present(); return;}
    }
    const bool WasOpen=Settings.Open;
    Settings.Tick(PC,DeltaSeconds);
    if(bChecking && WasOpen!=Settings.Open) GetWorld()->GetGameViewport()->SetIgnoreInput(true);
    if(WasOpen || Settings.Open)
    {
        bBoostLatch=false;
        Present();
        return;
    }
    Sea::Controls Input;
    const auto Held=[PC](FKey K){return PC->IsInputKeyDown(K);};
    const auto Tap=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    Input.throttle=Held(Settings.Forward)-Held(Settings.Reverse);
    Input.strafe=Held(Settings.Right)-Held(Settings.Left);
    Input.lift=Held(Settings.Rise)-Held(Settings.Descend);
    Input.turn=Sea::MouseRadians(PC->PlayerInput->GetRawKeyValue(EKeys::MouseX),Settings.SensitivityX);
    Input.tilt=Sea::MouseRadians(PC->PlayerInput->GetRawKeyValue(EKeys::MouseY),Settings.SensitivityY)*(Settings.InvertY?-1.f:1.f);
    Input.chaseDistance=Settings.ChaseDistance;
    Input.reducedMotion=Settings.ReducedMotion;
    Input.levelTravel=Settings.LevelTravel;
    if(Tap(Settings.Boost)) bBoostLatch=!bBoostLatch;
    Input.boost=Settings.ToggleBoost?bBoostLatch:Held(Settings.Boost);
    Input.ping=Tap(Settings.Ping);
    Input.light=Tap(Settings.Light);
    Input.interact=Tap(Settings.Interact);
    if(Tap(Settings.Reset)) {Dive=Sea::Dive{}; bBoostLatch=false;}
    if(Tap(Settings.Style1)) Dive.style=0;
    if(Tap(Settings.Style2)) Dive.style=1;
    if(Tap(Settings.Style3)) Dive.style=2;
    if(Tap(Settings.HideHUD)) bHideUI=!bHideUI;
    if(Tap(Settings.MuteKey)) Settings.ToggleMute();
    Dive.Step(DeltaSeconds,Input);
    Rotor=FMath::Fmod(Rotor+DeltaSeconds*(.75f+Sea::Length(Dive.velocity)*.86f),UE_TWO_PI);
    Present();
}

void ASurveyBoat::Present()
{
    Camera->FieldOfView=Settings.Fov;
    Camera->PostProcessSettings.BloomIntensity=Settings.Bloom;
    Camera->PostProcessSettings.VignetteIntensity=Settings.Vignette;
    FRotator Heading=Vector(Dive.Forward()).Rotation();
    Heading.Roll=FMath::RadiansToDegrees(Dive.bank);
    const FVector Starboard=Heading.RotateVector(FVector::RightVector);
    Water->SetVectorParameterValue(TEXT("Starboard"),FLinearColor(Starboard.X,Starboard.Y,Starboard.Z));
    Parts[Sea::Vessel]->SetWorldLocationAndRotation(Cm(Dive.sub),Heading);
    Parts[Sea::Ray]->SetWorldLocation(Cm(Dive.RayCenter()));
    Camera->SetWorldLocationAndRotation(Cm(Dive.camera),Vector(Dive.Sight()).Rotation());
    Water->SetVectorParameterValue(TEXT("Optics"),FLinearColor(Settings.Caustics,Settings.Detail,Settings.ReducedMotion?1.f:0.f));
    Water->SetVectorParameterValue(TEXT("Signal"),Parameter(Dive.beacon));
    Parts[Sea::Plankton]->SetVisibility(Settings.Detail>0);
    Water->SetVectorParameterValue(TEXT("OceanState"),FLinearColor(Dive.age,Dive.style,Dive.found?1.f:0.f));
    Water->SetVectorParameterValue(TEXT("HullPoint"),Parameter(Dive.sub));
    Water->SetVectorParameterValue(TEXT("Heading"),Parameter(Dive.Forward()));
    Water->SetVectorParameterValue(TEXT("PulseOrigin"),Parameter(Dive.origin));
    Water->SetVectorParameterValue(TEXT("Controls"),FLinearColor(Dive.lamp?1.f:0.f,Dive.pulse,Rotor));
    if(auto* PC=Cast<APlayerController>(GetController()))
    {
        if(auto* HUD=Cast<APelagicHUD>(PC->GetHUD()))
        {
            HUD->UpdateDive(84-Dive.sub.z,Sea::Length(Dive.velocity),Cm(Dive.beacon),
                Sea::Length(Dive.beacon-Dive.sub),Dive.pulse,Dive.found,Dive.lamp,Dive.style,bHideUI,bMute || Settings.Mute);
        }
    }
}

void ASurveyBoat::Sample()
{
    constexpr int32 Warmup=180, Count=600, Cycle=Warmup+Count;
    const double Now=FPlatformTime::Seconds();
    const int32 Phase=Frame%Cycle;
    if(Phase==0)
    {
        Dive=Sea::Dive{};
        Dive.style=Frame/Cycle;
        Samples.Reset();
    }
    Sea::Controls Motion;
    Motion.throttle=Phase>=Warmup && Phase<Warmup+230 ? .93f : 0.f;
    Motion.strafe=Phase>=Warmup+240 && Phase<Warmup+310 ? .34f : 0.f;
    Motion.ping=Phase==Warmup+320;
    Motion.light=Phase==Warmup+120 || Phase==Warmup+210;
    Dive.Step(1.f/60.f,Motion);
    Rotor=Phase*.021f;
    Present();
    const FString Prefix=bHideUI ? TEXT("Style") : TEXT("Dive");
    if(Phase==80)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("%s%d.png"),*Prefix,Dive.style),true,false);
    }
    if(Phase>=Warmup) Samples.Add((Now-LastTime)*1000.);
    LastTime=Now;
    ++Frame;
    if(Phase+1!=Cycle) return;
    if(!Dive.found)
    {
        UE_LOG(LogTemp,Error,TEXT("Benchmark did not reach the beacon"));
        FPlatformMisc::RequestExitWithStatus(false,2);
        return;
    }
    FString Values=TEXT("frame,ms\n");
    for(int32 I=0;I<Samples.Num();++I) Values+=FString::Printf(TEXT("%d,%.4f\n"),I,Samples[I]);
    FFileHelper::SaveStringToFile(Values,*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("%s%d.csv"),*Prefix,Dive.style)));
    Samples.Sort();
    UE_LOG(LogTemp,Display,TEXT("Pelagic benchmark %d p50 %.3f p95 %.3f p99 %.3f ms"),Dive.style,
        (Samples[Count/2-1]+Samples[Count/2])*.5,Samples[Count*95/100-1],Samples[Count*99/100-1]);
    if(Frame==3*Cycle) FPlatformMisc::RequestExit(false);
}

// Test through the controller and PlayerInput stack, without touching OS devices or user bindings.
void ASurveyBoat::CheckInput(APlayerController* PC)
{
    ++Frame;
    auto* Viewport=GetWorld()->GetGameViewport()->Viewport;
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Fail=[&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Error,TEXT("DiveCheck failed at %d: %s yaw %f pitch %f tab %d"),Frame,Reason,Dive.yaw,Dive.pitch,Settings.Tab);
        FPlatformMisc::RequestExitWithStatus(false,3);
    };
    auto Press=[&](FKey Key,bool Down)
    {
        PC->InputKey(FInputKeyEventArgs(Viewport,Device,Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto Motion=[&](float X,float Y)
    {
        PC->InputKey(FInputKeyEventArgs(Viewport,Device,EKeys::MouseX,X,.016f,1,FPlatformTime::Cycles64()));
        PC->InputKey(FInputKeyEventArgs(Viewport,Device,EKeys::MouseY,Y,.016f,1,FPlatformTime::Cycles64()));
    };
    if(Frame<=3)
    {
        if(!Meter || FPlatformTime::Seconds()-LastTime>10) { Fail(TEXT("audio device or callback timeout")); return; }
        const int N=Meter->Buffers.load();
        if(Frame==1)
        {
            if(N<8) { --Frame; return; }
            if(Meter->Audible.load()!=0) Fail(TEXT("muted startup"));
            if(!PC->PlayerInput->GetBind(EKeys::F5).IsEmpty() || !PC->PlayerInput->GetBind(EKeys::F9).IsEmpty())
                Fail(TEXT("conflicting engine debug commands"));
            Settings.Mute=false;
            AudioStart=N;
        }
        else if(Frame==2)
        {
            if(N-AudioStart<26) { --Frame; return; }
            if(Meter->Audible.load()<12) Fail(TEXT("missing sustained ocean mix"));
            Settings.Mute=true;
            AudioStart=N;
        }
        else
        {
            if(N-AudioStart<25) { --Frame; return; }
            if(N-Meter->LastSignal.load()<10) Fail(TEXT("mute failed to silence the mix"));
            UE_LOG(LogTemp,Display,TEXT("DiveCheck muted startup, %d audible ambient buffers, %d silent after mute"),
                Meter->Audible.load(),N-Meter->LastSignal.load());
            Settings.Mute=false;
        }
        return;
    }
    if(Frame==20)
    {
        if(!FShipSettings::SmokeTest()) Fail(TEXT("bindings, reset or preview"));
        Motion(100,-50);
    }
    if(Frame==24)
    {
        if(!FMath::IsNearlyEqual(Dive.yaw,.12f,.001f) || !FMath::IsNearlyEqual(Dive.pitch,-.06f,.001f))
            Fail(TEXT("raw input or idle drift"));
        Settings.SensitivityX=2;
        Settings.InvertY=true;
        Motion(-50,-50);
    }
    if(Frame==29)
    {
        if(FMath::Abs(Dive.yaw)+FMath::Abs(Dive.pitch)>.002f) Fail(TEXT("inversion or sensitivity"));
        Press(EKeys::F,true);
    }
    if(Frame==30) Press(EKeys::F,false);
    if(Frame==32 && Dive.lamp) Fail(TEXT("lamp key"));
    if(Frame==40 || Frame==780) Press(EKeys::Escape,true);
    if(Frame==41 || Frame==781) Press(EKeys::Escape,false);
    if(Frame==50) Press(EKeys::W,true);
    if(Frame==70) Press(EKeys::W,false);
    for(int I=0; I<6; ++I)
    {
        if(Frame==145+120*I)
        {
            if(!Settings.Open || Settings.Tab!=I || Sea::Length(Dive.sub)>.01f) Fail(TEXT("menu input or input leak"));
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Panel%d.png"),I),true,false);
        }
        if(I<5 && Frame==160+120*I) Press(EKeys::Tab,true);
        if(I<5 && Frame==161+120*I) Press(EKeys::Tab,false);
    }
    if(Frame==790)
    {
        if(Settings.Open) {Fail(TEXT("menu close")); return;}
        if(Meter)
        {
            if(auto Audio=GetWorld()->GetAudioDevice())
                Audio->UnregisterSubmixBufferListener(Meter.ToSharedRef(),Audio->GetMainSubmixObject());
            UE_LOG(LogTemp,Display,TEXT("DiveCheck audio buffers %d peak %.4f"),Meter->Buffers.load(),Meter->Peak.load()*.0001f);
        }
        if(!Meter || Meter->Peak.load()<20 || Meter->Peak.load()>=10000)
        {
            Fail(TEXT("main audio mix silent, clipped or missing"));
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("DiveCheck passed: raw motion, inversion, sensitivity, lamp, keyboard tabs, pause and resume"));
        FPlatformMisc::RequestExit(false);
    }
}
