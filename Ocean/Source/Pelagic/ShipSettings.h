#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class APlayerController;
class UCanvas;
class UFont;
struct FSlateFontInfo;

namespace ShipType
{
    FString KeyName(const FKey& Key,bool Long=false);
    void Fit(FSlateFontInfo& Type,const FString& Text,float Width);
}

struct FShipValues
{
    float Fov=83, SensitivityX=1, SensitivityY=1, ChaseDistance=11.f;
    float Bloom=.47f, Vignette=.28f, Caustics=1, UIScale=1;
    float Master=1, Ambience=1, Engine=1, Effects=1, Sonar=1;
    bool LevelTravel=false, InvertY=false, ToggleBoost=false, ReducedMotion=false;
    bool HighContrast=false, Mute=false, BackgroundAudio=false, Hints=true, Markers=true;
    int Detail=2, AA=2, FrameCap=0, Mode=1;
    float RenderScale=100;
    bool VSync=false;
    FIntPoint Resolution{1920,1080};
    FKey Forward=EKeys::W, Reverse=EKeys::S, Left=EKeys::A, Right=EKeys::D;
    FKey Rise=EKeys::SpaceBar, Descend=EKeys::C, Boost=EKeys::LeftShift;
    FKey Ping=EKeys::E, Light=EKeys::F, Interact=EKeys::Q, Reset=EKeys::R;
    FKey HideHUD=EKeys::H, MuteKey=EKeys::M;
    FKey Style1=EKeys::One, Style2=EKeys::Two, Style3=EKeys::Three;
};

// The boat reads the live values. Only Apply replaces the rollback snapshot.
struct FShipSettings : FShipValues
{
    void Load(APlayerController* PC);
    void Show(APlayerController* PC);
    void Tick(APlayerController* PC,float Dt);
    void Draw(UCanvas* Canvas,UFont* Font);
    void ToggleMute();
    static bool SmokeTest();

    bool Open=false, PreviewSignal=false;
    int Tab=0;

private:
    enum class EDialog { None, Listen, SwapKeys, Video, Quit, Discard, Defaults };
    EDialog Dialog=EDialog::None;
    FShipValues Saved;
    FIntPoint Desktop{1920,1080};
    TArray<FIntPoint> Windows, Screens;
    TArray<FKey> Candidates;
    int Row=0, First=0, Conflict=-1;
    bool Drag=false, Accept=false, GameplayAudio=false;
    float MouseX=-1, MouseY=-1, Scale=1, OriginX=0, OriginY=0;
    float Transition=0, Focus=0, Clock=0, Feedback=0, Repeat=0;
    double Deadline=0;
    FString Notice;

    void ChangeTab(int Index);
    void Select(int Index);
    void Adjust(int Delta,float Ratio=-1);
    void Rebind(FKey Key);
    void Answer(APlayerController* PC,bool Yes);
    void Apply();
    void Save();
    void Close(APlayerController* PC);
    bool Dirty() const;
    void Notify(const FString& Message);
};
