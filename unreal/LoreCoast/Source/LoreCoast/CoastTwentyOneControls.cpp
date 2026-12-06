#include "CoastTwentyOneOverlook.h"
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

#define LOCTEXT_NAMESPACE "CoastTwentyOneOverlook"

void ACoastTwentyOneOverlook::Controls()
{
    using A=FCoastTwentyOnePuzzle::EAction;
    auto* View=GetWorld()->GetGameViewport();
    if (!View) return;
    auto Bar=SNew(SWrapBox).UseAllottedSize(true);
    auto Control=[&](A Act,TArray<FKey> Keys,FText Label,FText Alternate,FLinearColor Tint)
    {
        for (const FKey& Key:Keys)
        {
            FInputKeyBinding Binding(FInputChord(Key),IE_Pressed);
            Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACoastTwentyOneOverlook::Use,Act);
            Binding.bConsumeInput=false;InputComponent->KeyBindings.Add(MoveTemp(Binding));
        }
        const auto Text=[this,Act,Label,Alternate]
        {
            if ((Act==A::Regroup && Puzzle.Split) || (Act==A::TwentyToRibbon && Puzzle.AtRibbon) ||
                (Act==A::OneToEnd && Puzzle.OneAtEnd)) return Alternate;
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
    const FLinearColor Crew(.13,.29,.25),Survey(.25,.20,.11),Quiet(.08,.19,.20);
    Control(A::Regroup,{EKeys::J},LOCTEXT("Split","J · Split Twenty-One"),LOCTEXT("Join","J · Rejoin Twenty-One"),Crew);
    Control(A::TwentyToRibbon,{EKeys::One},LOCTEXT("Hold","1 · Twenty holds the ribbon"),LOCTEXT("HoldOff","1 · Twenty lets go"),Crew);
    Control(A::Stretch,{EKeys::F},LOCTEXT("Stretch","F · Stretch five marks"),FText(),Survey);
    Control(A::Rewind,{EKeys::U},LOCTEXT("Rewind","U · Rewind five marks"),FText(),Survey);
    Control(A::OneToEnd,{EKeys::Two},LOCTEXT("ToEnd","2 · One to the ribbon’s end"),LOCTEXT("ToEndOff","2 · One comes back"),Crew);
    Control(A::StepNorth,{EKeys::W},LOCTEXT("StepN","W · One steps north"),FText(),Survey);
    Control(A::StepEast,{EKeys::D},LOCTEXT("StepE","D · One steps east"),FText(),Survey);
    Control(A::StepSouth,{EKeys::S},LOCTEXT("StepS","S · One steps south"),FText(),Survey);
    Control(A::TraceNorth,{EKeys::Up},LOCTEXT("TraceN","↑ · Trace north on the chart"),FText(),Survey);
    Control(A::TraceEast,{EKeys::Right},LOCTEXT("TraceE","→ · Trace east on the chart"),FText(),Survey);
    Control(A::TraceSouth,{EKeys::Down},LOCTEXT("TraceS","↓ · Trace south on the chart"),FText(),Survey);
    Control(A::Walk,{EKeys::T},LOCTEXT("Walk","T · Twenty-One walks the route"),FText(),Crew);
    Control(A::Back,{EKeys::B},LOCTEXT("Back","B · Back to the map room"),FText(),Quiet);
    Panel=SNew(SOverlay).Visibility_Lambda([this]{return IsCurrent()?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
        +SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
        [SNew(SSafeZone).Padding(12).HAlign(HAlign_Left)
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.019,.065,.070,.95))
        .Padding(FMargin(12,7))
        [SNew(SBox).WidthOverride(1350)
        [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("Name","One step past the old map"))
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
