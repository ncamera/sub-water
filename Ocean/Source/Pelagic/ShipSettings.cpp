#include "ShipSettings.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "UnrealClient.h"

namespace
{
using V=FShipValues;
constexpr auto Section=TEXT("Pelagic.Instruments");
constexpr int Visible=7, Bindings=3;
constexpr float RowTop=160, RowHeight=54, Rail=693, Travel=256;
float SliderPosition(float X)
{
    return FMath::Clamp((X-Rail)/Travel,0.f,1.f);
}

void RestoreDisplay(V& Live,const V& Snapshot)
{
    Live.Resolution=Snapshot.Resolution;
    Live.Mode=Snapshot.Mode;
}
constexpr int Limits[]={0,30,45,60,75,90,120,144,165,240};
constexpr const TCHAR* Tabs[]={TEXT("Display"),TEXT("Graphics"),TEXT("Camera"),TEXT("Controls"),TEXT("Audio"),TEXT("Interface")};
constexpr int TabCount=UE_ARRAY_COUNT(Tabs);

struct Option
{
    const TCHAR* Id;
    const TCHAR* Label;
    const TCHAR* Help;
    float V::*Slider=nullptr;
    float Low=0,High=1,Step=.05f;
    bool V::*Switch=nullptr;
    FKey V::*Binding=nullptr;
    int V::*Choice=nullptr;
    TArray<FString> Names;

    float Quantize(float Input) const
    {
        return FMath::Clamp(Low+Step*FMath::RoundToFloat((Input-Low)/Step),Low,High);
    }

    FString Value(const V& State) const
    {
        if(Switch) return State.*Switch ? TEXT("On") : TEXT("Off");
        if(Binding) return (State.*Binding).GetDisplayName().ToString();
        if(Choice) return Names[State.*Choice];
        if(Slider)
        {
            float X=State.*Slider;
            if(Slider==&V::ChaseDistance) return FString::Printf(TEXT("%.1f m"),X);
            if(Slider==&V::Fov) return FString::Printf(TEXT("%.0f°"),X);
            if(Slider==&V::SensitivityX || Slider==&V::SensitivityY) return FString::Printf(TEXT("%.2fx"),X);
            return FString::Printf(TEXT("%.0f%%"),Slider==&V::RenderScale ? X : X*100);
        }
        if(!Id) return TEXT("Play signal");
        return FString::Printf(TEXT("%d  x  %d"),State.Resolution.X,State.Resolution.Y);
    }

    bool Different(const V& A,const V& B) const
    {
        if(Slider) return !FMath::IsNearlyEqual(A.*Slider,B.*Slider,1.e-5f);
        if(Switch) return A.*Switch!=B.*Switch;
        if(Binding) return A.*Binding!=B.*Binding;
        if(Choice) return A.*Choice!=B.*Choice;
        return Id && A.Resolution!=B.Resolution;
    }
};

// One catalog drives navigation, presentation, validation and storage.
#define DIAL(Field,Label,Help,Lo,Hi,Step) {TEXT(#Field),TEXT(Label),TEXT(Help),&V::Field,Lo,Hi,Step}
#define SWITCH_ROW(Field,Label,Help) {TEXT(#Field),TEXT(Label),TEXT(Help),nullptr,0,0,0,&V::Field}
#define KEY_ROW(Field,Label,Help) {TEXT(#Field),TEXT(Label),TEXT(Help),nullptr,0,0,0,nullptr,&V::Field}
#define CHOICE(Field,Label,Help,...) {TEXT(#Field),TEXT(Label),TEXT(Help),nullptr,0,0,0,nullptr,nullptr,&V::Field,{__VA_ARGS__}}

const TArray<Option>& Page(int Index)
{
    static const TArray<Option> Pages[]={
        {
            CHOICE(Mode,"Window mode","Borderless follows the desktop. Test a new mode for 15 seconds before saving.",
                   TEXT("Fullscreen"),TEXT("Borderless"),TEXT("Windowed")),
            {TEXT("Resolution"),TEXT("Resolution"),TEXT("Choose the output size in pixels. Borderless always uses the desktop size.")},
            CHOICE(FrameCap,"Frame rate limit","A lower ceiling can reduce GPU load, heat and fan noise.",
                   TEXT("Unlimited"),TEXT("30 FPS"),TEXT("45 FPS"),TEXT("60 FPS"),TEXT("75 FPS"),TEXT("90 FPS"),
                   TEXT("120 FPS"),TEXT("144 FPS"),TEXT("165 FPS"),TEXT("240 FPS")),
            SWITCH_ROW(VSync,"Vertical sync","Match display refresh to prevent tearing. This may add input latency."),
            DIAL(RenderScale,"Render scale","Render fewer pixels to improve performance. Instruments stay at full resolution.",50,100,5)
        },{
            CHOICE(AA,"Anti-aliasing","FXAA smooths edges cheaply. TAA uses previous frames to reduce shimmer.",
                   TEXT("Off"),TEXT("FXAA"),TEXT("TAA")),
            CHOICE(Detail,"Water detail","Choose the amount of fine shading in the water and across the reef.",
                   TEXT("Low"),TEXT("Medium"),TEXT("High")),
            DIAL(Caustics,"Caustic light","Set the strength of moving light patterns on submerged surfaces.",0,2,.05f),
            DIAL(Bloom,"Bloom","Control the soft glow around bright lamps and sunlight.",0,1,.01f),
            DIAL(Vignette,"Vignette","Darken the edges of the lens. Set to zero for even brightness.",0,1,.01f)
        },{
            DIAL(Fov,"Field of view","Widen the lens to see more of the reef at the edges of the screen.",65,110,1),
            DIAL(ChaseDistance,"Chase distance","Set how far the camera follows behind the vessel in open water.",5,14,.5f),
            DIAL(SensitivityX,"Horizontal sensitivity","Adjust how quickly horizontal mouse movement turns the vessel.",.1f,3,.05f),
            DIAL(SensitivityY,"Vertical sensitivity","Adjust how quickly vertical mouse movement changes pitch.",.1f,3,.05f),
            SWITCH_ROW(InvertY,"Invert vertical look","Reverse the direction of vertical mouse movement."),
            SWITCH_ROW(LevelTravel,"Level travel","Keep forward and reverse thrust horizontal even when looking up or down."),
            SWITCH_ROW(ToggleBoost,"Toggle boost","Press boost once to engage and again to release. Off requires holding the key.")
        },{
            KEY_ROW(Forward,"Forward","Move ahead along the vessel's heading."),
            KEY_ROW(Reverse,"Reverse","Back away from an obstacle."),
            KEY_ROW(Left,"Strafe left","Slide to port without turning."),
            KEY_ROW(Right,"Strafe right","Slide to starboard without turning."),
            KEY_ROW(Rise,"Ascend","Climb vertically toward the surface."),
            KEY_ROW(Descend,"Descend","Dive vertically toward the seabed."),
            KEY_ROW(Boost,"Boost","Increase thrust while travelling."),
            KEY_ROW(Ping,"Sonar","Send a pulse to locate nearby signals."),
            KEY_ROW(Light,"Headlamp","Switch the vessel's lamp on or off."),
            KEY_ROW(Interact,"Interact","Use the nearby target when prompted."),
            KEY_ROW(Reset,"Restart dive","Return the vessel to the start of the dive."),
            KEY_ROW(HideHUD,"Instruments","Hide or show the dive instruments."),
            KEY_ROW(MuteKey,"Mute","Silence all audio or restore the mix."),
            KEY_ROW(Style1,"Sunwell","Switch to Sunwell lighting."),
            KEY_ROW(Style2,"Verdigris","Switch to Verdigris lighting."),
            KEY_ROW(Style3,"Midnight","Switch to Midnight lighting.")
        },{
            SWITCH_ROW(Mute,"Mute all","Silence the entire mix while preserving individual channel levels."),
            DIAL(Master,"Master","Set the overall sound level.",0,1,.05f),
            DIAL(Ambience,"Ambience","Set the level of the surrounding water.",0,1,.05f),
            DIAL(Engine,"Engine","Adjust the level of the vessel's propulsion.",0,1,.05f),
            DIAL(Effects,"Effects","Adjust switches, contacts and interaction sounds.",0,1,.05f),
            DIAL(Sonar,"Sonar","Adjust the level of the sonar pulse.",0,1,.05f),
            SWITCH_ROW(BackgroundAudio,"Audio in background","Keep game audio playing when another window has focus. Applies after saving."),
            {nullptr,TEXT("Test sonar"),TEXT("Listen to a sonar pulse at the current master and sonar levels.")}
        },{
            DIAL(UIScale,"Instrument size","Adjust the size of the dive instruments.",.8f,1.25f,.05f),
            SWITCH_ROW(HighContrast,"High contrast","Increase contrast between instruments, labels and the water behind them."),
            SWITCH_ROW(ReducedMotion,"Reduce motion","Reduce camera motion and remove menu animations."),
            SWITCH_ROW(Hints,"Control hints","Show brief guidance for the current dive controls."),
            SWITCH_ROW(Markers,"Target markers","Show navigation cues for points of interest.")
        }
    };
    static_assert(UE_ARRAY_COUNT(Pages)==TabCount);
    return Pages[Index];
}
#undef DIAL
#undef SWITCH_ROW
#undef KEY_ROW
#undef CHOICE

bool Bindable(const FKey& Key)
{
    // Wheel ticks press and release in one frame. Every binding must support
    // held input because any action can exchange keys with a movement control.
    return Key.IsValid() && Key.IsBindableToActions() && !Key.IsAnalog() && !Key.IsButtonAxis() && !Key.IsTouch() &&
           !Key.IsGamepadKey() && Key!=EKeys::Escape && Key!=EKeys::AnyKey && Key!=EKeys::Tilde;
}

void ApplyBackgroundAudio(bool Enabled)
{
    // FApp also writes Engine.ini. Keep persistence in our user profile only
    // so other launch modes retain their own startup volume.
    constexpr auto Key=TEXT("UnfocusedVolumeMultiplier");
    FString Previous;
    const bool HadValue=GConfig->GetString(TEXT("Audio"),Key,Previous,GEngineIni);
    FApp::SetUnfocusedVolumeMultiplier(Enabled ? 1.f : 0.f);
    if(HadValue) GConfig->SetString(TEXT("Audio"),Key,*Previous,GEngineIni);
    else GConfig->RemoveKey(TEXT("Audio"),Key,GEngineIni);
}

void Render(const V& Values)
{
    if(auto* CVar=IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod")))
        CVar->Set(Values.AA,ECVF_SetByCode);
    if(auto* CVar=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
        CVar->Set(Values.RenderScale,ECVF_SetByCode);
}

void ReadDisplay(V& Values,APlayerController* PC)
{
    auto* User=UGameUserSettings::GetGameUserSettings();
    Values.Mode=User->GetFullscreenMode();
    Values.Resolution=User->GetScreenResolution();
    if(auto* Client=PC->GetWorld()->GetGameViewport())
    {
        if(Client->Viewport && Client->Viewport->GetSizeXY().GetMin()>0)
        {
            Values.Mode=Client->Viewport->GetWindowMode();
            Values.Resolution=Client->Viewport->GetSizeXY();
        }
    }
}
}

void FShipSettings::Load(APlayerController* PC)
{
    auto* User=UGameUserSettings::GetGameUserSettings();
    ReadDisplay(*this,PC);
    VSync=User->IsVSyncEnabled();
    for(int I=0; I<UE_ARRAY_COUNT(Limits); ++I)
        if(Limits[I]==User->GetFrameRateLimit()) FrameCap=I;

    TSet<FKey> Used;
    bool ValidKeys=true;
    for(int I=0;I<TabCount;++I)
    for(const Option& O:Page(I))
    {
        if(O.Slider)
        {
            float X;
            if(GConfig->GetFloat(Section,O.Id,X,GGameUserSettingsIni) && FMath::IsFinite(X))
                this->*O.Slider=O.Quantize(FMath::Clamp(X,O.Low,O.High));
        }
        if(O.Switch && O.Switch!=&V::VSync)
            GConfig->GetBool(Section,O.Id,this->*O.Switch,GGameUserSettingsIni);
        if(O.Choice && O.Choice!=&V::Mode && O.Choice!=&V::FrameCap)
        {
            int X;
            if(GConfig->GetInt(Section,O.Id,X,GGameUserSettingsIni) && O.Names.IsValidIndex(X))
                this->*O.Choice=X;
        }
        if(O.Binding)
        {
            FString Name;
            if(GConfig->GetString(Section,O.Id,Name,GGameUserSettingsIni))
                this->*O.Binding=FKey(FName(*Name));
            const FKey& Key=this->*O.Binding;
            if(!Bindable(Key) || Used.Contains(Key)) ValidKeys=false;
            Used.Add(Key);
        }
    }
    if(!ValidKeys)
    {
        const V Defaults;
        for(const Option& O:Page(Bindings)) this->*O.Binding=Defaults.*O.Binding;
    }
    // Only a normal game loads a profile. PIE shares audio with the editor.
    GameplayAudio=FApp::IsGame() && !GIsEditor;
    if(GameplayAudio) ApplyBackgroundAudio(BackgroundAudio);
    Render(*this);
    Saved=*this;
}

void FShipSettings::Show(APlayerController* PC)
{
    if(Open) return;
    Open=true;
    ReadDisplay(*this,PC);
    Desktop=UGameUserSettings::GetGameUserSettings()->GetDesktopResolution();
    if(Desktop.GetMin()<=0) Desktop=Resolution;
    Windows.Reset();
    Screens.Reset();
    UKismetSystemLibrary::GetSupportedFullscreenResolutions(Screens);
    UKismetSystemLibrary::GetConvenientWindowedResolutions(Windows);
    for(auto* Sizes:{&Windows,&Screens})
    {
        Sizes->RemoveAll([](FIntPoint P){ return P.X<960 || P.Y<540; });
        Sizes->AddUnique(Desktop);
        if(Mode==(Sizes==&Windows ? 2 : 0)) Sizes->AddUnique(Resolution);
        Sizes->Sort([](FIntPoint A,FIntPoint B){ return A.X==B.X ? A.Y<B.Y : A.X<B.X; });
    }
    Saved=*this;
    ChangeTab(Tab);
    Dialog=EDialog::None;
    Feedback=0;
    PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
                          .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    PC->bShowMouseCursor=true;
    // Start over the first row so the cursor and keyboard focus agree.
    const float Unit=FMath::Min(Resolution.X/1320.f,Resolution.Y/765.f);
    PC->SetMouseLocation(Resolution.X/2,FMath::RoundToInt(Resolution.Y*.5f+(RowTop+RowHeight*.5f-352)*Unit));
}

void FShipSettings::Close(APlayerController* PC)
{
    static_cast<V&>(*this)=Saved;
    Open=Drag=PreviewSignal=false;
    PC->bShowMouseCursor=false;
    PC->SetInputMode(FInputModeGameOnly());
}

void FShipSettings::ToggleMute()
{
    Mute=!Mute;
    Saved.Mute=Mute;
    GConfig->SetBool(Section,TEXT("Mute"),Mute,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}

bool FShipSettings::Dirty() const
{
    for(int I=0;I<TabCount;++I)
        for(const Option& O:Page(I))
            if(O.Different(*this,Saved)) return true;
    return false;
}

void FShipSettings::Notify(const FString& Message)
{
    Notice=Message;
    Feedback=2;
}

void FShipSettings::Apply()
{
    if(Mode!=Saved.Mode || Resolution!=Saved.Resolution)
    {
        // Try the physical mode without modifying the persistent user settings.
        UGameUserSettings::RequestResolutionChange(Resolution.X,Resolution.Y,EWindowMode::Type(Mode),false);
        Deadline=FPlatformTime::Seconds()+15;
        Dialog=EDialog::Video;
        Accept=false;
    }
    else Save();
}

void FShipSettings::Save()
{
    auto* User=UGameUserSettings::GetGameUserSettings();
    if(Mode!=Saved.Mode || Resolution!=Saved.Resolution)
    {
        User->SetFullscreenMode(EWindowMode::Type(Mode));
        User->SetScreenResolution(Resolution);
        User->ConfirmVideoMode();
    }
    User->SetVSyncEnabled(VSync);
    User->SetFrameRateLimit(Limits[FrameCap]);
    User->ApplyNonResolutionSettings();
    if(GameplayAudio) ApplyBackgroundAudio(BackgroundAudio);
    Render(*this);
    for(int I=0;I<TabCount;++I)
    for(const Option& O:Page(I))
    {
        if(O.Slider) GConfig->SetFloat(Section,O.Id,this->*O.Slider,GGameUserSettingsIni);
        if(O.Switch && O.Switch!=&V::VSync) GConfig->SetBool(Section,O.Id,this->*O.Switch,GGameUserSettingsIni);
        if(O.Binding) GConfig->SetString(Section,O.Id,*(this->*O.Binding).GetFName().ToString(),GGameUserSettingsIni);
        if(O.Choice && O.Choice!=&V::Mode && O.Choice!=&V::FrameCap)
            GConfig->SetInt(Section,O.Id,this->*O.Choice,GGameUserSettingsIni);
    }
    User->SaveSettings();
    GConfig->Flush(false,GGameUserSettingsIni);
    Saved=*this;
    Notify(TEXT("Settings saved"));
}

void FShipSettings::ChangeTab(int Index)
{
    Tab=(Index+TabCount)%TabCount;
    First=Row=0;
    Focus=Transition=0;
    Drag=false;
}

void FShipSettings::Select(int Index)
{
    int N=Page(Tab).Num();
    Row=(Index+N)%N;
    First=FMath::Clamp(First,Row-Visible+1,Row);
}

void FShipSettings::Adjust(int Delta,float Ratio)
{
    const Option& O=Page(Tab)[Row];
    if(O.Slider)
    {
        float& X=this->*O.Slider;
        X=O.Quantize(Ratio<0 ? X+O.Step*Delta : FMath::Lerp(O.Low,O.High,Ratio));
    }
    else if(O.Switch) this->*O.Switch=!(this->*O.Switch);
    else if(O.Binding)
    {
        Dialog=EDialog::Listen;
        Candidates.Reset();
        EKeys::GetAllKeys(Candidates);
        Candidates.RemoveAll([](const FKey& Key){return !Bindable(Key);});
    }
    else if(O.Choice)
    {
        int& X=this->*O.Choice;
        X=(X+Delta+O.Names.Num())%O.Names.Num();
        if(O.Choice==&V::Mode)
        {
            if(Mode==Saved.Mode) Resolution=Saved.Resolution;
            else if(Mode==2) Resolution=Windows[FMath::Max(0,Windows.Num()-2)];
            else Resolution=Desktop;
        }
    }
    else if(!O.Id)
    {
        PreviewSignal=!Mute && Master>0 && Sonar>0;
        Notify(PreviewSignal ? TEXT("Sonar test") : TEXT("Sonar is silent"));
    }
    else if(Mode!=1)
    {
        const auto& Sizes=Mode==2 ? Windows : Screens;
        Resolution=Sizes[(Sizes.IndexOfByKey(Resolution)+Delta+Sizes.Num())%Sizes.Num()];
    }
    else Notify(TEXT("Select another window mode"));
}

void FShipSettings::Rebind(FKey Key)
{
    const auto& Keys=Page(Bindings);
    if(!Bindable(Key)) return;
    Conflict=Keys.IndexOfByPredicate([&](const Option& O){return this->*O.Binding==Key;});
    if(Conflict>=0 && Conflict!=Row)
    {
        Dialog=EDialog::SwapKeys;
        Accept=false;
        return;
    }
    this->*Keys[Row].Binding=Key;
    Dialog=EDialog::None;
}

void FShipSettings::Answer(APlayerController* PC,bool Yes)
{
    const EDialog Old=Dialog;
    Dialog=EDialog::None;
    Accept=false;
    if(Old==EDialog::Video)
    {
        if(Yes)
        {
            ReadDisplay(*this,PC);
            Save();
        }
        else
        {
            RestoreDisplay(*this,Saved);
            UGameUserSettings::RequestResolutionChange(Resolution.X,Resolution.Y,EWindowMode::Type(Mode),false);
            Notify(TEXT("Display restored"));
        }
    }
    else if(Yes)
    {
        if(Old==EDialog::Quit) UKismetSystemLibrary::QuitGame(PC,PC,EQuitPreference::Quit,false);
        if(Old==EDialog::Discard) Close(PC);
        if(Old==EDialog::SwapKeys)
        {
            FKey& Source=this->*Page(Bindings)[Row].Binding;
            FKey& Target=this->*Page(Bindings)[Conflict].Binding;
            if(Bindable(Source) && Bindable(Target)) Swap(Source,Target);
        }
        if(Old==EDialog::Defaults)
        {
            static_cast<V&>(*this)=V{};
            Resolution=Desktop;
        }
    }
}

namespace
{
struct FConsoleRect
{
    float X,Y,W,H;
    bool Hit(float U,float WPos) const { return U>=X && U<X+W && WPos>=Y && WPos<Y+H; }
};
FConsoleRect Category(int I) { return {32,RowTop+I*57.f,228,51}; }
constexpr FConsoleRect Resume{32,620,228,52}, Quit{32,531,228,48};
constexpr FConsoleRect DefaultsButton{761,620,186,52}, ApplyButton{966,620,198,52};
constexpr FConsoleRect Reject{392,398,198,50}, Confirm{610,398,198,50};
}

void FShipSettings::Tick(APlayerController* PC,float Dt)
{
    auto Tap=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    const bool Escape=Tap(EKeys::Escape);
    if(!Open)
    {
        if(Escape) Show(PC);
        return;
    }
    Feedback=FMath::Max(0.f,Feedback-Dt);
    if(!ReducedMotion) Clock+=Dt;
    Transition=ReducedMotion ? 1.f : FMath::Min(1.f,Transition+Dt*5);
    Focus=ReducedMotion ? Row-First : FMath::FInterpTo(Focus,float(Row-First),Dt,19.f);

    float X,Y;
    const bool HasMouse=PC->GetMousePosition(X,Y);
    X=HasMouse ? (X-OriginX)/Scale : -1;
    Y=HasMouse ? (Y-OriginY)/Scale : -1;
    const bool Moving=HasMouse && MouseX>=0 && MouseY>=0 && FMath::Abs(MouseX-X)+FMath::Abs(MouseY-Y)>.5f;
    MouseX=X;
    MouseY=Y;
    const bool Click=Tap(EKeys::LeftMouseButton), Enter=Tap(EKeys::Enter);
    auto Press=[&](FConsoleRect R){ return Click && R.Hit(X,Y); };

    if(Dialog!=EDialog::None)
    {
        if(Escape || (Dialog==EDialog::Video && FPlatformTime::Seconds()>=Deadline))
            Answer(PC,false);
        else if(Dialog==EDialog::Listen)
        {
            for(const FKey& Key:Candidates)
                if(Tap(Key)) { Rebind(Key); break; }
        }
        else
        {
            if(Tap(EKeys::Left) || Tap(EKeys::Right) || Tap(EKeys::Tab)) Accept=!Accept;
            if(Press(Reject) || Press(Confirm) || Enter)
                Answer(PC,Click ? Press(Confirm) : Accept);
        }
        return;
    }
    if(Drag)
    {
        Drag=PC->IsInputKeyDown(EKeys::LeftMouseButton);
        if(Drag && HasMouse) Adjust(0,SliderPosition(X));
        if(!Escape) return;
        Drag=false;
    }
    if(Escape || Press(Resume))
    {
        if(Dirty()) Dialog=EDialog::Discard;
        else Close(PC);
        return;
    }
    if(Press(Quit) || Tap(EKeys::F10)) { Dialog=EDialog::Quit; return; }
    if(Press(DefaultsButton) || Tap(EKeys::F9)) { Dialog=EDialog::Defaults; return; }
    if(Press(ApplyButton) || Tap(EKeys::F5)) { Apply(); return; }
    if(Tap(EKeys::Tab))
    {
        ChangeTab(Tab+(PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift) ? -1 : 1));
        return;
    }
    for(int I=0;I<TabCount;++I)
        if(Press(Category(I))) { ChangeTab(I); return; }

    const auto& Options=Page(Tab);
    if((Moving || Click) && FConsoleRect{313,RowTop,851,Visible*RowHeight}.Hit(X,Y))
    {
        int Index=First+int((Y-RowTop)/RowHeight);
        if(Options.IsValidIndex(Index))
        {
            Select(Index);
            if(Click)
            {
                Drag=Options[Row].Slider && X>=Rail-12 && X<=Rail+Travel+12;
                if(Drag) Adjust(0,SliderPosition(X));
                else Adjust(X<(Options[Row].Slider ? Rail+Travel/2 : 920) && X>630 ? -1 : 1);
                return;
            }
        }
    }
    auto Arrow=[&](FKey Key)
    {
        return Tap(Key) || (Repeat<=0 && PC->GetInputKeyTimeDown(Key)>.32f);
    };
    Repeat-=Dt;
    if(Arrow(EKeys::Down) || Tap(EKeys::MouseScrollDown)) Select(Row+1);
    else if(Arrow(EKeys::Up) || Tap(EKeys::MouseScrollUp)) Select(Row-1);
    else if(Tap(EKeys::Home)) Select(0);
    else if(Tap(EKeys::End)) Select(Options.Num()-1);
    else if(Arrow(EKeys::Left)) Adjust(-1);
    else if(Arrow(EKeys::Right) || Enter || Tap(EKeys::SpaceBar)) Adjust(1);
    else return;
    Repeat=.075f;
}

bool FShipSettings::SmokeTest()
{
    FShipSettings Test;
    Test.ChangeTab(Bindings);
    Test.Select(15);
    if(Test.First!=9 || Test.Dirty()) return false;
    Test.Select(0);
    Test.Rebind(EKeys::Escape);
    if(Test.Dirty()) return false;
    for(const FKey& Wheel:{EKeys::MouseScrollUp,EKeys::MouseScrollDown})
    {
        Test.Rebind(Wheel);
        if(Test.Dirty() || Bindable(Wheel)) return false;
        Test.Rebind(EKeys::S);
        Test.Reverse=Wheel;
        Test.Answer(nullptr,true);
        if(Test.Forward!=EKeys::W || Test.Reverse!=Wheel) return false;
        Test.Reverse=EKeys::S;
    }
    if(!Bindable(EKeys::MiddleMouseButton)) return false;
    Test.Rebind(EKeys::S);
    if(Test.Dialog!=EDialog::SwapKeys || Test.Dirty()) return false;
    Test.Answer(nullptr,true);
    if(Test.Forward!=EKeys::S || Test.Reverse!=EKeys::W || !Test.Dirty()) return false;
    Test.Dialog=EDialog::Defaults;
    Test.Answer(nullptr,true);
    if(Test.Dirty()) return false;
    Test.ChangeTab(2);
    Test.Adjust(0,SliderPosition(Rail-37));
    if(Test.Fov!=65) return false;
    Test.Adjust(0,SliderPosition(Rail+.4f*Travel));
    if(Test.Fov!=83) return false;
    Test.Adjust(0,SliderPosition(Rail+Travel+20));
    Test.Adjust(1);
    if(Test.Fov!=110) return false;
    Test.Mode=0;
    Test.Resolution={1280,720};
    RestoreDisplay(Test,Test.Saved);
    if(Test.Fov!=110 || Test.Mode!=Test.Saved.Mode || Test.Resolution!=Test.Saved.Resolution) return false;
    Test.ChangeTab(4);
    Test.Select(6);
    if(Test.BackgroundAudio || Test.GameplayAudio) return false;
    Test.Adjust(1);
    if(!Test.BackgroundAudio) return false;
    Test.Select(7);
    if(Test.First!=1) return false;
    Test.Adjust(1);
    if(!Test.PreviewSignal) return false;
    Test.Mute=true;
    Test.Adjust(1);
    return !Test.PreviewSignal;
}

void FShipSettings::Draw(UCanvas* Canvas,UFont* Font)
{
    if(!Open || !Canvas || !Font) return;
    const float W=Canvas->ClipX,H=Canvas->ClipY;
    Scale=FMath::Min(W/1320,H/765);
    if(Scale<=0) { Scale=1; return; }
    OriginX=(W-1200*Scale)/2;
    OriginY=(H-704*Scale)/2;
    auto Point=[&](float X,float Y){return FVector2D(OriginX+X*Scale,OriginY+Y*Scale);};
    const FLinearColor Ink(.002f,.011f,.022f),Panel(.008f,.035f,.048f),Active(.016f,.093f,.104f);
    const FLinearColor Mint(.28f,.93f,.77f),Gold(.95f,.63f,.24f),Cream(1,.91f,.73f);
    const FLinearColor Dim=HighContrast ? Cream : FLinearColor(.43f,.61f,.60f);
    const FLinearColor Edge=HighContrast ? Dim : FLinearColor(.065f,.17f,.18f);
    auto Line=[&](float X,float Y,float A,float B,FLinearColor Color,float Thickness=1)
    {
        Canvas->K2_DrawLine(Point(X,Y),Point(A,B),FMath::Max(1.f,Thickness*Scale),Color);
    };
    auto Box=[&](FConsoleRect R,FLinearColor Color)
    {
        FCanvasTileItem Tile(Point(R.X,R.Y),FVector2D(R.W*Scale,R.H*Scale),Color);
        Tile.BlendMode=SE_BLEND_Translucent;
        Canvas->DrawItem(Tile);
    };
    auto Label=[&](float X,float Y,const FString& Text,float Size,FLinearColor Color,bool Center=false)
    {
        FSlateFontInfo Type(Font,FMath::Max(8.f,Size*Scale));
        FCanvasTextItem Item(Point(X,Y),FText::FromString(Text),Type,Color);
        Item.bCentreX=Center;
        Item.bCentreY=true;
        Canvas->DrawItem(Item);
    };
    auto Button=[&](FConsoleRect R,const TCHAR* Name,bool Primary=false)
    {
        bool Hot=R.Hit(MouseX,MouseY);
        Box(R,Primary ? (Hot ? Cream : Mint) : (Hot ? Active : Panel));
        Line(R.X,R.Y,R.X+R.W,R.Y,Hot ? Gold : Primary ? Mint : Edge);
        Label(R.X+R.W/2,R.Y+R.H/2,Name,16,Primary ? Ink : Cream,true);
    };
    auto Shade=[&](float Opacity){ Box({-OriginX/Scale,-OriginY/Scale,W/Scale,H/Scale},Ink.CopyWithNewOpacity(Opacity)); };
    Shade(.56f);
    Box({0,0,1200,704},Ink.CopyWithNewOpacity(HighContrast ? 1.f : .946f));
    Box({0,0,292,704},Panel.CopyWithNewOpacity(.60f));
    Line(0,0,1200,0,Gold,2);
    Line(0,704,1200,704,Edge);
    Line(292,0,292,704,Edge);
    Line(32,134,260,134,Edge);
    Line(324,134,1164,134,Edge);
    Line(32,599,1164,599,Edge);

    // Inclined armillary, nodal marks and a sweeping gold transit.
    auto Orbit=[&](float A,float B,float Angle,FLinearColor Color)
    {
        float C=FMath::Cos(Angle),S=FMath::Sin(Angle);
        float U=72+C*A,VY=68+S*A;
        for(int I=1;I<=64;++I)
        {
            float T=I*UE_TWO_PI/64, X=A*FMath::Cos(T),Y=B*FMath::Sin(T);
            float P=72+C*X-S*Y,Q=68+S*X+C*Y;
            Line(U,VY,P,Q,Color,1.25f);
            U=P; VY=Q;
        }
    };
    float Phase=ReducedMotion ? 0 : Clock*.17f;
    Orbit(31,31,0,Mint);
    Orbit(45,11,-.41f,Gold);
    Orbit(31,13,Phase+.99f,Edge);
    Line(72,28,72,108,Edge);
    Box({69,65,6,6},Cream);
    Box({69+31*FMath::Cos(Phase),65+31*FMath::Sin(Phase),6,6},Gold);
    Label(132,54,TEXT("P E L A G I C"),18,Cream);
    Label(132,83,TEXT("DIVE  PAUSED"),13,Mint);
    Label(324,41,TEXT("S E T T I N G S"),14,Gold);
    Label(324,88,Tabs[Tab],36,Cream);
    Label(1008,59,TEXT("TAB    Change page"),14,Dim);
    Label(1008,88,Tab==Bindings ? TEXT("Scroll    More keys") : TEXT("Arrows    Adjust"),14,Dim);

    for(int I=0;I<TabCount;++I)
    {
        FConsoleRect R=Category(I);
        if(Tab==I || R.Hit(MouseX,MouseY)) Box(R,Tab==I ? Active : Panel);
        if(Tab==I) Box({R.X,R.Y,3,R.H},Mint);
        Label(51,R.Y+25,FString::Printf(TEXT("%02d"),I+1),14,Tab==I ? Mint : Gold);
        Label(92,R.Y+25,Tabs[I],19,Tab==I ? Mint : Cream);
    }
    const auto& Options=Page(Tab);
    Box({313,RowTop+Focus*RowHeight,851,RowHeight},Active);
    Box({313,RowTop+Focus*RowHeight,3,RowHeight},Mint);
    if(Options.Num()>Visible)
    {
        float Pitch=Visible*RowHeight/Options.Num();
        Box({1176,RowTop,2,Visible*RowHeight},Edge);
        Box({1175,RowTop+First*Pitch,4,Visible*Pitch},Gold);
    }
    for(int I=First;I<FMath::Min(Options.Num(),First+Visible);++I)
    {
        const auto& O=Options[I];
        float Y=RowTop+(I-First+.5f)*RowHeight;
        bool Locked=Tab==0 && I==1 && Mode==1;
        FLinearColor Color=Locked ? Dim : I==Row ? Mint : Cream;
        Line(324,Y+27,1164,Y+27,Edge);
        Label(340+(ReducedMotion ? 0 : 18*FMath::Square(1-Transition)),Y,O.Label,18,Color);
        if(O.Different(*this,Saved)) Box({325,Y-2,4,4},Gold);
        float Center=920;
        if(O.Slider)
        {
            float Position=Rail+Travel*(this->*O.Slider-O.Low)/(O.High-O.Low);
            Box({Rail,Y-2,Travel,4},Edge);
            Box({Rail,Y-2,Position-Rail,4},Mint);
            Box({Position-3,Y-9,6,18},Cream);
            Center=1051;
        }
        if(O.Binding) Box({811,Y-19,218,38},Panel);
        if(!O.Binding && O.Id && !Locked)
        {
            for(float D:{-1.f,1.f})
            {
                float X=920+D*211;
                if(O.Slider && D<0) X=658;
                Line(X,Y-6,X+6*D,Y,Gold,1.7f);
                Line(X,Y+6,X+6*D,Y,Gold,1.7f);
            }
        }
        FString Value=O.Value(*this);
        Label(Center,Y,Value,FMath::Min(17.f,265.f/FMath::Max(1,Value.Len())),Color,true);
    }
    Label(324,565,Options[Row].Help,16,Dim);
    Button(Quit,TEXT("F10    Quit game"));
    Button(Resume,Dirty() ? TEXT("Esc    Discard & resume") : TEXT("Esc    Resume dive"));
    Button(DefaultsButton,TEXT("F9    Reset all"));
    Button(ApplyButton,TEXT("F5    Apply"),true);
    Label(324,646,Feedback>0 ? Notice : Dirty() ? TEXT("Unsaved changes") :
          Tab==Bindings ? TEXT("Enter    Rebind key") : TEXT("Enter    Select"),16,Dirty() ? Gold : Mint);
    if(Dialog==EDialog::None) return;

    Shade(.76f);
    Box({257,219,686,266},Panel);
    Line(257,219,943,219,Gold,2);
    FString Title,DetailText;
    const TCHAR* Action=TEXT("Confirm");
    switch(Dialog)
    {
    case EDialog::Listen:
        Title=FString::Printf(TEXT("Bind %s"),Options[Row].Label);
        DetailText=TEXT("Press a key or mouse button");
        break;
    case EDialog::SwapKeys:
        Title=TEXT("Swap controls?");
        DetailText=FString::Printf(TEXT("%s and %s will exchange keys."),Options[Row].Label,Options[Conflict].Label);
        Action=TEXT("Swap keys");
        break;
    case EDialog::Quit:
        Title=TEXT("End this dive?");
        DetailText=TEXT("Dive progress and unapplied changes will be lost.");
        Action=TEXT("Quit game");
        break;
    case EDialog::Discard:
        Title=TEXT("Discard changes?");
        DetailText=TEXT("Return to the dive with your last saved settings.");
        Action=TEXT("Discard");
        break;
    case EDialog::Defaults:
        Title=TEXT("Reset all settings?");
        DetailText=TEXT("Restore every page, including controls. Apply to save.");
        Action=TEXT("Reset all");
        break;
    case EDialog::Video:
        Title=TEXT("Keep this display mode?");
        DetailText=FString::Printf(TEXT("Restoring your previous display in %d seconds."),
            FMath::Max(0,FMath::CeilToInt(float(Deadline-FPlatformTime::Seconds()))));
        Action=TEXT("Keep and save");
        break;
    default: break;
    }
    Label(600,284,Title,28,Cream,true);
    Label(600,341,DetailText,17,Dim,true);
    if(Dialog==EDialog::Listen) Label(600,423,TEXT("Esc    Cancel"),17,Mint,true);
    else
    {
        Button(Reject,Dialog==EDialog::Video ? TEXT("Revert") : TEXT("Cancel"),!Accept);
        Button(Confirm,Action,Accept);
    }
}
