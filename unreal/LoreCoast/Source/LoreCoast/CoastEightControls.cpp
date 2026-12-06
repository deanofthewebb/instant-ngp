#include "CoastEightCourtyard.h"
#include "Components/InputComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SLeafWidget.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CoastEightRollers"
namespace
{
class SCanopyHandwheel final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SCanopyHandwheel) {}
        SLATE_ARGUMENT(ACoastEightCourtyard*,Courtyard)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args){Yard=Args._Courtyard;}
    FVector2D ComputeDesiredSize(float) const override{return FVector2D(1,1);}
    int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32 Layer,
        const FWidgetStyle&,bool) const override{return Layer;}
    FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override
    {
        if (Pointer.IsSet() || !Yard.IsValid() || (!E.IsTouchEvent() && E.GetEffectingButton()!=EKeys::LeftMouseButton))
            return FReply::Unhandled();
        const FVector2D Size=G.GetLocalSize(),At=G.AbsoluteToLocal(E.GetScreenSpacePosition());
        if (Size.X<1 || Size.Y<1) return FReply::Unhandled();
        Side=Yard->PickWheel({At.X/Size.X,At.Y/Size.Y});
        if (Side<0) return FReply::Unhandled();
        Pointer=E.GetPointerIndex();LastY=At.Y;Travel=0.;
        return FReply::Handled().CaptureMouse(SharedThis(this));
    }
    FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E) override
    {
        if (!Pointer.IsSet() || *Pointer!=E.GetPointerIndex() || !Yard.IsValid()) return FReply::Unhandled();
        const double Y=G.AbsoluteToLocal(E.GetScreenSpacePosition()).Y;
        Travel+=Y-LastY;LastY=Y;
        // A detent follows a thumb-length pull. Reversing direction winds the same cloth back.
        constexpr double Detent=32.;
        const int Steps=FMath::Clamp(FMath::TruncToInt(Travel/Detent),-4,4);
        if (Steps!=0)
        {
            using A=FCoastEightPuzzle::EAction;
            const A Act=Side==0 ? (Steps>0 ? A::PortOut : A::PortIn) : (Steps>0 ? A::StarboardOut : A::StarboardIn);
            for(int Step=0;Step<FMath::Abs(Steps);++Step) Yard->Use(Act);
            Travel=FMath::Fmod(Travel,Detent);
        }
        return FReply::Handled();
    }
    FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent& E) override
    {
        if (!Pointer.IsSet() || *Pointer!=E.GetPointerIndex()) return FReply::Unhandled();
        Pointer.Reset();return FReply::Handled().ReleaseMouseCapture();
    }
    void OnMouseCaptureLost(const FCaptureLostEvent& E) override{Pointer.Reset();SLeafWidget::OnMouseCaptureLost(E);}
    FReply OnTouchStarted(const FGeometry& G,const FPointerEvent& E) override{return OnMouseButtonDown(G,E);}
    FReply OnTouchMoved(const FGeometry& G,const FPointerEvent& E) override{return OnMouseMove(G,E);}
    FReply OnTouchEnded(const FGeometry& G,const FPointerEvent& E) override{return OnMouseButtonUp(G,E);}
private:
    TWeakObjectPtr<ACoastEightCourtyard> Yard;
    TOptional<uint32> Pointer;
    int Side=-1;
    double LastY=0.,Travel=0.;
};
}

int ACoastEightCourtyard::PickWheel(FVector2D Normalized) const
{
    if (!IsCurrent() || !Puzzle.Split || Puzzle.Locked) return -1;
    int32 W=0,H=0;Player->GetViewportSize(W,H);
    const FVector2D At(Normalized.X*W,Normalized.Y*H);
    const double Radius=FMath::Clamp(.052*FMath::Min(W,H),28.,62.);
    for(int I=0;I<2;++I)
    {
        FVector2D Center;
        if ((Puzzle.Crews&(1u<<I)) && Drum[I].IsValid() &&
            Player->ProjectWorldLocationToScreen(Drum[I]->GetComponentLocation(),Center,true) &&
            (At-Center).SizeSquared()<=Radius*Radius) return I;
    }
    return -1;
}

void ACoastEightCourtyard::Controls()
{
    using A=FCoastEightPuzzle::EAction;
    auto* View=GetWorld()->GetGameViewport();
    if (!View) return;
    auto Bar=SNew(SWrapBox).UseAllottedSize(true);
    auto Control=[&](A Act,FKey Key,FText Label,FText Alternate=FText())
    {
        FInputKeyBinding Binding(FInputChord(Key),IE_Pressed);
        Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACoastEightCourtyard::Use,Act);
        Binding.bConsumeInput=false;InputComponent->KeyBindings.Add(MoveTemp(Binding));
        const auto Text=[this,Act,Label,Alternate]
        {
            if ((Act==A::Regroup && Puzzle.Split) || (Act==A::PortFour && (Puzzle.Crews&1)) ||
                (Act==A::StarboardFour && (Puzzle.Crews&2))) return Alternate;
            return Label;
        };
        Bar->AddSlot().Padding(2)
        [SNew(SBox).MinDesiredHeight(44).MinDesiredWidth(44)
        .Visibility_Lambda([this,Act]{return Puzzle.Can(Act)?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
        [SNew(SButton).ContentPadding(FMargin(10,3)).HAlign(HAlign_Center)
        .ButtonColorAndOpacity(FLinearColor(.13,.29,.25)).AccessibleText_Lambda(Text)
        .OnClicked_Lambda([this,Act]{Use(Act);return FReply::Handled();})
        [SNew(STextBlock).Text_Lambda(Text).Font(FCoreStyle::GetDefaultFontStyle("Bold",14)).ColorAndOpacity(FLinearColor(.98,.95,.85))]]];
    };
    Control(A::Regroup,EKeys::J,LOCTEXT("Split","J · Split Eight"),LOCTEXT("Join","J · Rejoin Eight"));
    Control(A::PortFour,EKeys::One,LOCTEXT("AskPort","1 · Four to left wheel"),LOCTEXT("PortRest","1 · Leave left wheel"));
    Control(A::StarboardFour,EKeys::Two,LOCTEXT("AskStarboard","2 · Four to right wheel"),LOCTEXT("StarboardRest","2 · Leave right wheel"));
    Control(A::PortOut,EKeys::Q,LOCTEXT("PortOut","Q · Unroll left"));
    Control(A::PortIn,EKeys::A,LOCTEXT("PortIn","A · Wind left"));
    Control(A::StarboardOut,EKeys::E,LOCTEXT("StarboardOut","E · Unroll right"));
    Control(A::StarboardIn,EKeys::D,LOCTEXT("StarboardIn","D · Wind right"));
    Control(A::Keep,EKeys::K,LOCTEXT("Keep","K · Keep this shade"));
    InputComponent->BindKey(EKeys::B,IE_Pressed,this,&ACoastEightCourtyard::Back).bConsumeInput=false;
    Bar->AddSlot().Padding(2)
    [SNew(SBox).MinDesiredHeight(44)
    [SNew(SButton).ContentPadding(FMargin(10,3)).ButtonColorAndOpacity(FLinearColor(.08,.19,.20))
    .OnClicked_Lambda([this]{Back();return FReply::Handled();})
    [SNew(STextBlock).Text(LOCTEXT("Back","B · Back to the map room")).Font(FCoreStyle::GetDefaultFontStyle("Bold",14))]]];
    auto Handwheels=SNew(SCanopyHandwheel).Courtyard(this);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    ReviewPullArea=Handwheels;
#endif
    Panel=SNew(SOverlay).Visibility_Lambda([this]{return IsCurrent()?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
        +SOverlay::Slot()[Handwheels]
        +SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
        [SNew(SSafeZone).Padding(12).HAlign(HAlign_Left)
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.019,.065,.070,.95))
        .Padding(FMargin(12,7))
        [SNew(SBox).WidthOverride(1350)
        [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("Name","A shade for the small screen"))
        .Font(FCoreStyle::GetDefaultFontStyle("Bold",18)).ColorAndOpacity(FLinearColor(1,.86,.64))]
        +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,3)[SNew(STextBlock).Text_Lambda([this]{return Hint();}).AutoWrapText(true)
        .Font(FCoreStyle::GetDefaultFontStyle("Regular",15)).ColorAndOpacity(FLinearColor(.96,.94,.87))]
        +SVerticalBox::Slot().AutoHeight()[Bar]]]]];
    View->AddViewportWidgetContent(Panel.ToSharedRef(),28);
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
bool ACoastEightCourtyard::ReviewWheelPull(int Side,int Direction)
{
    const auto Area=ReviewPullArea.Pin();
    if (!Area || !IsCurrent() || !Drum[Side].IsValid()) return false;
    const auto& G=Area->GetCachedGeometry();
    int32 W=0,H=0;Player->GetViewportSize(W,H);
    FVector2D Center;
    if (W<=0 || H<=0 || !Player->ProjectWorldLocationToScreen(Drum[Side]->GetComponentLocation(),Center,true))
        return false;
    const FVector2f Local=G.GetLocalSize()*FVector2f(Center.X/W,Center.Y/H);
    const auto P=G.LocalToAbsolute(Local),Q=G.LocalToAbsolute(Local+FVector2f(0.f,Direction*38.f));
    constexpr uint32 LocalUser=0;
    const FPointerEvent Down(LocalUser,1u,P,P,1.f,false),Move(LocalUser,1u,Q,P,1.f,false);
    const bool Began=Area->OnTouchStarted(G,Down).IsEventHandled();
    const auto Old=Puzzle.Stop;
    const bool Moved=Area->OnTouchMoved(G,Move).IsEventHandled();
    const bool Released=Area->OnTouchEnded(G,Move).IsEventHandled();
    const bool Verified=Began && Moved && Released && Puzzle.Stop[Side]==Old[Side]+Direction && Puzzle.Stop[1-Side]==Old[1-Side];
    UE_LOG(LogTemp,Display,TEXT("Eight touch wheel=%d dir=%d hit=%d moved=%d released=%d isolated=%d"),
        Side,Direction,int(Began),int(Moved),int(Released),int(Verified));
    return Verified;
}
#endif

#undef LOCTEXT_NAMESPACE
