#include "DiveHUD.h"

#include "CanvasItem.h"
#include "Components/AudioComponent.h"
#include "Dive.h"
#include "PelagicMode.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"
#include <cmath>

namespace PelagicAudio
{
    constexpr int Rate = 24000;
    constexpr float Tau = 6.28318530718f;

    // A ceramic transducer, the resonating brass frame, and the lamp detent.
    float Strike(float T, float Frequency, float Decay, float Sweep)
    {
        if (T < 0) return 0;
        const float Phase = Frequency * T + Sweep * (1 - std::exp(-43 * T));
        return std::sin(Tau * Phase) * std::exp(-Decay * T) * (1 - std::exp(-650 * T));
    }

    float Sample(int Index, float T)
    {
        switch (Index)
        {
        case 0:
            // Pressure transient and ceramic ring-down. Avoid a piercing sustained tone.
            return .31f*Strike(T,173,12,2.5f)+.14f*Strike(T,453,8,1.8f)+.065f*Strike(T-.084f,449,7,.5f);
        case 1:
            return .21f*Strike(T,318,3.5f,-1)+.093f*Strike(T,805,9,.4f)+.08f*Strike(T-.116f,319,4,0);
        case 2:
            return .28f*Strike(T,213,85,4)+.18f*Strike(T-.032f,912,95,2);
        case 3:
            return .13f*Strike(T,262,9,-1.5f)+.08f*Strike(T-.14f,234,10,-1);
        case 4:
            return .32f*Strike(T,64,15,5)+.18f*Strike(T-.03f,87,20,2)+.06f*Strike(T,395,28,10);
        case 5:
            return .21f*Strike(T,553,5,.5f)+.09f*Strike(T-.12f,1101,7,0);
        default:
            return .15f*Strike(T,636,48,1)+.07f*Strike(T,379,60,.5f);
        }
    }
}

void APelagicHUD::BeginPlay()
{
    Super::BeginPlay();
    InterfaceFont = NewObject<UFont>(this);
    InterfaceFont->FontCacheType = EFontCacheType::Runtime;
    auto& Faces=InterfaceFont->GetMutableInternalCompositeFont().DefaultTypeface;
    auto Append=[&](FName Face,const TCHAR* File)
    {
        const FString Path=FPaths::ProjectContentDir()/TEXT("Type")/File;
        if(FPaths::FileExists(Path))
            Faces.AppendFont(Face,Path,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
    };
    Append(NAME_None,TEXT("Manrope-Medium.ttf"));
    Append(TEXT("Bold"),TEXT("Manrope-Bold.ttf"));
    if(Faces.Fonts.IsEmpty()) InterfaceFont->RuntimeFontSource=ERuntimeFontSource::CoreStyleDefault;
    // Bake the envelopes once. Only the FIFO of a playing voice is mutable.
    constexpr float Durations[] = { 1.0f, 1.8f, 0.16f, .94f, .65f, 1.3f, .16f };
    for (int32 I = 0; I < UE_ARRAY_COUNT(Durations); ++I)
    {
        Samples[I].SetNumUninitialized(FMath::RoundToInt(Durations[I] * PelagicAudio::Rate));
        for (int32 N = 0; N < Samples[I].Num(); ++N)
        {
            const float T = float(N) / PelagicAudio::Rate;
            Samples[I][N] = int16(32767 * PelagicAudio::Sample(I, T));
        }
    }
}

void APelagicHUD::PlayCue(ECue Cue)
{
    const int32 I = static_cast<int32>(Cue);
    const float Volume=MasterGain*CueLevel(Cue);
    if (Samples[I].IsEmpty() || Volume<=0) return;
    if (Voices[I].IsValid()) Voices[I]->Stop();
    USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(PelagicAudio::Rate);
    Wave->NumChannels = 1;
    Wave->Duration = float(Samples[I].Num()) / PelagicAudio::Rate;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples[I].GetData()), Samples[I].Num() * sizeof(int16));
    if (UAudioComponent* Voice = UGameplayStatics::SpawnSound2D(this, Wave, Volume))
    {
        // Procedural waves keep feeding silence after the FIFO drains.
        Voice->StopDelayed(Wave->Duration + 0.05f);
        Voices[I] = Voice;
    }
}

void APelagicHUD::StopCues()
{
    if(OceanVoice.IsValid()) OceanVoice->Stop();
    OceanVoice.Reset();
    OceanWave=nullptr;
    for (auto& Voice : Voices)
        if (Voice.IsValid()) Voice->Stop();
}

// Stream short stereo blocks on the game thread. Smooth the motor through idle and coast.
void APelagicHUD::StreamOcean(const FShipSettings& Mix)
{
    using namespace PelagicAudio;
    if(!OceanWave)
    {
        OceanWave=NewObject<USoundWaveProcedural>(this);
        OceanWave->SetSampleRate(Rate);
        OceanWave->NumChannels=2;
        OceanWave->Duration=INDEFINITELY_LOOPING_DURATION;
    }
    constexpr int Block=1024;
    int16 PCM[Block*2];
    const float Motion=Mix.Open ? 0.f : FMath::Clamp(SpeedMps*.1f,0.f,1.f);
    while(OceanWave->GetAvailableAudioByteCount()<int32(sizeof(PCM)*3))
    {
        for(int I=0; I<Block; ++I)
        {
            Random=1664525u*Random+1013904223u;
            const float White=float(Random>>8)/8388608.f-1;
            Surge+=.032f*(White-Surge);
            Hiss+=.18f*(White-Hiss);
            Revolutions+=(Motion-Revolutions)*.00042f;
            Phase+=Tau*(46+64*Revolutions)/Rate;
            if(Phase>Tau) Phase-=Tau;
            if(Random<320000u && Bubble<.01f) { Bubble=1; BubblePhase=0; BubblePitch=260+Random*.002f; }
            Bubble*=.9993f;
            BubblePhase+=Tau*BubblePitch*(1-.35f*Bubble)/Rate;
            if(BubblePhase>Tau) BubblePhase-=Tau;
            const float Pop=Bubble*(1-Bubble)*.18f*std::sin(BubblePhase);
            const float Water=Surge*.26f+Hiss*.023f;
            const float Motor=(.021f+.068f*Revolutions)*(std::sin(Phase)+.43f*std::sin(Phase*3)+.21f*std::sin(Phase*4))
                +Revolutions*(Hiss-Surge)*.078f;
            const float Sub=Motor*Mix.Engine;
            PCM[I*2]=int16(30000*(Sub+Mix.Ambience*(Water+Pop)));
            PCM[I*2+1]=int16(30000*(Sub+Mix.Ambience*(Water*.88f+Pop*.35f)));
        }
        OceanWave->QueueAudio(reinterpret_cast<const uint8*>(PCM),sizeof(PCM));
    }
    const float Level=MasterGain*(Mix.Open?.44f:1.f);
    if(!OceanVoice.IsValid())
        OceanVoice=UGameplayStatics::SpawnSound2D(this,OceanWave,Level);
    else OceanVoice->SetVolumeMultiplier(Level);
}

void APelagicHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    StopCues();
    Super::EndPlay(Reason);
}

void APelagicHUD::UpdateDive(float Depth, float Speed, FVector, float DistanceM,
                             float PulseAge, bool bFound, bool bLamp, int, bool bHiddenUI, bool bMute)
{
    const double Time = GetWorld()->GetTimeSeconds();
    if (!bReady || (bSuppressed && !bHiddenUI)) GuideStart = Time;
    ASurveyBoat* Boat=Cast<ASurveyBoat>(GetOwningPawn());
    if(!Boat) return;
    FShipSettings& Mix=Boat->Settings;
    const Sea::Dive& Trip=Boat->GetDive();
    bMute=bMute || Mix.Master<=0;
    if(MasterGain!=Mix.Master || SonarGain!=Mix.Sonar || EffectsGain!=Mix.Effects)
    {
        MasterGain=Mix.Master;
        SonarGain=Mix.Sonar;
        EffectsGain=Mix.Effects;
        for(int I=0;I<CueCount;++I)
            if(Voices[I].IsValid())
                Voices[I]->SetVolumeMultiplier(MasterGain*CueLevel(static_cast<ECue>(I)));
    }
    const int Recorded=Trip.station+(Trip.complete?1:0);
    if(bMute && !bSilent) StopCues();
    if(!bMute)
    {
        StreamOcean(Mix);
        if(Mix.PreviewSignal) PlayCue(ECue::Sonar);
        if(bWasOpen!=Mix.Open || LastTab!=Mix.Tab) PlayCue(ECue::Console);
        if(Trip.missed && !bMissed) PlayCue(ECue::Return);
        if(Recorded>LastSample || Trip.samples>LastCollection) PlayCue(ECue::Sample);
        if(Trip.impact>.18f && Time-LastImpact>.68 && !Mix.Open) {PlayCue(ECue::Impact); LastImpact=Time;}
    }
    Mix.PreviewSignal=false;
    bWasOpen=Mix.Open;
    LastTab=Mix.Tab;
    LastSample=Recorded;
    LastCollection=Trip.samples;
    bMissed=Trip.missed;
    if (!bMute && bReady)
    {
        if (PulseAge < PingAge && PulseAge < 0.5f) PlayCue(ECue::Sonar);
        if (bFound && !bContact) PlayCue(ECue::Beacon);
        if (bLight != bLamp) PlayCue(ECue::Switch);
    }

    if(bReady && bLight!=bLamp) LampChanged=Time;
    if(bReady && bSilent!=bMute) AudioChanged=Time;
    DepthM = Depth;
    SpeedMps = Speed;
    RangeM = DistanceM;
    PingAge = PulseAge;
    bContact = bFound;
    bLight = bLamp;
    bSilent = bMute;
    bSuppressed = bHiddenUI;
    bReady = true;
}

void APelagicHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!bReady || !Canvas || !InterfaceFont || !PlayerOwner) return;
    ASurveyBoat* Boat=Cast<ASurveyBoat>(GetOwningPawn());
    if(!Boat) return;
    auto& Opt=Boat->Settings;
    if(Opt.Open) {Opt.Draw(Canvas,InterfaceFont); return;}
    if(bSuppressed) return;
    const Sea::Dive& Trip=Boat->GetDive();


    const float S=FMath::Min(Canvas->ClipX/1440.f,Canvas->ClipY/810.f)*Opt.UIScale;
    if(S<=0) return;
    const float W=Canvas->ClipX/S,H=Canvas->ClipY/S;
    const FLinearColor Ink(.001f,.006f,.009f),White=FLinearColor::White;
    const FLinearColor Foam=Opt.HighContrast ? FLinearColor(.58f,1.f,.88f) : FLinearColor(.23f,1,.79f);
    const float Y=H-47;
    const double Now=GetWorld()->GetTimeSeconds();
    const bool Cooling=PingAge<Sea::PingCooldown;

    // A single feathered edge keeps text legible over both open water and bright coral.
    const FVector2D Zero=FVector2D::ZeroVector;
    const FCanvasTileItem WhiteTile(Zero,Zero,FLinearColor::White);
    FCanvasTriangleItem Shade(Zero,Zero,Zero,WhiteTile.Texture);
    Shade.BlendMode=SE_BLEND_Translucent;
    Shade.TriangleList.Reset(2);
    const FLinearColor Bottom=Ink.CopyWithNewOpacity(Opt.HighContrast ? .99f : .76f);
    const FLinearColor Clear=Ink.CopyWithNewOpacity(0);
    const FVector2D A(0,(H-139)*S),B(W*S,A.Y),C(W*S,H*S),D(0,H*S);
    auto Triangle=[&](FVector2D P,FVector2D Q,FVector2D R,FLinearColor Middle)
    {
        auto& T=Shade.TriangleList.AddDefaulted_GetRef();
        T.V0_Pos=P; T.V1_Pos=Q; T.V2_Pos=R;
        T.V0_UV=T.V1_UV=T.V2_UV=Zero;
        T.V0_Color=Clear; T.V1_Color=Middle; T.V2_Color=Bottom;
    };
    Triangle(A,B,C,Clear);
    Triangle(A,C,D,Bottom);
    Canvas->DrawItem(Shade);
    auto Label=[&](float X,const FString& Text,float Size,FLinearColor Tint,float Width,float Anchor,bool Bold=false)
    {
        FSlateFontInfo Type(InterfaceFont.Get(),FMath::Max(8.f,Size*S),Bold ? FName(TEXT("Bold")) : NAME_None);
        const float Pixels=ShipType::Fit(Type,Text,Width*S);
        FCanvasTextItem Item(FVector2D(X*S-Anchor*Pixels,Y*S),FText::FromString(Text),Type,Tint);
        Item.bCentreY=true;
        Item.EnableShadow(Ink.CopyWithNewOpacity(.94f*Tint.A),FVector2D(1,1)*S);
        Canvas->DrawItem(Item);
    };

    // Depth is permanent. All other telemetry yields to a recent pilot action.
    Label(43,FString::Printf(TEXT("%.1f m"),DepthM),19,White,106,0,true);
    FString Status;
    if(Now-AudioChanged<1.6) Status=bSilent ? TEXT("Muted") : TEXT("Sound on");
    else if(Now-LampChanged<1.6) Status=bLight ? TEXT("Light on") : TEXT("Light off");
    else if(SpeedMps>.3f) Status=FString::Printf(TEXT("%.1f m/s"),SpeedMps);
    if(!Status.IsEmpty()) Label(159,Status,15,White,110,0);

    if(Opt.Markers && !Trip.complete)
    {
        // A rotating course arrow at the edge works even with a target behind the boat.
        const Sea::V Dst=Trip.beacon-Trip.sub;
        const float Angle=FMath::Atan2(Dst.y,Dst.x)-Trip.yaw;
        const float X=W-52,DX=FMath::Sin(Angle),DY=-FMath::Cos(Angle);
        for(float Side:{-1.f,1.f})
            DrawLine((X+DX*8)*S,(Y+DY*8)*S,(X-DX*5+Side*DY*7)*S,(Y-DY*5-Side*DX*7)*S,Foam,FMath::Max(1.5f,2.4f*S));
        const TCHAR* Stations[]={TEXT("The Nursery"),TEXT("Ember Shelf"),TEXT("The Veil")};
        const FString Destination=FString::Printf(TEXT("%s   %.0f m"),Stations[Trip.station],RangeM);
        Label(W-77,Destination,16,White,226,1);
    }

    // Reserve a single line. The action here must match the interaction consumed by Dive.
    auto Key=[](const FKey& K){return ShipType::KeyName(K);};
    static const bool Timed=FParse::Param(FCommandLine::Get(),TEXT("DiveBench"));
    const float Age=Timed ? Trip.age : float(Now-GuideStart);
    FString Action;
    if(bContact && !Trip.complete) Action=FString::Printf(TEXT("%s   Record signal"),*Key(Opt.Interact));
    else if(Trip.sampleFlash>0) Action=FString::Printf(TEXT("Collected   ·   %d total"),Trip.samples);
    else if(!Trip.complete && bMissed && PingAge<2.4f)
        Action=Cooling ? TEXT("No signal   ·   Recharging") : TEXT("No signal   ·   Move within 13 m");
    else if(!Trip.complete && Cooling)
        Action=PingAge<Sea::PulseDuration ? TEXT("Listening") : TEXT("Recharging");
    else if(Trip.nearby==1) Action=FString::Printf(TEXT("%s   Harvest"),*Key(Opt.Interact));
    else if(Trip.nearby==2) Action=FString::Printf(TEXT("%s   Catch fish"),*Key(Opt.Interact));
    else if(Trip.complete) Action=FString::Printf(TEXT("Survey complete   ·   %s   Dive again"),*Key(Opt.Reset));
    else if(RangeM<=Sea::ScanRange) Action=FString::Printf(TEXT("%s   Send sonar"),*Key(Opt.Ping));
    else if(Opt.Hints && Age<10)
    {
        if(Age<4) Action=FString::Printf(TEXT("%s %s %s %s   Move"),*Key(Opt.Forward),*Key(Opt.Left),*Key(Opt.Reverse),*Key(Opt.Right));
        else if(Age<7) Action=FString::Printf(TEXT("%s   Rise   ·   %s   Dive"),*Key(Opt.Rise),*Key(Opt.Descend));
        else Action=TEXT("Esc   Settings");
    }
    if(!Action.IsEmpty())
        Label(W*.5f,Action,17,(bContact || Trip.sampleFlash>0 || Trip.nearby) ? Foam : White,W-636,.5f,true);
}
