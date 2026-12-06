#include "CoastCabCase.h"
#include "Components/InputComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Commands/InputChord.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CoastCabCaseControls"

void ACoastCabCase::AddControls()
{
    using A=FCoastCabPacking::EAction;
    struct FChoice { A Action; FKey Key; FText Label; };
    const FChoice Choices[]={
        {A::InviteC,EKeys::One,LOCTEXT("C","Invite C")},{A::InviteA,EKeys::Two,LOCTEXT("A","Invite A")},
        {A::InviteB,EKeys::Three,LOCTEXT("B","Invite B")},{A::FormCab,EKeys::Enter,LOCTEXT("CAB","Form CAB")},
        {A::Join,EKeys::J,LOCTEXT("Join","Join Five + One")},{A::Split,EKeys::S,LOCTEXT("Split","Split Six")},
        {A::Lift,EKeys::L,LOCTEXT("Lift","Lift the lid")},{A::Lower,EKeys::R,LOCTEXT("Lower","Lower the lid")},
        {A::Brace,EKeys::F,LOCTEXT("Brace","Five · steady the tray")},{A::Release,EKeys::R,LOCTEXT("Release","Release the tray")},
        {A::Clip,EKeys::K,LOCTEXT("Clip","One · clip the catch")},{A::Unclip,EKeys::R,LOCTEXT("Unclip","Unclip the catch")}
    };
    EnableInput(Driver.Get());
    auto Row=SNew(SHorizontalBox);
    const auto Button=[](FText Label,auto Visible,auto Enabled,auto Click)
    {
        return SNew(SBox).MinDesiredHeight(46).Padding(FMargin(3,2)).Visibility_Lambda(Visible)
            [SNew(SButton).IsFocusable(false).ContentPadding(FMargin(10,6)).HAlign(HAlign_Center)
              .IsEnabled_Lambda(Enabled).Text(Label).OnClicked_Lambda([Click]{Click();return FReply::Handled();})];
    };
    auto Caption=[](const FText& Label,const FKey& Key)
    {
#if PLATFORM_IOS
        return Label;
#else
        return FText::Format(LOCTEXT("Key","{0} [{1}]"),Label,Key.GetDisplayName(false));
#endif
    };
    for (const auto& Choice:Choices)
    {
        const auto Action=Choice.Action;
        FInputKeyBinding Binding(FInputChord(Choice.Key),IE_Pressed);
        Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACoastCabCase::Act,Action);
        Binding.bConsumeInput=false;
        InputComponent->KeyBindings.Add(MoveTemp(Binding));
        Row->AddSlot().AutoWidth()[Button(Caption(Choice.Label,Choice.Key),
            [this,Action]{return State.Can(Action)?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;},
            [this]{return Motion>=1.f;},[this,Action]{Act(Action);})];
    }
    auto Bind=[this](const FKey& Key,void(ACoastCabCase::*Handler)())
    {
        FInputKeyBinding Binding(FInputChord(Key),IE_Pressed);
        Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,Handler);
        Binding.bConsumeInput=false;InputComponent->KeyBindings.Add(MoveTemp(Binding));
    };
    Bind(EKeys::D,&ACoastCabCase::Board); Bind(EKeys::BackSpace,&ACoastCabCase::Leave);
    Row->AddSlot().AutoWidth()[Button(Caption(LOCTEXT("Board","Drive to the map room"),EKeys::D),
        [this]{return State.CanDrive()?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;},
        [this]{return Motion>=1.f;},[this]{Board();})];
    auto* Viewport=GetWorld()->GetGameViewport();
    if (!Viewport) return;
    Controls=SNew(SSafeZone).Padding(14)
        .Visibility_Lambda([this]{return InCase()?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
        [SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
            [Button(Caption(LOCTEXT("Back","Back to the dock"),EKeys::BackSpace),
              []{return EVisibility::SelfHitTestInvisible;},[]{return true;},[this]{Leave();})]
            +SVerticalBox::Slot().FillHeight(1)[SNullWidget::NullWidget]
            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
            [SNew(SBorder).Padding(FMargin(14,8)).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
             .BorderBackgroundColor(FLinearColor(.021f,.056f,.063f,.95f))
             [SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                [SNew(STextBlock).Text_Lambda([this]{return Prompt();}).WrapTextAt(640)
                  .Justification(ETextJustify::Center).Font(FCoreStyle::GetDefaultFontStyle("Bold",16))
                  .ColorAndOpacity(FLinearColor(.98f,.94f,.84f))]
                +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Row]
                +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                [SNew(STextBlock).Text(LOCTEXT("WriteFailed","Saving is unavailable. The case stays here for this visit."))
                  .Visibility_Lambda([this]{return bSaveFailed || bReadOnly ? EVisibility::Visible:EVisibility::Collapsed;})
                  .ColorAndOpacity(FLinearColor(1,.78f,.43f))]
             ]]
        ];
    Viewport->AddViewportWidgetContent(Controls.ToSharedRef(),3);
}
#undef LOCTEXT_NAMESPACE
