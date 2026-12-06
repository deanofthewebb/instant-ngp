#include "CoastLookout.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CoastLookout"
namespace
{
class SQuayGesture final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SQuayGesture) {} SLATE_ARGUMENT(ACoastLookout*,Quay) SLATE_ARGUMENT(bool,Move) SLATE_END_ARGS()
    void Construct(const FArguments& In) {Quay=In._Quay;Moving=In._Move;SetCanTick(false);}
    FVector2D ComputeDesiredSize(float) const override {return FVector2D(155,106);}
    int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32 L,const FWidgetStyle&,bool) const override {return L;}
    FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override
    {
        if (Pointer.IsSet() || !Quay.IsValid()) return FReply::Unhandled();
        Pointer=E.GetPointerIndex();Previous=G.AbsoluteToLocal(E.GetScreenSpacePosition());
        if (Moving) MoveAt(G,Previous);
        return FReply::Handled().CaptureMouse(SharedThis(this));
    }
    FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E) override
    {
        if (!Pointer.IsSet() || *Pointer!=E.GetPointerIndex() || !Quay.IsValid()) return FReply::Unhandled();
        const auto P=G.AbsoluteToLocal(E.GetScreenSpacePosition());
        if (Moving) MoveAt(G,P);
        else {const auto D=P-Previous;Quay->DragLook(float(D.X)*.48f,-float(D.Y)*.38f);}
        Previous=P;return FReply::Handled();
    }
    FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent& E) override
    {
        if (!Pointer.IsSet() || *Pointer!=E.GetPointerIndex()) return FReply::Unhandled();
        Release();return FReply::Handled().ReleaseMouseCapture();
    }
    void OnMouseCaptureLost(const FCaptureLostEvent& Event) override {Release();SLeafWidget::OnMouseCaptureLost(Event);}
    FReply OnTouchStarted(const FGeometry& G,const FPointerEvent& E) override {return OnMouseButtonDown(G,E);}
    FReply OnTouchMoved(const FGeometry& G,const FPointerEvent& E) override {return OnMouseMove(G,E);}
    FReply OnTouchEnded(const FGeometry& G,const FPointerEvent& E) override {return OnMouseButtonUp(G,E);}
private:
    void MoveAt(const FGeometry& G,FVector2D P)
    {
        const auto S=G.GetLocalSize();
        Quay->HoldMove(float((S.Y*.5-P.Y)/(S.Y*.45)),float((P.X-S.X*.5)/(S.X*.45)));
    }
    void Release(){if (Moving && Quay.IsValid()) Quay->HoldMove(0,0);Pointer.Reset();}
    bool Moving=false;
    TWeakObjectPtr<ACoastLookout> Quay;
    TOptional<uint32> Pointer;
    FVector2D Previous=FVector2D::ZeroVector;
};
}
FText ACoastLookout::Directions() const
{
    if (bReadOnly || bSaveFailed) return LOCTEXT("Write","You can walk here. This visit could not be saved.");
    if (AfterKeep>=0.f) return Spoken;
    if (Instrument==EInstrument::Fold) return LOCTEXT("FoldFrame","Turn the paper ferry until a cabin window shows through its cutout. Hold it steady.");
    if (Instrument==EInstrument::Recorder) return LOCTEXT("RecorderListen","Point the recorder toward the harbor light. Listen for the low bell and its higher answer.");
    if (LineTime>0.f) return Spoken;
    if (Walk.AtRail()) return LOCTEXT("Rail","Follow the rail with your eyes. The light stands left of the little cabin boat.");
    return LOCTEXT("Walk","Take the promenade to the timber rail. A is waiting beside the road.");
}
FText ACoastLookout::ActionText() const
{
    if (Instrument!=EInstrument::Away)
    {
        if (!InstrumentReady() || AfterKeep>=0.f) return FText::GetEmpty();
        return Instrument==EInstrument::Fold?LOCTEXT("FrameIt","Keep this window view"):LOCTEXT("SaveCall","Keep the buoy call");
    }
    if (Walk.AtCab()) return LOCTEXT("Board","Get back in A’s cab");
    switch(InSight())
    {
    case FCoastLookoutWalk::EView::HarborLight: return LOCTEXT("ReadLight","Notice the harbor light");
    case FCoastLookoutWalk::EView::CabinBoat: return LOCTEXT("ReadCabin","Notice the cabin windows");
    default: return FText::GetEmpty();
    }
}
void ACoastLookout::AddControls()
{
    auto* V=GetWorld()->GetGameViewport();if (!V) return;
    const FLinearColor Dark(.04f,.12f,.13f,.9f),Button(.16f,.35f,.34f);
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    auto Pad=[&](bool Move,FText Label)
    {
        auto Gesture=SNew(SQuayGesture).Quay(this).Move(Move);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
        ReviewPads[Move?0:1]=Gesture;
#endif
        return SNew(SBox).WidthOverride(150).HeightOverride(88)[SNew(SBorder).BorderImage(White).BorderBackgroundColor(Dark)
            [SNew(SOverlay)+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
              [SNew(STextBlock).Visibility(EVisibility::HitTestInvisible).Text(Label)]
             +SOverlay::Slot()[Gesture]]];
    };
#if PLATFORM_IOS
    const auto WalkLabel=LOCTEXT("Pad","Drag to walk"),LookLabel=LOCTEXT("Look","Drag to look");
#else
    const auto WalkLabel=LOCTEXT("Keys","Walk · W A S D"),LookLabel=LOCTEXT("Turn","Look · ← → / drag");
#endif
    Panel=SNew(SSafeZone).Padding(12).Visibility_Lambda([this]{return Current()?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
        [SNew(SOverlay)
          +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)
            [SNew(SBorder).BorderImage(White).BorderBackgroundColor(Dark).Padding(9)
              [SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).WrapTextAt(336).Text_Lambda([this]{return Directions();})]
                +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0,5)
                 [SNew(SBox).MinDesiredHeight(46)[SNew(SButton).IsFocusable(false).ButtonColorAndOpacity(Button).Text(LOCTEXT("Berth","Back to ferry case"))
                   .OnClicked_Lambda([this]{Leave(true);return FReply::Handled();})]]]]
          +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom)
            [SNew(SBox).Visibility_Lambda([this]{return Instrument==EInstrument::Away?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})[Pad(true,WalkLabel)]]
          +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom)
            [SNew(SBox).MinDesiredWidth(115).MinDesiredHeight(52).Visibility_Lambda([this]{return Instrument!=EInstrument::Away?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
              [SNew(SButton).IsFocusable(false).Text(LOCTEXT("Lower","Put away")).ButtonColorAndOpacity(Button).OnClicked_Lambda([this]{Stow();return FReply::Handled();})]]
          +SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom)[Pad(false,LookLabel)]
          +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom)
           [SNew(SBox).MinDesiredWidth(145).MinDesiredHeight(52)
             .Visibility_Lambda([this]{return ActionText().IsEmpty()?EVisibility::Collapsed:EVisibility::SelfHitTestInvisible;})
             [SNew(SButton).IsFocusable(false).ButtonColorAndOpacity(Button).HAlign(HAlign_Center).Text_Lambda([this]{return ActionText();})
                .OnClicked_Lambda([this]{Use();return FReply::Handled();})]]];
    V->AddViewportWidgetContent(Panel.ToSharedRef(),25);
}
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
bool ACoastLookout::CheckTouchControls()
{
    const auto Move=ReviewPads[0].Pin(),Look=ReviewPads[1].Pin();
    if (!Move || !Look) return false;
    auto At=[](const TSharedPtr<SWidget>& W,float X,float Y)
    {
        const auto& G=W->GetCachedGeometry();return G.LocalToAbsolute(G.GetLocalSize()*FVector2f(X,Y));
    };
    // The single local player owns both fingers on this tablet surface.
    constexpr uint32 LocalUser=0;
    const auto M0=At(Move,.5f,.5f),M1=At(Move,.5f,.07f),L0=At(Look,.35f,.5f),L1=At(Look,.65f,.48f);
    const FPointerEvent TouchMove(LocalUser,1u,M0,M0,1.f,false),DragMove(LocalUser,1u,M1,M0,1.f,false);
    const FPointerEvent TouchLook(LocalUser,2u,L0,L0,1.f,false),DragEye(LocalUser,2u,L1,L0,1.f,false);
    const double Was=Walk.Yaw;
    const auto& GM=Move->GetCachedGeometry();const auto& GL=Look->GetCachedGeometry();
    const bool Begun=Move->OnTouchStarted(GM,TouchMove).IsEventHandled() && Look->OnTouchStarted(GL,TouchLook).IsEventHandled();
    Move->OnTouchMoved(GM,DragMove);Look->OnTouchMoved(GL,DragEye);
    const bool Changed=Held.X>.8 && FMath::Abs(FCoastLookoutWalk::Difference(Walk.Yaw,Was))>8.;
    Look->OnTouchEnded(GL,DragEye);const bool Independent=Held.X>.8;
    Move->OnTouchEnded(GM,DragMove);
    return Begun && Changed && Independent && Held.IsNearlyZero();
}
#endif
#undef LOCTEXT_NAMESPACE
