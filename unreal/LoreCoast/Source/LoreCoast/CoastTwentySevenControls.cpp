#include "CoastTwentySevenModel.h"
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

#define LOCTEXT_NAMESPACE "CoastTwentySevenModel"

void ACoastTwentySevenModel::Controls()
{
    using A=FCoastTwentySevenPuzzle::EAction;
    auto* View=GetWorld()->GetGameViewport();
    if (!View) return;
    auto Bar=SNew(SWrapBox).UseAllottedSize(true);
    auto Control=[&](A Act,TArray<FKey> Keys,FText Label,FText Alternate,FLinearColor Tint)
    {
        for (const FKey& Key:Keys)
        {
            FInputKeyBinding Binding(FInputChord(Key),IE_Pressed);
            Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACoastTwentySevenModel::Use,Act);
            Binding.bConsumeInput=false;InputComponent->KeyBindings.Add(MoveTemp(Binding));
        }
        const auto Text=[this,Act,Label,Alternate]
        {
            if ((Act==A::Regroup && Puzzle.Parts==2) || (Act==A::Divide && Puzzle.Parts==3) ||
                (Act==A::LiftBed && Puzzle.Lifted==0) || (Act==A::LiftShore && Puzzle.Lifted==1) || (Act==A::LiftHill && Puzzle.Lifted==2) ||
                (Act==A::SlideBed && Puzzle.OnModel(0)) || (Act==A::SlideShore && Puzzle.OnModel(1)) ||
                (Act==A::SlideHill && Puzzle.OnModel(2))) return Alternate;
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
    const FLinearColor Crew(.13,.29,.25),Winch(.25,.20,.11),Quiet(.08,.19,.20);
    Control(A::Regroup,{EKeys::J},LOCTEXT("Split","J · Split Twenty-Seven"),LOCTEXT("Join","J · Rejoin Twenty-Seven"),Crew);
    Control(A::Divide,{EKeys::K},LOCTEXT("Divide","K · Split Eighteen"),LOCTEXT("Undivide","K · Rejoin Eighteen"),Crew);
    Control(A::LiftBed,{EKeys::One},LOCTEXT("LiftBed","1 · Lift the seabed"),LOCTEXT("DownBed","1 · Put the seabed down"),Crew);
    Control(A::LiftShore,{EKeys::Two},LOCTEXT("LiftShore","2 · Lift the shore"),LOCTEXT("DownShore","2 · Put the shore down"),Crew);
    Control(A::LiftHill,{EKeys::Three},LOCTEXT("LiftHill","3 · Lift the hilltops"),LOCTEXT("DownHill","3 · Put the hilltops down"),Crew);
    Control(A::SlideBed,{EKeys::Q},LOCTEXT("OnBed","Q · Slide the seabed on"),LOCTEXT("OffBed","Q · Pull the seabed off"),Winch);
    Control(A::SlideShore,{EKeys::W},LOCTEXT("OnShore","W · Slide the shore on"),LOCTEXT("OffShore","W · Pull the shore off"),Winch);
    Control(A::SlideHill,{EKeys::E},LOCTEXT("OnHill","E · Slide the hilltops on"),LOCTEXT("OffHill","E · Pull the hilltops off"),Winch);
    Control(A::Reverse,{EKeys::R},LOCTEXT("Reverse","R · Twenty-Seven reverses the stack"),FText(),Winch);
    Control(A::Back,{EKeys::B},LOCTEXT("Back","B · Back to the map room"),FText(),Quiet);
    Panel=SNew(SOverlay).Visibility_Lambda([this]{return IsCurrent()?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
        +SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
        [SNew(SSafeZone).Padding(12).HAlign(HAlign_Left)
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.019,.065,.070,.95))
        .Padding(FMargin(12,7))
        [SNew(SBox).WidthOverride(1350)
        [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("Name","A chart with a third dimension"))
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
