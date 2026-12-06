#include "CoastCrewDock.h"

#include "Components/InputComponent.h"
#include "Framework/Commands/InputChord.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CoastQuay"
namespace
{
using EMaker = FCoastQuayScore::EMaker;
FText Pattern(const FCoastQuayScore::FTake& Take)
{
    TArray<FString> PhraseSizes;
    for (int G=0;G<Take.Count();++G) PhraseSizes.Add(FText::AsNumber(Take.Length(G)).ToString());
    return FText::FromString(FString::Join(PhraseSizes,TEXT(" | ")));
}
}

void ACoastCrewDock::BindQuayKeys()
{
    using A = EQuayAction;
    const TPair<FKey,A> Keys[]={{EKeys::One,A::Seam1},{EKeys::Two,A::Seam2},{EKeys::Three,A::Seam3},
        {EKeys::Four,A::Seam4},{EKeys::Five,A::Paper},{EKeys::Six,A::Sound},{EKeys::Seven,A::Mix},
        {EKeys::N,A::Select},{EKeys::M,A::Move},{EKeys::L,A::Pause},{EKeys::SpaceBar,A::Preview},
        {EKeys::K,A::Keep},{EKeys::J,A::Replay}};
    for (const auto& Key : Keys)
    {
        FInputKeyBinding Binding(FInputChord(Key.Key),IE_Pressed);
        Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACoastCrewDock::UseQuay,Key.Value);
        Binding.bConsumeInput=false;
        InputComponent->KeyBindings.Add(MoveTemp(Binding));
    }
}

bool ACoastCrewDock::CanUseQuay(EQuayAction Action) const
{
    if (!InDock() || !IsQuayWorkshopOpen() || QuayTravel<1.f) return false;
    if (PulseIndex>=0) return Action==EQuayAction::Preview;
    switch (Action)
    {
    case EQuayAction::Move: return Quay.Selected>0;
    case EQuayAction::Select: return Quay.Draft.Count()>1;
    case EQuayAction::Keep: return Quay.Fits(Quay.Draft,Quay.Maker);
    case EQuayAction::Replay: return Quay.Has(Quay.Maker);
    case EQuayAction::Mix: return Quay.BothMade() && Quay.Maker!=EMaker::Mix;
    case EQuayAction::Paper: return Quay.Maker!=EMaker::Paper;
    case EQuayAction::Sound: return Quay.Maker!=EMaker::Sound;
    default: return true;
    }
}

void ACoastCrewDock::UseQuay(EQuayAction Action)
{
    using A = EQuayAction;
    if (!CanUseQuay(Action)) return;
    QuayNotice=FText::GetEmpty();
    bool Animate=false;
    if (int(Action)<=int(A::Seam4))
    {
        Quay.ToggleSeam(int(Action));
        Animate=true;
    }
    else switch (Action)
    {
    case A::Paper: Quay.ChangeMaker(EMaker::Paper); break;
    case A::Sound: Quay.ChangeMaker(EMaker::Sound); break;
    case A::Mix: Quay.ChangeMaker(EMaker::Mix); break;
    case A::Select: Quay.SelectNext(); break;
    case A::Move: Animate=Quay.MoveEarlier(); break;
    case A::Pause: Quay.Draft.Pause=(Quay.Draft.Pause+1)%3; break;
    case A::Keep:
    {
        const bool HadBoth=Quay.BothMade();
        Quay.Keep();
        UE_LOG(LogTemp,Display,TEXT("Quay keep maker=%d pattern=%s pause=%u kept=%u"),
            int(Quay.Maker),*Pattern(Quay.Draft).ToString(),unsigned(Quay.Draft.Pause),unsigned(Quay.Saved));
        QuayNotice=(!HadBoth && Quay.BothMade()) ? LOCTEXT("BothTaken","Both keepsakes are ready. Mix a new postcard!") :
            Quay.Maker==EMaker::Paper ? LOCTEXT("PaperTaken","Kept the explorer’s paper performance.") :
            Quay.Maker==EMaker::Sound ? LOCTEXT("SoundTaken","Kept the navigator’s sound postcard.") :
            LOCTEXT("MixTaken","Kept this mix beside the two original projects.");
        break;
    }
    case A::Preview: case A::Replay:
        if (PulseIndex>=0) { StopQuay(); return; }
        Playback=Action==A::Replay ? Quay.Kept[int(Quay.Maker)] : Quay.Draft;
        UE_LOG(LogTemp,Display,TEXT("Quay %s maker=%d pattern=%s pause=%u"),
            Action==A::Replay ? TEXT("replay kept") : TEXT("preview"),int(Quay.Maker),
            *Pattern(Playback).ToString(),unsigned(Playback.Pause));
        PulseIndex=0;
        BeatClock=0.f;
        PulseQuay();
        return;
    default: return;
    }
    RefreshQuay(Animate);
    SaveQuay();
}

FText ACoastCrewDock::QuayLabel(EQuayAction Action) const
{
    using A = EQuayAction;
    if (int(Action)<=int(A::Seam4))
        return FText::Format(Quay.Draft.Cuts & (1u<<int(Action)) ? LOCTEXT("JoinAt","Join at {0}") :
            LOCTEXT("SplitAt","Split at {0}"),FText::AsNumber(int(Action)+1));
    switch (Action)
    {
    case A::Paper: return LOCTEXT("Paper","Paper ferry");
    case A::Sound: return LOCTEXT("Sound","Sound postcard");
    case A::Mix: return LOCTEXT("Mix","Mix a new postcard");
    case A::Select: return LOCTEXT("Select","Next phrase");
    case A::Move: return LOCTEXT("Move","Move earlier");
    case A::Pause:
    {
        const auto Pause=PulseIndex>=0 ? Playback.Pause : Quay.Draft.Pause;
        return Pause==0 ? LOCTEXT("Short","Short pause") :
            Pause==1 ? LOCTEXT("Medium","Medium pause") : LOCTEXT("Long","Long pause");
    }
    case A::Preview: return PulseIndex>=0 ? LOCTEXT("Stop","Stop") : LOCTEXT("Preview","Preview");
    case A::Keep: return LOCTEXT("Keep","Keep this take");
    case A::Replay: return LOCTEXT("Replay","Play kept take");
    default: return FText::GetEmpty();
    }
}

TSharedRef<SWidget> ACoastCrewDock::QuayControls()
{
    using A = EQuayAction;
    auto Row=[this](std::initializer_list<A> Actions)
    {
        auto Line=SNew(SHorizontalBox);
        for (A Action : Actions)
        {
            Line->AddSlot().AutoWidth().Padding(2,1)
            [
                SNew(SBox).MinDesiredHeight(44)
                .Visibility_Lambda([this,Action]
                {
                    if (PulseIndex>=0 && Action!=A::Preview) return EVisibility::Collapsed;
                    return (Action==A::Mix && !Quay.BothMade()) || (Action==A::Replay && !Quay.Has(Quay.Maker))
                        ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible;
                })
                [
                    SNew(SButton).IsFocusable(false).IsEnabled_Lambda([this,Action]{return CanUseQuay(Action);})
                    .HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(6,3))
                    .OnClicked_Lambda([this,Action]{UseQuay(Action);return FReply::Handled();})
                    [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",13))
                    .ColorAndOpacity(FLinearColor(.99f,.98f,.94f)).Text_Lambda([this,Action]
                    {
                        const auto Label=QuayLabel(Action);
#if PLATFORM_IOS
                        return Label;
#else
                        const TCHAR* Keys[]={TEXT("1"),TEXT("2"),TEXT("3"),TEXT("4"),TEXT("5"),TEXT("6"),TEXT("7"),
                            TEXT("N"),TEXT("M"),TEXT("L"),TEXT("Space"),TEXT("K"),TEXT("J")};
                        return FText::Format(LOCTEXT("ControlKey","{0} [{1}]"),Label,FText::FromString(Keys[int(Action)]));
#endif
                    })]
                ]
            ];
            if (Action==A::Preview)
                Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(8,0)
                [SNew(STextBlock)
                    .Visibility_Lambda([this]{return PulseIndex>=0 ? EVisibility::Visible : EVisibility::Collapsed;})
                    .ColorAndOpacity(FLinearColor(1.f,.84f,.46f))
                    .Font(FCoreStyle::GetDefaultFontStyle("Bold",15))
                    .Text_Lambda([this]{return QuayLabel(A::Pause);})];
        }
        return Line;
    };
    const auto Center=HAlign_Center;
    return SNew(SVerticalBox).Visibility_Lambda([this]
        {return IsQuayWorkshopOpen() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;})
        + SVerticalBox::Slot().AutoHeight().HAlign(Center)
        [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",18))
            .ColorAndOpacity(FLinearColor(1.f,.96f,.83f))
            .Text_Lambda([this]
            {
                const FText Request=Quay.Maker==EMaker::Paper ? LOCTEXT("ReqPaper","Paper ferry · lift, then glide") :
                    Quay.Maker==EMaker::Sound ? LOCTEXT("ReqSound","Sound postcard · three phrases") : LOCTEXT("ReqMix","Mix a new postcard");
                const auto& Score=PulseIndex>=0 ? Playback : Quay.Draft;
                return FText::Format(LOCTEXT("Working","{0}     {1} = 5"),Request,Pattern(Score));
            })]
        + SVerticalBox::Slot().AutoHeight().HAlign(Center)
        [SNew(STextBlock).WrapTextAt(650).Justification(ETextJustify::Center)
            .Font(FCoreStyle::GetDefaultFontStyle("Regular",15))
            .ColorAndOpacity(FLinearColor(.94f,.98f,1.f)).Text_Lambda([this]
            {
                if (bQuayReadOnly || bQuayWriteFailed) return LOCTEXT("SaveUnavailable","Saving is unavailable. This take stays in this visit.");
                if (PulseIndex>=0) return FText::Format(LOCTEXT("Pulse","Phrase {0}  ·  pulse {1} of five"),
                    FText::AsNumber(Playback.PhraseAt(PulseIndex)+1),FText::AsNumber(PulseIndex+1));
                if (!QuayNotice.IsEmpty()) return QuayNotice;
                if (Quay.Has(Quay.Maker)) return FText::Format(LOCTEXT("Compare","Kept {0}    ·    editing phrase {1}"),
                    Pattern(Quay.Kept[int(Quay.Maker)]),FText::AsNumber(Quay.Selected+1));
                if (Quay.Draft.Count()==1) return LOCTEXT("Try","Preview Five together, then split after any of the first four cells.");
                return FText::Format(LOCTEXT("Edit","Editing phrase {0}. Tap a seam to join or split the same five cells."),
                    FText::AsNumber(Quay.Selected+1));
            })]
        + SVerticalBox::Slot().AutoHeight().HAlign(Center)[Row({A::Paper,A::Sound,A::Mix,A::Pause})]
        + SVerticalBox::Slot().AutoHeight().HAlign(Center)[Row({A::Seam1,A::Seam2,A::Seam3,A::Seam4})]
        + SVerticalBox::Slot().AutoHeight().HAlign(Center)[Row({A::Select,A::Move,A::Preview,A::Keep,A::Replay})];
}
#undef LOCTEXT_NAMESPACE
