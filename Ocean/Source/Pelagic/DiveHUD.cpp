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
    auto& Faces=DialFont->GetMutableInternalCompositeFont().DefaultTypeface;
    auto Append=[&](FName Face,const TCHAR* File)
    {
        const FString Path=FPaths::ProjectContentDir()/TEXT("Type")/File;
        if(FPaths::FileExists(Path))
            Faces.AppendFont(Face,Path,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
    };
    Append(NAME_None,TEXT("AlegreyaSans-Medium.ttf"));
    Append(TEXT("Title"),TEXT("Bellefair-Regular.ttf"));
    Append(TEXT("Italic"),TEXT("CrimsonText-SemiBoldItalic.ttf"));
    Append(TEXT("Plate"),TEXT("Plates.ttf"));
    if(Faces.Fonts.IsEmpty()) DialFont->RuntimeFontSource=ERuntimeFontSource::CoreStyleDefault;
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
    const float S=FMath::Min(Canvas->ClipX/1440.f,Canvas->ClipY/810.f)*Opt.UIScale;
    if(S<=0) return;
    const float W=Canvas->ClipX/S, H=Canvas->ClipY/S;
    const FLinearColor Cream=Opt.HighContrast ? FLinearColor::White : FLinearColor(1,.85f,.59f);
    const FLinearColor Gold(1,.32f,.08f), Mint(.32f,.99f,.77f), Ink(.001f,.009f,.018f);
    const FLinearColor Brass=Opt.HighContrast ? Cream : FLinearColor(.63f,.43f,.22f);
    const bool bInReach=RangeM<=Sea::ScanRange, Cooling=PingAge<Sea::PingCooldown;
    const FLinearColor Signal=bContact ? Mint : Gold;
    // Each benchmark leg starts at the same simulation age, independent of frame time.
    static const bool bTimedRun=FParse::Param(FCommandLine::Get(),TEXT("DiveBench"));
    const float Elapsed=bTimedRun ? Trip.age : float(GetWorld()->GetTimeSeconds()-GuideStart);
    const float Fade=Opt.Hints ? FMath::Clamp(12-Elapsed,0.f,1.f) : 0;
    const bool Prompt=Trip.complete || bContact || Cooling || (bMissed && PingAge<4) || bInReach;
    const float Center=W/2;
    auto Label=[&](float X,float Y,const FString& Copy,float Size,FLinearColor Tint,FName Face=NAME_None,float Width=0)
    {
        FSlateFontInfo Type(DialFont.Get(),FMath::Max(8.f,Size*S),Face);
        if(Width>0) ShipType::Fit(Type,Copy,Width*S);
        FCanvasTextItem Item(FVector2D(X*S,Y*S),FText::FromString(Copy),Type,Tint);
        Item.bCentreX=Item.bCentreY=true;
        Item.EnableShadow(Ink.CopyWithNewOpacity(Tint.A*.86f),FVector2D(1,1)*S);
        Canvas->DrawItem(Item);
    };
    auto Line=[&](float X,float Y,float U,float V,FLinearColor Tint,float Stroke=1)
    {
        DrawLine(X*S,Y*S,U*S,V*S,Tint,FMath::Max(1.f,Stroke*S));
    };
    auto Arc=[&](float X,float Y,float R,float Start,float Sweep,FLinearColor Tint,float Width=1)
    {
        const int N=FMath::Max(4,FMath::CeilToInt(FMath::Abs(Sweep)*R/5));
        float A=X+R*FMath::Cos(Start),B=Y+R*FMath::Sin(Start);
        for(int I=1;I<=N;++I)
        {
            const float T=Start+Sweep*I/N;
            const float U=X+R*FMath::Cos(T),V=Y+R*FMath::Sin(T);
            Line(A,B,U,V,Tint,Width);
            A=U; B=V;
        }
    };
    auto Orbit=[&](float X,float Y,float R,FLinearColor Tint){ Arc(X,Y,R,0,Tau,Tint); };
    auto Radial=[&](float X,float Y,float T,float A,float B,FLinearColor Tint,float Stroke=1)
    {
        const float U=FMath::Cos(T),V=FMath::Sin(T);
        Line(X+A*U,Y+A*V,X+B*U,Y+B*V,Tint,Stroke);
    };

    // Soft ink washes under the dials, with the open water between them untouched.
    const FVector2D Zero=FVector2D::ZeroVector;
    const FCanvasTileItem White(Zero,Zero,FLinearColor::White);
    FCanvasTriangleItem Glass(Zero,Zero,Zero,White.Texture);
    Glass.BlendMode=SE_BLEND_Translucent;
    Glass.TriangleList.Reset(384);
    auto Shade=[&](float X,float Y,float RX,float RY,float Opacity)
    {
        const FVector2D O(X*S,Y*S);
        const FLinearColor Core=Ink.CopyWithNewOpacity(Opt.HighContrast ? FMath::Min(1.f,Opacity*2) : Opacity);
        const FLinearColor Clear=Ink.CopyWithNewOpacity(0);
        auto Triangle=[&](FVector2D A,FVector2D B,FVector2D C,FLinearColor BColor,FLinearColor CColor)
        {
            FCanvasUVTri& T=Glass.TriangleList.AddDefaulted_GetRef();
            T.V0_Pos=A; T.V1_Pos=B; T.V2_Pos=C;
            T.V0_UV=T.V1_UV=T.V2_UV=Zero;
            T.V0_Color=Core; T.V1_Color=BColor; T.V2_Color=CColor;
        };
        FVector2D A(RX*S,0);
        for(int I=1;I<=32;++I)
        {
            const FVector2D B(RX*S*FMath::Cos(Tau*I/32),RY*S*FMath::Sin(Tau*I/32));
            const FVector2D U=O+A*.54,V=O+B*.54;
            Triangle(O,U,V,Core,Core);
            Triangle(U,O+A,O+B,Clear,Clear);
            Triangle(U,O+B,V,Clear,Core);
            A=B;
        }
    };
    const float DX=119,DY=H-100,SX=W-91,SY=H-91;
    Shade(DX,DY,173,166,.64f);
    Shade(W-185,SY,269,107,.57f);
    if(Fade>0) Shade(Center,H-39,354,49,.56f*Fade);
    if(Prompt) Shade(Center,76,341,80,.58f);
    Canvas->DrawItem(Glass);

    // A pressure scale with a forked index. The second arc is the log (0–10 m/s).
    constexpr float Start=-3.44f, Sweep=3.74f;
    Arc(DX,DY,79,Start,Sweep,Brass);
    constexpr int MinDepth=65, Span=50;
    for(int I=0;I<=Span;++I)
    {
        const float A=Start+Sweep*I/Span;
        Radial(DX,DY,A,I%5 ? 71 : 65,76,I%5 ? Brass : Cream,I%5 ? 1 : 1.7f);
        if((MinDepth+I)%10==0)
            Label(DX+96*FMath::Cos(A),DY+96*FMath::Sin(A),FString::FromInt(MinDepth+I),10,Cream);
    }
    const float Needle=Start+Sweep*FMath::Clamp((DepthM-MinDepth)/Span,0.f,1.f);
    Radial(DX,DY,Needle,56,87,Gold,2.5f);
    Orbit(DX+83*FMath::Cos(Needle),DY+83*FMath::Sin(Needle),4,Gold);
    Label(DX,DY-37,TEXT("D E P T H"),10,Cream);
    Label(DX,DY-3,FString::Printf(TEXT("%.1f m"),DepthM),25,Cream,TEXT("Title"));
    Label(DX,DY+27,FString::Printf(TEXT("%.1f m/s"),SpeedMps),13,Cream);
    for(int I=0;I<=20;++I)
        Radial(DX,DY,2.52f-I*.095f,50,I%5 ? 54 : 58,SpeedMps>I*.5f ? Gold : Brass,1.4f);
    Label(DX-73,DY+50,TEXT("L"),17,bLight ? Gold : Brass,TEXT("Plate"));
    if(!bLight) Line(DX-81,DY+58,DX-65,DY+42,Cream,1.6f);
    if(bSilent) Label(DX+84,DY+49,TEXT("Muted"),13,Cream,TEXT("Italic"));

    // Plan view relative to the bow. The inner circle is the sonar acquisition range.
    Orbit(SX,SY,50,Brass);
    Orbit(SX,SY,25,Brass);
    for(int I=0;I<32;++I)
        Radial(SX,SY,Tau*I/32,I%8 ? 45 : 40,48,I%8 ? Brass : Cream);
    Line(SX-4,SY+4,SX,SY-6,Cream,2);
    Line(SX+4,SY+4,SX,SY-6,Cream,2);
    if(!Opt.ReducedMotion && PingAge<Sea::PulseDuration)
        Orbit(SX,SY,25*PingAge/Sea::PulseDuration,Mint);
    if(Cooling) Arc(SX,SY,54,-Tau/4,Tau*PingAge/Sea::PingCooldown,Mint,2);
    if(Opt.Markers && !Trip.complete)
    {
        const Sea::V Delta=Trip.beacon-Trip.sub;
        const float Bearing=FMath::Atan2(Delta.y,Delta.x)-Trip.yaw-Tau/4;
        const float R=FMath::Min(43.f,25*RangeM/Sea::ScanRange);
        const float BX=SX+R*FMath::Cos(Bearing),BY=SY+R*FMath::Sin(Bearing);
        Orbit(BX,BY,4,Signal);
        Line(BX-2,BY,BX+2,BY,Signal,3);
    }
    const TCHAR* Stations[]={TEXT("The Orrery"),TEXT("Meridian Gate"),TEXT("Tide Spire")};
    const float StationX=W-249;
    Label(StationX,SY-30,FString::Printf(TEXT("S T A T I O N    %02d"),Trip.station+1),10,Cream);
    Label(StationX,SY,Stations[Trip.station],21,Cream,TEXT("Italic"));
    Label(StationX,SY+29,Trip.complete ? TEXT("Recorded") : bContact ? TEXT("Locked") :
          FString::Printf(TEXT("%.1f m"),RangeM),14,bContact ? Mint : Cream);
    for(int I=0;I<3;++I)
    {
        const float X=StationX+(I-1)*14;
        Orbit(X,SY+53,3,I<LastSample ? Gold : Brass);
        if(I<LastSample) Line(X-2,SY+53,X+2,SY+53,Gold,4);
    }

    // Keep the optical axis clear. When the beacon leaves view, point toward it at the edge.
    FVector2D Pixel;
    const bool bInFront = PlayerOwner->ProjectWorldLocationToScreen(Target, Pixel, true);
    float X = bInFront ? float(Pixel.X) / S : W / 2;
    float Y = bInFront ? float(Pixel.Y) / S : H / 2;
    if (!Opt.Markers || Trip.complete) {}
    else if (!bInFront || X < 40 || X > W - 40 || Y < 140 || Y > H - 212)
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
        Y = FMath::Clamp(Y, 140.f, H - 212);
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
    auto Key=[](const FKey& K){return ShipType::KeyName(K);};
    if(Prompt)
    {
        FString Action;
        if(Trip.complete) Action=FString::Printf(TEXT("Survey complete     ·     %s   Dive again"),*Key(Opt.Reset));
        else if(bContact) Action=FString::Printf(TEXT("%s    Record sample"),*Key(Opt.Interact));
        else if(bMissed && PingAge<4) Action=TEXT("No return    ·    Approach within 13 m");
        else if(Cooling) Action=TEXT("Listening");
        else Action=FString::Printf(TEXT("%s    Send sonar"),*Key(Opt.Ping));
        Label(Center,43,TEXT("S"),17,Signal,TEXT("Plate"));
        Label(Center,79,Action,20,Cream,TEXT("Italic"),532);
    }
    if(Fade>0)
    {
        FString Hint;
        if(Elapsed<4)
            Hint=FString::Printf(TEXT("%s %s %s %s   Move     ·     Esc   Settings"),
                *Key(Opt.Forward),*Key(Opt.Left),*Key(Opt.Reverse),*Key(Opt.Right));
        else if(Elapsed<8)
            Hint=FString::Printf(TEXT("%s   Rise     ·     %s   Dive     ·     %s   Boost"),
                *Key(Opt.Rise),*Key(Opt.Descend),*Key(Opt.Boost));
        else Hint=FString::Printf(TEXT("%s   Sonar within 13 m     ·     %s   Record"),*Key(Opt.Ping),*Key(Opt.Interact));
        Label(Center,H-39,Hint,14,Cream.CopyWithNewOpacity(Fade),NAME_None,FMath::Min(490.f,W-705));
    }
}
