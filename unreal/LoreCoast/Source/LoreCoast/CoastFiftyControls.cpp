#include "CoastFiftyPostcard.h"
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

#define LOCTEXT_NAMESPACE "CoastFiftyPostcard"

void ACoastFiftyPostcard::Controls()
{
    using A=FCoastFiftyPuzzle::EAction;
    auto* View=GetWorld()->GetGameViewport();
    if (!View) return;
    auto Bar=SNew(SWrapBox).UseAllottedSize(true);
    auto Control=[&](A Act,TArray<FKey> Keys,FText Label,FText Alternate,FLinearColor Tint)
    {
        for (const FKey& Key:Keys)
        {
            FInputKeyBinding Binding(FInputChord(Key),IE_Pressed);
            Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACoastFiftyPostcard::Use,Act);
            Binding.bConsumeInput=false;InputComponent->KeyBindings.Add(MoveTemp(Binding));
        }
        const auto Text=[this,Act,Label,Alternate]
        {
            if (Act==A::Regroup && Puzzle.Split) return Alternate;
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
    const FLinearColor Crew(.13,.29,.25),Shadows(.17,.16,.30),Sounds(.10,.24,.33),Quiet(.08,.19,.20);
    Control(A::Regroup,{EKeys::J},LOCTEXT("Split","J · Split Fifty"),LOCTEXT("Join","J · Rejoin Fifty"),Crew);
    Control(A::Step,{EKeys::F},LOCTEXT("Step","F · Explorer: next fold and shadow"),FText(),Shadows);
    Control(A::StepBack,{EKeys::U},LOCTEXT("StepBack","U · Explorer: undo a step"),FText(),Shadows);
    Control(A::Knock,{EKeys::K},LOCTEXT("Knock","K · Navigator: knock"),FText(),Sounds);
    Control(A::Slap,{EKeys::S},LOCTEXT("Slap","S · Navigator: slap"),FText(),Sounds);
    Control(A::Horn,{EKeys::H},LOCTEXT("Horn","H · Navigator: horn"),FText(),Sounds);
    Control(A::Bell,{EKeys::L},LOCTEXT("Bell","L · Navigator: bell"),FText(),Sounds);
    Control(A::Gull,{EKeys::G},LOCTEXT("Gull","G · Navigator: gull"),FText(),Sounds);
    Control(A::TakeBack,{EKeys::T},LOCTEXT("TakeBack","T · Navigator: take one back"),FText(),Sounds);
    Control(A::Closing,{EKeys::P},LOCTEXT("Closing","P · Fifty plays the closing phrase"),FText(),Crew);
    Control(A::Back,{EKeys::B},LOCTEXT("Back","B · Back to the map room"),FText(),Quiet);
    Panel=SNew(SOverlay).Visibility_Lambda([this]{return IsCurrent()?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
        +SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
        [SNew(SSafeZone).Padding(12).HAlign(HAlign_Left)
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.019,.065,.070,.95))
        .Padding(FMargin(12,7))
        [SNew(SBox).WidthOverride(1350)
        [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("Name","A postcard you can walk through"))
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
