#include "CoastThirtyCanopy.h"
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

#define LOCTEXT_NAMESPACE "CoastThirtyCanopy"

void ACoastThirtyCanopy::Controls()
{
    using A=FCoastThirtyPuzzle::EAction;
    auto* View=GetWorld()->GetGameViewport();
    if (!View) return;
    auto Bar=SNew(SWrapBox).UseAllottedSize(true);
    auto Control=[&](A Act,TArray<FKey> Keys,FText Label,FText Alternate,FLinearColor Tint)
    {
        for (const FKey& Key:Keys)
        {
            FInputKeyBinding Binding(FInputChord(Key),IE_Pressed);
            Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACoastThirtyCanopy::Use,Act);
            Binding.bConsumeInput=false;InputComponent->KeyBindings.Add(MoveTemp(Binding));
        }
        const auto Text=[this,Act,Label,Alternate]
        {
            if ((Act==A::Regroup && Puzzle.Split) || (Act==A::LeftWheel && Puzzle.Hold[0]) ||
                (Act==A::RightWheel && Puzzle.Hold[1])) return Alternate;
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
    const FLinearColor Crew(.13,.29,.25),Hoist(.25,.20,.11),Props(.21,.15,.27),Quiet(.08,.19,.20);
    Control(A::Regroup,{EKeys::J},LOCTEXT("Split","J · Split Thirty"),LOCTEXT("Join","J · Rejoin Thirty"),Crew);
    Control(A::LeftWheel,{EKeys::One},LOCTEXT("LeftWheel","1 · Fifteen to the left handwheel"),LOCTEXT("LeftWheelOff","1 · Leave the left handwheel"),Crew);
    Control(A::RightWheel,{EKeys::Two},LOCTEXT("RightWheel","2 · Fifteen to the right handwheel"),LOCTEXT("RightWheelOff","2 · Leave the right handwheel"),Crew);
    Control(A::RaiseLeft,{EKeys::Q},LOCTEXT("RaiseLeft","Q · Raise the left half five marks"),FText(),Hoist);
    Control(A::LowerLeft,{EKeys::A},LOCTEXT("LowerLeft","A · Lower the left half five marks"),FText(),Hoist);
    Control(A::RaiseRight,{EKeys::E},LOCTEXT("RaiseRight","E · Raise the right half five marks"),FText(),Hoist);
    Control(A::LowerRight,{EKeys::D},LOCTEXT("LowerRight","D · Lower the right half five marks"),FText(),Hoist);
    Control(A::Latch,{EKeys::L},LOCTEXT("Latch","L · Try the ridge latch"),FText(),Hoist);
    Control(A::Rehearse,{EKeys::R},LOCTEXT("Rehearse","R · Thirty rehearses"),FText(),Crew);
    Control(A::ScreenLeft,{EKeys::Z},LOCTEXT("ScreenLeft","Z · Paper screen to the left"),FText(),Props);
    Control(A::ScreenCentre,{EKeys::X},LOCTEXT("ScreenCentre","X · Paper screen to the centre"),FText(),Props);
    Control(A::ScreenRight,{EKeys::C},LOCTEXT("ScreenRight","C · Paper screen to the right"),FText(),Props);
    Control(A::TrayLeft,{EKeys::Left},LOCTEXT("TrayLeft","← · Sound tray to the left"),FText(),Props);
    Control(A::TrayCentre,{EKeys::Down},LOCTEXT("TrayCentre","↓ · Sound tray to the centre"),FText(),Props);
    Control(A::TrayRight,{EKeys::Right},LOCTEXT("TrayRight","→ · Sound tray to the right"),FText(),Props);
    Control(A::Back,{EKeys::B},LOCTEXT("Back","B · Back to the map room"),FText(),Quiet);
    Panel=SNew(SOverlay).Visibility_Lambda([this]{return IsCurrent()?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
        +SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
        [SNew(SSafeZone).Padding(12).HAlign(HAlign_Left)
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.019,.065,.070,.95))
        .Padding(FMargin(12,7))
        [SNew(SBox).WidthOverride(1350)
        [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("Name","The little harbor big top"))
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
