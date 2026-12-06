#include "CoastFifteenHarbor.h"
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

#define LOCTEXT_NAMESPACE "CoastFifteenHarbor"

void ACoastFifteenHarbor::Controls()
{
    using A=FCoastFifteenPuzzle::EAction;
    auto* View=GetWorld()->GetGameViewport();
    if (!View) return;
    auto Bar=SNew(SWrapBox).UseAllottedSize(true);
    auto Control=[&](A Act,TArray<FKey> Keys,FText Label,FText Alternate,FLinearColor Tint)
    {
        for (const FKey& Key:Keys)
        {
            FInputKeyBinding Binding(FInputChord(Key),IE_Pressed);
            Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACoastFifteenHarbor::Use,Act);
            Binding.bConsumeInput=false;InputComponent->KeyBindings.Add(MoveTemp(Binding));
        }
        const auto Text=[this,Act,Label,Alternate]
        {
            if ((Act==A::Regroup && Puzzle.Split) || (Act==A::TenToScreen && Puzzle.AtScreen) ||
                (Act==A::FiveToTray && Puzzle.AtTray) || (Act==A::Listen && !Puzzle.Split)) return Alternate;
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
    const FLinearColor Crew(.13,.29,.25),Hands(.25,.20,.11),Quiet(.08,.19,.20);
    Control(A::Regroup,{EKeys::J},LOCTEXT("Split","J · Split Fifteen"),LOCTEXT("Join","J · Rejoin Fifteen"),Crew);
    Control(A::TenToScreen,{EKeys::One},LOCTEXT("Screen","1 · Ten steadies the screen"),LOCTEXT("ScreenOff","1 · Ten lets go"),Crew);
    Control(A::FiveToTray,{EKeys::Two},LOCTEXT("Tray","2 · Five to the sound tray"),LOCTEXT("TrayOff","2 · Five gets up"),Crew);
    Control(A::Fold,{EKeys::F},LOCTEXT("Fold","F · Explorer folds two panels"),FText(),Hands);
    Control(A::Unfold,{EKeys::U},LOCTEXT("Unfold","U · Unfold two panels"),FText(),Hands);
    Control(A::PreviousPhrase,{EKeys::A,EKeys::Left},LOCTEXT("Prev","◀ Phrase"),FText(),Quiet);
    Control(A::NextPhrase,{EKeys::D,EKeys::Right},LOCTEXT("Next","Phrase ▶"),FText(),Quiet);
    Control(A::Listen,{EKeys::L},LOCTEXT("Listen","L · Five checks the phrase"),LOCTEXT("FifteenListen","L · Fifteen plays the exhibit"),Hands);
    Control(A::Pack,{EKeys::P},LOCTEXT("Pack","P · Navigator packs this phrase"),FText(),Hands);
    Control(A::Cart,{EKeys::K},LOCTEXT("Cart","K · Take the quay cart"),FText(),Crew);
    Control(A::Back,{EKeys::B},LOCTEXT("Back","B · Back to the map room"),FText(),Quiet);
    Panel=SNew(SOverlay).Visibility_Lambda([this]{return IsCurrent()?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
        +SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
        [SNew(SSafeZone).Padding(12).HAlign(HAlign_Left)
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.019,.065,.070,.95))
        .Padding(FMargin(12,7))
        [SNew(SBox).WidthOverride(1350)
        [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("Name","The portable harbor"))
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
