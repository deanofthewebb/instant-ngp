#include "CoastTwentyGarden.h"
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

#define LOCTEXT_NAMESPACE "CoastTwentyGarden"

void ACoastTwentyGarden::Controls()
{
    using A=FCoastTwentyPuzzle::EAction;
    auto* View=GetWorld()->GetGameViewport();
    if (!View) return;
    auto Bar=SNew(SWrapBox).UseAllottedSize(true);
    auto Control=[&](A Act,TArray<FKey> Keys,FText Label,FText Alternate,FLinearColor Tint)
    {
        for (const FKey& Key:Keys)
        {
            FInputKeyBinding Binding(FInputChord(Key),IE_Pressed);
            Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACoastTwentyGarden::Use,Act);
            Binding.bConsumeInput=false;InputComponent->KeyBindings.Add(MoveTemp(Binding));
        }
        const auto Text=[this,Act,Label,Alternate]
        {
            if ((Act==A::Regroup && Puzzle.Split) || (Act==A::LeavesEnd && Puzzle.AtEnd[0]) ||
                (Act==A::RillEnd && Puzzle.AtEnd[1])) return Alternate;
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
    const FLinearColor Crew(.13,.29,.25),Strips(.25,.20,.11),Quiet(.08,.19,.20);
    Control(A::Regroup,{EKeys::J},LOCTEXT("Split","J · Split Twenty"),LOCTEXT("Join","J · Rejoin Twenty"),Crew);
    Control(A::LeavesEnd,{EKeys::One},LOCTEXT("Leaves","1 · Ten to the wind leaves"),LOCTEXT("LeavesOff","1 · Leave the wind leaves"),Crew);
    Control(A::RillEnd,{EKeys::Two},LOCTEXT("Rill","2 · Ten to the water rill"),LOCTEXT("RillOff","2 · Leave the water rill"),Crew);
    Control(A::RecordWind,{EKeys::Q},LOCTEXT("RecWind","Q · Navigator records the wind leaves"),FText(),Strips);
    Control(A::RecordWater,{EKeys::E},LOCTEXT("RecWater","E · Navigator records the water rill"),FText(),Strips);
    Control(A::SlideWind,{EKeys::A},LOCTEXT("SlideWind","A · Slide the wind strip one stone"),FText(),Strips);
    Control(A::SlideWaterEarlier,{EKeys::Z},LOCTEXT("SlideEarly","Z · ◀ Slide the rill strip"),FText(),Strips);
    Control(A::SlideWaterLater,{EKeys::X},LOCTEXT("SlideLate","X · Slide the rill strip ▶"),FText(),Strips);
    Control(A::Listen,{EKeys::L},LOCTEXT("Listen","L · Listen to both voices"),FText(),Crew);
    Control(A::Keep,{EKeys::P},LOCTEXT("Keep","P · Keep the trail"),FText(),Crew);
    Control(A::Walk,{EKeys::T},LOCTEXT("Walk","T · Twenty walks the trail"),FText(),Crew);
    Control(A::Back,{EKeys::B},LOCTEXT("Back","B · Back to the map room"),FText(),Quiet);
    Panel=SNew(SOverlay).Visibility_Lambda([this]{return IsCurrent()?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
        +SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
        [SNew(SSafeZone).Padding(12).HAlign(HAlign_Left)
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.019,.065,.070,.95))
        .Padding(FMargin(12,7))
        [SNew(SBox).WidthOverride(1350)
        [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("Name","The garden has two voices"))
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
