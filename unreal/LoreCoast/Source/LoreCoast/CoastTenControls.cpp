#include "CoastTenWindows.h"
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

#define LOCTEXT_NAMESPACE "CoastTenWindows"

void ACoastTenWindows::Controls()
{
    using A=FCoastTenPuzzle::EAction;
    auto* View=GetWorld()->GetGameViewport();
    if (!View) return;
    auto Bar=SNew(SWrapBox).UseAllottedSize(true);
    auto Control=[&](A Act,TArray<FKey> Keys,FText Label,FText Alternate,FLinearColor Tint)
    {
        for (const FKey& Key:Keys)
        {
            FInputKeyBinding Binding(FInputChord(Key),IE_Pressed);
            Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACoastTenWindows::Use,Act);
            Binding.bConsumeInput=false;InputComponent->KeyBindings.Add(MoveTemp(Binding));
        }
        const auto Text=[this,Act,Label,Alternate]
        {
            if ((Act==A::Regroup && Puzzle.Split) || (Act==A::NearFive && Puzzle.AtWindow[0]) ||
                (Act==A::FarFive && Puzzle.AtWindow[1]) || (Act==A::Listen && !Puzzle.Split)) return Alternate;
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
    const FLinearColor Crew(.13,.29,.25),Sounds(.25,.20,.11),Quiet(.08,.19,.20);
    Control(A::Regroup,{EKeys::J},LOCTEXT("Split","J · Split Ten"),LOCTEXT("Join","J · Rejoin Ten"),Crew);
    Control(A::NearFive,{EKeys::One},LOCTEXT("Left","1 · Five to the left window"),LOCTEXT("LeftOff","1 · Leave the left window"),Crew);
    Control(A::FarFive,{EKeys::Two},LOCTEXT("Right","2 · Five to the right window"),LOCTEXT("RightOff","2 · Leave the right window"),Crew);
    Control(A::Call,{EKeys::C},LOCTEXT("Call","C · Call across the quay"),FText(),Crew);
    Control(A::Previous,{EKeys::A,EKeys::Left},LOCTEXT("Prev","◀ Slot"),FText(),Quiet);
    Control(A::Next,{EKeys::D,EKeys::Right},LOCTEXT("Next","Slot ▶"),FText(),Quiet);
    Control(A::Knock,{EKeys::K},LOCTEXT("Knock","K · Rope knock"),FText(),Sounds);
    Control(A::Slap,{EKeys::W},LOCTEXT("Slap","W · Water slap"),FText(),Sounds);
    Control(A::Reply,{EKeys::F},LOCTEXT("Reply","F · Ferry reply"),FText(),Sounds);
    Control(A::Rest,{EKeys::X},LOCTEXT("Rest","X · Rest"),FText(),Sounds);
    Control(A::Listen,{EKeys::L},LOCTEXT("Listen","L · Listen to both verses"),LOCTEXT("TenListen","L · Ten plays the duet"),Crew);
    Control(A::Keep,{EKeys::P},LOCTEXT("Keep","P · Keep both verses"),FText(),Crew);
    Control(A::Back,{EKeys::B},LOCTEXT("Back","B · Back to the map room"),FText(),Quiet);
    Panel=SNew(SOverlay).Visibility_Lambda([this]{return IsCurrent()?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
        +SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
        [SNew(SSafeZone).Padding(12).HAlign(HAlign_Left)
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.019,.065,.070,.95))
        .Padding(FMargin(12,7))
        [SNew(SBox).WidthOverride(1350)
        [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("Name","Two verses across the quay"))
        .Font(FCoreStyle::GetDefaultFontStyle("Bold",18)).ColorAndOpacity(FLinearColor(1,.86,.64))]
        +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,3)[SNew(STextBlock).Text_Lambda([this]{return Hint();}).AutoWrapText(true)
        .Font(FCoreStyle::GetDefaultFontStyle("Regular",15)).ColorAndOpacity(FLinearColor(.96,.94,.87))]
        +SVerticalBox::Slot().AutoHeight()[Bar]]]]];
    View->AddViewportWidgetContent(Panel.ToSharedRef(),28);
}

#undef LOCTEXT_NAMESPACE
