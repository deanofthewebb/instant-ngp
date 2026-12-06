#include "CoastFortyDoors.h"
#include "Components/InputComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CoastFortyDoors"

void ACoastFortyDoors::Controls()
{
    using A=FCoastFortyPuzzle::EAction;
    auto* View=GetWorld()->GetGameViewport();
    if (!View) return;
    auto Bar=SNew(SWrapBox).UseAllottedSize(true);
    auto Control=[&](A Act,TArray<FKey> Keys,FText Label,FText Alternate,FLinearColor Tint)
    {
        for (const FKey& Key:Keys)
        {
            FInputKeyBinding Binding(FInputChord(Key),IE_Pressed);
            Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACoastFortyDoors::Use,Act);
            Binding.bConsumeInput=false;InputComponent->KeyBindings.Add(MoveTemp(Binding));
        }
        const auto Text=[this,Act,Label,Alternate]
        {
            if ((Act==A::Regroup && Puzzle.Split) || (Act==A::PaperDoor && Puzzle.AtDoor[0]) ||
                (Act==A::SoundDoor && Puzzle.AtDoor[1]) || (Act==A::Choose && Puzzle.Opener==1)) return Alternate;
            return Label;
        };
        Bar->AddSlot().Padding(2)
        [SNew(SBox).MinDesiredHeight(44).MinDesiredWidth(44)
        .Visibility_Lambda([this,Act]{return Can(Act)?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
        [SNew(SButton).ContentPadding(FMargin(10,3)).HAlign(HAlign_Center)
        .ButtonColorAndOpacity(Tint).AccessibleText_Lambda(Text)
        .OnClicked_Lambda([this,Act]{Use(Act);return FReply::Handled();})
        [SNew(STextBlock).Text_Lambda(Text).Font(FCoreStyle::GetDefaultFontStyle("Bold",14)).ColorAndOpacity(FLinearColor(.98,.95,.85))]]];
    };
    const FLinearColor Crew(.13,.29,.25),Lamps(.25,.20,.11),Quiet(.08,.19,.20);
    Control(A::Regroup,{EKeys::J},LOCTEXT("Split","J · Split Forty"),LOCTEXT("Join","J · Rejoin Forty"),Crew);
    Control(A::PaperDoor,{EKeys::One},LOCTEXT("ToPaper","1 · Twenty to the paper door"),LOCTEXT("LeavePaper","1 · Leave the paper door"),Crew);
    Control(A::SoundDoor,{EKeys::Two},LOCTEXT("ToSound","2 · Twenty to the sound door"),LOCTEXT("LeaveSound","2 · Leave the sound door"),Crew);
    Control(A::RehearsePaper,{EKeys::Q},LOCTEXT("MorePaper","Q · Explorer: rehearse five paper cues"),FText(),Lamps);
    Control(A::RewindPaper,{EKeys::A},LOCTEXT("LessPaper","A · Explorer: take back five paper cues"),FText(),Lamps);
    Control(A::TestPaper,{EKeys::Z},LOCTEXT("TryPaper","Z · Explorer: test the join from the paper door"),FText(),Lamps);
    Control(A::RehearseSound,{EKeys::O},LOCTEXT("MoreSound","O · Navigator: rehearse five sound cues"),FText(),Lamps);
    Control(A::RewindSound,{EKeys::L},LOCTEXT("LessSound","L · Navigator: take back five sound cues"),FText(),Lamps);
    Control(A::TestSound,{EKeys::M},LOCTEXT("TrySound","M · Navigator: test the join from the sound door"),FText(),Lamps);
    Control(A::Choose,{EKeys::T},LOCTEXT("BeginSound","T · Let the sound opening begin tonight"),LOCTEXT("BeginPaper","T · Let the paper opening begin tonight"),Quiet);
    Control(A::Play,{EKeys::P},LOCTEXT("PlayAll","P · Forty plays all forty cues"),FText(),Crew);
    Control(A::Back,{EKeys::B},LOCTEXT("Back","B · Back to the map room"),FText(),Quiet);
    Panel=SNew(SOverlay).Visibility_Lambda([this]{return IsCurrent()?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
        +SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
        [SNew(SSafeZone).Padding(12).HAlign(HAlign_Left)
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.019,.065,.070,.95))
        .Padding(FMargin(12,7))
        [SNew(SBox).WidthOverride(1350)
        [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("Name","A show you can enter from either side"))
        .Font(FCoreStyle::GetDefaultFontStyle("Bold",18)).ColorAndOpacity(FLinearColor(1,.86,.64))]
        +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,3)[SNew(STextBlock).Text_Lambda([this]{return Hint();}).AutoWrapText(true)
        .Font(FCoreStyle::GetDefaultFontStyle("Regular",15)).ColorAndOpacity(FLinearColor(.96,.94,.87))]
        +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,3)[SNew(STextBlock).Text_Lambda([this]{return Reading();}).AutoWrapText(true)
        .Visibility_Lambda([this]{return Reading().IsEmpty()?EVisibility::Collapsed:EVisibility::SelfHitTestInvisible;})
        .Font(FCoreStyle::GetDefaultFontStyle("Bold",14)).ColorAndOpacity(FLinearColor(.98,.80,.42))]
        +SVerticalBox::Slot().AutoHeight()[Bar]]]]];
    View->AddViewportWidgetContent(Panel.ToSharedRef(),28);
}

#undef LOCTEXT_NAMESPACE
