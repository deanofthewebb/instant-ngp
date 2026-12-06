#include "CoastNineBench.h"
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

#define LOCTEXT_NAMESPACE "CoastNineBench"

void ACoastNineBench::Controls()
{
    using A=FCoastNinePuzzle::EAction;
    auto* View=GetWorld()->GetGameViewport();
    if (!View) return;
    auto Bar=SNew(SWrapBox).UseAllottedSize(true);
    auto Control=[&](A Act,TArray<FKey> Keys,FText Label,FText Alternate,FLinearColor Tint)
    {
        for (const FKey& Key:Keys)
        {
            FInputKeyBinding Binding(FInputChord(Key),IE_Pressed);
            Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACoastNineBench::Use,Act);
            Binding.bConsumeInput=false;InputComponent->KeyBindings.Add(MoveTemp(Binding));
        }
        const auto Text=[this,Act,Label,Alternate]
        {
            if ((Act==A::Regroup && Puzzle.Split) || (Act==A::FiveToTray && Puzzle.FiveOnTray) ||
                (Act==A::FourToWheel && Puzzle.FourOnWheel) || (Act==A::Listen && !Puzzle.Split)) return Alternate;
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
    Control(A::Regroup,{EKeys::J},LOCTEXT("Split","J · Split Nine"),LOCTEXT("Join","J · Rejoin Nine"),Crew);
    Control(A::FiveToTray,{EKeys::Five},LOCTEXT("Tray","5 · Five to the tray"),LOCTEXT("TrayOff","5 · Five stands up"),Crew);
    Control(A::FourToWheel,{EKeys::Four},LOCTEXT("Wheel","4 · Four to the wheel"),LOCTEXT("WheelOff","4 · Four lets go"),Crew);
    Control(A::Previous,{EKeys::A,EKeys::Left},LOCTEXT("Prev","◀ Slot"),FText(),Quiet);
    Control(A::Next,{EKeys::D,EKeys::Right},LOCTEXT("Next","Slot ▶"),FText(),Quiet);
    Control(A::Knock,{EKeys::K},LOCTEXT("Knock","K · Rope knock"),FText(),Sounds);
    Control(A::Slap,{EKeys::W},LOCTEXT("Slap","W · Water slap"),FText(),Sounds);
    Control(A::Reply,{EKeys::F},LOCTEXT("Reply","F · Ferry reply"),FText(),Sounds);
    Control(A::Rest,{EKeys::X},LOCTEXT("Rest","X · Rest"),FText(),Sounds);
    Control(A::Listen,{EKeys::L},LOCTEXT("Listen","L · Listen"),LOCTEXT("NineListen","L · Nine plays your phrase"),Crew);
    Control(A::Keep,{EKeys::P},LOCTEXT("Keep","P · Keep this phrase"),FText(),Crew);
    Control(A::Back,{EKeys::B},LOCTEXT("Back","B · Back to the map room"),FText(),Quiet);
    Panel=SNew(SOverlay).Visibility_Lambda([this]{return IsCurrent()?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
        +SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
        [SNew(SSafeZone).Padding(12).HAlign(HAlign_Left)
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.019,.065,.070,.95))
        .Padding(FMargin(12,7))
        [SNew(SBox).WidthOverride(1350)
        [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("Name","The knock between the notes"))
        .Font(FCoreStyle::GetDefaultFontStyle("Bold",18)).ColorAndOpacity(FLinearColor(1,.86,.64))]
        +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,3)[SNew(STextBlock).Text_Lambda([this]{return Hint();}).AutoWrapText(true)
        .Font(FCoreStyle::GetDefaultFontStyle("Regular",15)).ColorAndOpacity(FLinearColor(.96,.94,.87))]
        +SVerticalBox::Slot().AutoHeight()[Bar]]]]];
    View->AddViewportWidgetContent(Panel.ToSharedRef(),28);
}

#undef LOCTEXT_NAMESPACE
