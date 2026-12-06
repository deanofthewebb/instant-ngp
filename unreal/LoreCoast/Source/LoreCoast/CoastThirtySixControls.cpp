#include "CoastThirtySixFloor.h"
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

#define LOCTEXT_NAMESPACE "CoastThirtySixFloor"

void ACoastThirtySixFloor::Controls()
{
    using A=FCoastThirtySixPuzzle::EAction;
    auto* View=GetWorld()->GetGameViewport();
    if (!View) return;
    auto Bar=SNew(SWrapBox).UseAllottedSize(true);
    auto Control=[&](A Act,TArray<FKey> Keys,FText Label,FText Alternate,FLinearColor Tint)
    {
        for (const FKey& Key:Keys)
        {
            FInputKeyBinding Binding(FInputChord(Key),IE_Pressed);
            Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACoastThirtySixFloor::Use,Act);
            Binding.bConsumeInput=false;InputComponent->KeyBindings.Add(MoveTemp(Binding));
        }
        const auto Text=[this,Act,Label,Alternate]
        {
            if ((Act==A::Regroup && Puzzle.Split) || (Act==A::LeftLatch && Puzzle.Hold[0]) ||
                (Act==A::RightLatch && Puzzle.Hold[1]) || (Act==A::Walk && Puzzle.Walked)) return Alternate;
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
    const FLinearColor Crew(.13,.29,.25),Turntable(.25,.20,.11),Quiet(.08,.19,.20);
    Control(A::Regroup,{EKeys::J},LOCTEXT("Split","J · Split Thirty-Six"),LOCTEXT("Join","J · Rejoin Thirty-Six"),Crew);
    Control(A::LeftLatch,{EKeys::One},LOCTEXT("Left","1 · Eighteen onto the left latch"),LOCTEXT("LeftOff","1 · Step off the left latch"),Crew);
    Control(A::RightLatch,{EKeys::Two},LOCTEXT("Right","2 · Eighteen onto the right latch"),LOCTEXT("RightOff","2 · Step off the right latch"),Crew);
    Control(A::Turn,{EKeys::R},LOCTEXT("Turn","R · Turn the plan a quarter turn"),FText(),Turntable);
    Control(A::TurnBack,{EKeys::E},LOCTEXT("TurnBack","E · Turn the plan back a quarter turn"),FText(),Turntable);
    Control(A::Walk,{EKeys::T},LOCTEXT("Walk","T · Walk the route from the door"),LOCTEXT("WalkAgain","T · Walk the route again"),Quiet);
    Control(A::Lock,{EKeys::L},LOCTEXT("Lock","L · Lock the plan for the show"),FText(),Crew);
    Control(A::Back,{EKeys::B},LOCTEXT("Back","B · Back to the map room"),FText(),Quiet);
    Panel=SNew(SOverlay).Visibility_Lambda([this]{return IsCurrent()?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
        +SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
        [SNew(SSafeZone).Padding(12).HAlign(HAlign_Left)
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.019,.065,.070,.95))
        .Padding(FMargin(12,7))
        [SNew(SBox).WidthOverride(1350)
        [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("Name","A floor for the evening show"))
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
