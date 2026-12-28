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

namespace PelagicDials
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
    DialFont = NewObject<UFont>(this);
    DialFont->FontCacheType = EFontCacheType::Runtime;
    const FString Path = FPaths::ProjectContentDir() / TEXT("Type/BarlowSemiCondensed-Medium.ttf");
    if (FPaths::FileExists(Path))
    {
        DialFont->GetMutableInternalCompositeFont().DefaultTypeface.AppendFont(
            NAME_None, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
    }
    else
    {
        DialFont->RuntimeFontSource = ERuntimeFontSource::CoreStyleDefault;
    }

    // Bake the envelopes once. Only the FIFO of a playing voice is mutable.
    constexpr float Durations[] = { 1.0f, 1.8f, 0.16f, .94f, .65f, 1.3f, .16f };
    for (int32 I = 0; I < UE_ARRAY_COUNT(Durations); ++I)
    {
        Samples[I].SetNumUninitialized(FMath::RoundToInt(Durations[I] * PelagicDials::Rate));
        for (int32 N = 0; N < Samples[I].Num(); ++N)
        {
            const float T = float(N) / PelagicDials::Rate;
            Samples[I][N] = int16(32767 * PelagicDials::Sample(I, T));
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
    Wave->SetSampleRate(PelagicDials::Rate);
    Wave->NumChannels = 1;
    Wave->Duration = float(Samples[I].Num()) / PelagicDials::Rate;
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
    using namespace PelagicDials;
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

void APelagicHUD::UpdateDive(float Depth, float Speed, FVector BeaconWorldCm, float DistanceM,
                             float PulseAge, bool bFound, bool bLamp, int Style, bool bHiddenUI, bool bMute)
{
    const double Time = GetWorld()->GetTimeSeconds();
    if (!bReady || (bSuppressed && !bHiddenUI)) GuideStart = Time;
    if (bFound && !bContact) ContactTime = Time;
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
        if(Recorded>LastSample) PlayCue(ECue::Sample);
        if(Trip.impact>.18f && Time-LastImpact>.68 && !Mix.Open) {PlayCue(ECue::Impact); LastImpact=Time;}
    }
    Mix.PreviewSignal=false;
    bWasOpen=Mix.Open;
    LastTab=Mix.Tab;
    LastSample=Recorded;
    bMissed=Trip.missed;
    if (!bMute && bReady)
    {
        if (PulseAge < PingAge && PulseAge < 0.5f) PlayCue(ECue::Sonar);
        if (bFound && !bContact) PlayCue(ECue::Beacon);
        if (bLight != bLamp) PlayCue(ECue::Switch);
    }

    Target = BeaconWorldCm;
    DepthM = Depth;
    SpeedMps = Speed;
    RangeM = DistanceM;
    PingAge = PulseAge;
    Look = FMath::Clamp(Style, 0, 2);
    bContact = bFound;
    bLight = bLamp;
    bSilent = bMute;
    bSuppressed = bHiddenUI;
    bReady = true;
}

void APelagicHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!bReady || !Canvas || !DialFont || !PlayerOwner) return;
    ASurveyBoat* Boat=Cast<ASurveyBoat>(GetOwningPawn());
    if(!Boat) return;
    auto& Opt=Boat->Settings;
    if(Opt.Open) {Opt.Draw(Canvas,DialFont); return;}
    if(bSuppressed) return;
    const Sea::Dive& Trip=Boat->GetDive();

    using namespace PelagicDials;
    const float S = FMath::Min(Canvas->ClipX / 1440.f, Canvas->ClipY / 810.f);
    if (S <= 0) return;
    const float W = Canvas->ClipX / S, H = Canvas->ClipY / S;
    const FLinearColor Cream(1.f, 0.93f, 0.77f), Mint(0.33f, 0.97f, 0.91f);
    const FLinearColor Gold(1.f, 0.61f, 0.20f), Teal(0.09f, 0.36f, 0.39f);
    const FLinearColor Ink(0.002f, 0.018f, 0.028f, 0.82f);
    const double Time = GetWorld()->GetTimeSeconds();
    // Keep the same guide visible across timed runs regardless of wall-clock speed.
    static const bool bTimedRun = FParse::Param(FCommandLine::Get(), TEXT("DiveBench"));
    const float Elapsed = bTimedRun ? 0.f : float(Time - GuideStart);
    const float Fade = Opt.Hints? FMath::Clamp(16 - Elapsed, 0.f, 1.f) : 0.f;

    // Feather the instrument glass into the scene in a single translucent batch.
    {
        const FVector2D Zero = FVector2D::ZeroVector;
        // Reuse the canvas tile's white texture without a direct RenderCore dependency.
        const FCanvasTileItem White(Zero, Zero, FLinearColor::White);
        FCanvasTriangleItem Glass(Zero, Zero, Zero, White.Texture);
        Glass.BlendMode = SE_BLEND_Translucent;
        Glass.TriangleList.Reset(144);
        auto Shade = [&](float X, float Y, float RadiusX, float RadiusY, float Alpha)
        {
            const FVector2D Origin(X * S, Y * S);
            const FLinearColor Core = Ink.CopyWithNewOpacity(Opt.HighContrast ? .97f : Alpha);
            const FLinearColor Clear = Ink.CopyWithNewOpacity(0);
            auto Triangle = [&](FVector2D A, FVector2D B, FVector2D C, FLinearColor BColor, FLinearColor CColor)
            {
                FCanvasUVTri& T = Glass.TriangleList.AddDefaulted_GetRef();
                T.V0_Pos = A; T.V1_Pos = B; T.V2_Pos = C;
                T.V0_UV = T.V1_UV = T.V2_UV = Zero;
                T.V0_Color = Core; T.V1_Color = BColor; T.V2_Color = CColor;
            };
            FVector2D A(RadiusX * S, 0);
            for (int32 J = 1; J <= 8; ++J)
            {
                const float Angle = Tau * J / 32;
                const FVector2D B(RadiusX * S * FMath::Cos(Angle), RadiusY * S * FMath::Sin(Angle));
                const FVector2D U = Origin + A * 0.64, V = Origin + B * 0.64;
                Triangle(Origin, U, V, Core, Core);
                Triangle(U, Origin + A, Origin + B, Clear, Clear);
                Triangle(U, Origin + B, V, Clear, Core);
                A = B;
            }
        };
        Shade(0, 0, 380, 162, 0.46f);
        Shade(W, 0, -296, 186, 0.38f);
        Shade(0, H, 384, -178, 0.82f);
        Shade(W, H, -328, -182, 0.62f);
        if (Fade > 0)
        {
            Shade(W / 2, H, -495, -143, 0.76f * Fade);
            Shade(W / 2, H, 495, -143, 0.76f * Fade);
        }
        Canvas->DrawItem(Glass);
    }
    auto Label = [&](float X, float Y, const FString& Copy, float Size, FLinearColor Tint, bool Center = false)
    {
        if(Opt.HighContrast) Tint=FLinearColor::White.CopyWithNewOpacity(Tint.A);
        const FSlateFontInfo Type(DialFont.Get(), FMath::Max(8.f, Size * S * Opt.UIScale));
        FCanvasTextItem TextItem(FVector2D(X * S, Y * S), FText::FromString(Copy), Type, Tint);
        TextItem.bCentreX = Center;
        TextItem.bCentreY = true;
        TextItem.EnableShadow(Ink.CopyWithNewOpacity(Tint.A * 0.85f), FVector2D(1, 1) * S);
        Canvas->DrawItem(TextItem);
    };
    auto Line = [&](float X, float Y, float U, float V, FLinearColor Tint, float Stroke = 1)
    {
        DrawLine(X * S, Y * S, U * S, V * S, Tint, FMath::Max(1.f, Stroke * S));
    };
    auto Orbit = [&](float X, float Y, float Radius, FLinearColor Tint)
    {
        float A = X + Radius, B = Y;
        for (int32 I = 1; I <= 24; ++I)
        {
            const float U = X + Radius * FMath::Cos(Tau * I / 24);
            const float V = Y + Radius * FMath::Sin(Tau * I / 24);
            Line(A, B, U, V, Tint);
            A = U;
            B = V;
        }
    };

    // The transit mark echoes the armillary at the center of the reef.
    Orbit(56, 56, 15, Mint);
    Line(34, 64, 78, 48, Cream, 1.6f);
    Orbit(66, 52, 3, Gold);
    Label(91, 46, TEXT("P E L A G I C"), 16, Cream);
    const TCHAR* Stations[]={TEXT("The Orrery"),TEXT("Meridian Gate"),TEXT("Tide Spire")};
    Label(91, 77, FString::Printf(TEXT("0%d   /   %s"), Trip.station+1, Stations[Trip.station]), 14, Mint);
    for(int I=0;I<3;++I) Line(92+I*49,100,132+I*49,100,I<LastSample?Gold:Teal,3);
    Label(42,128,TEXT("ESC    Settings"),12,Cream);

    Label(W - 120, 40, TEXT("D E P T H"), 12, Mint, true);
    Label(W - 120, 71, FString::Printf(TEXT("%.1f m"), DepthM), 25, Cream, true);
    const float TickOffset = FMath::Frac(DepthM) * 10;
    for (int32 J = -3; J <= 3; ++J)
    {
        const float Y = 62 + J * 10 - TickOffset;
        const bool bMajor = (FMath::FloorToInt(DepthM) + J) % 5 == 0;
        Line(W - 41, Y, W - (bMajor ? 57 : 49), Y, Teal, 2);
    }
    Line(W - 57, 62, W - 34, 62, Gold, 2);

    Label(42, H - 79, FString::Printf(TEXT("%.1f m/s"), SpeedMps), 19, Cream);
    for (int32 I = 0; I < 20; ++I)
    {
        const float X = 43 + I * 5.5f;
        Line(X, H - 57, X, H - 47, SpeedMps > I * 0.5f ? Mint : Teal, 3);
    }
    Label(165, H - 52, bLight ? TEXT("LAMP  ON") : TEXT("LAMP  OFF"), 12, bLight ? Gold : Cream);
    if (bSilent) Label(165, H - 77, TEXT("MUTED"), 12, Cream);

    const bool bInReach = RangeM <= Sea::ScanRange;
    const FLinearColor Signal = bContact ? Mint : Gold;
    Orbit(W - 60, H - 60, 17, Teal);
    Orbit(W - 60, H - 60, 3, Signal);
    if (!Opt.ReducedMotion && PingAge < 1.4f) Orbit(W - 60, H - 60, 4 + 17 * PingAge, Mint);
    Label(W - 152, H - 72, bContact ? TEXT("LINKED") : TEXT("BEACON"), 11, Signal, true);
    Label(W - 152, H - 48, FString::Printf(TEXT("%.1f m"), RangeM), 17, Cream, true);

    // Keep the optical axis clear. When the beacon leaves view, point toward it at the edge.
    FVector2D Pixel;
    const bool bInFront = PlayerOwner->ProjectWorldLocationToScreen(Target, Pixel, true);
    float X = bInFront ? float(Pixel.X) / S : W / 2;
    float Y = bInFront ? float(Pixel.Y) / S : H / 2;
    if (!Opt.Markers || Trip.complete) {}
    else if (!bInFront || X < 40 || X > W - 40 || Y < 140 || Y > H - 140)
    {
        if (!bInFront)
        {
            FVector Eye;
            FRotator Facing;
            PlayerOwner->GetPlayerViewPoint(Eye, Facing);
            const FVector Relative = Facing.UnrotateVector(Target - Eye);
            X = Relative.Y < 0 ? 40 : W - 40;
            Y = H / 2;
        }
        X = FMath::Clamp(X, 40.f, W - 40);
        Y = FMath::Clamp(Y, 140.f, H - 140);
        const FVector2D Dir = (FVector2D(X, Y) - FVector2D(W, H) * 0.5).GetSafeNormal();
        for (float Side : { -1.f, 1.f })
            Line(X, Y, X - 12 * Dir.X + Side * 7 * Dir.Y, Y - 12 * Dir.Y - Side * 7 * Dir.X, Signal, 2);
    }
    else if (!bContact || PingAge < 2)
    {
        Y -= 37;
        Line(X - 5, Y, X, Y - 7, Signal, 1.5f);
        Line(X + 5, Y, X, Y - 7, Signal, 1.5f);
        Line(X - 5, Y, X, Y + 7, Signal, 1.5f);
        Line(X + 5, Y, X, Y + 7, Signal, 1.5f);
        if (!Opt.ReducedMotion && PingAge < 1) Orbit(X, Y, 11 + 21 * PingAge, Mint);
    }
    auto Key=[](const FKey& K){return K.GetDisplayName(false).ToString();};
    const bool Cooling=PingAge<Sea::PingCooldown;
    const float Center=W/2;
    if(Trip.complete || bContact || Cooling || (bMissed && PingAge<4.f) || bInReach)
    {
        FString Action;
        if(Trip.complete) Action=FString::Printf(TEXT("SURVEY COMPLETE     /     3 OF 3      ·      %s   Dive again"),*Key(Opt.Reset));
        else if(bContact) Action=FString::Printf(TEXT("SIGNAL LOCKED      /      %s   Record sample"),*Key(Opt.Interact));
        else if(bMissed && PingAge<4.f) Action=TEXT("NO RETURN     /     Approach within 13 m");
        else if(Cooling) Action=TEXT("LISTENING");
        else Action=FString::Printf(TEXT("%s     Send sonar"),*Key(Opt.Ping));
        const float Width=FMath::Max(220.f,(Action.Len()*9.f+48)*Opt.UIScale);
        const float Top=H*.103f;
        DrawRect(Ink,(Center-Width/2)*S,(Top-22)*S,Width*S,44*S);
        Label(Center,Top,Action,16,Gold,true);
        const float Charge=FMath::Clamp(PingAge/Sea::PingCooldown,0.f,1.f);
        Line(Center-Width/2,Top+22,Center-Width/2+Width*Charge,Top+22,Mint,2);
    }
    if(Fade>0)
    {
        const FString Hint=Elapsed<8?
            FString::Printf(TEXT("%s%s%s%s   Move     /     %s   Rise     /     %s   Dive     /     %s   Boost"),
                *Key(Opt.Forward),*Key(Opt.Left),*Key(Opt.Reverse),*Key(Opt.Right),*Key(Opt.Rise),*Key(Opt.Descend),*Key(Opt.Boost)):
            FString::Printf(TEXT("%s   Lamp     /     %s   Reset     /     %s   Instruments     /     %s   Mute"),
                *Key(Opt.Light),*Key(Opt.Reset),*Key(Opt.HideHUD),*Key(Opt.MuteKey));
        Label(Center,H-83,Hint,14,Cream.CopyWithNewOpacity(Fade),true);
        const FString Goal=FString::Printf(TEXT("%s   Sonar within 13 m      /      %s   Record each of 3 signals"),*Key(Opt.Ping),*Key(Opt.Interact));
        Label(Center,H-49,Goal,14,Mint.CopyWithNewOpacity(Fade),true);
    }
}
