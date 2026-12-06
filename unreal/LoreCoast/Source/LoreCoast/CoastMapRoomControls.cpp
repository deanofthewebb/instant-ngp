#include "CoastMapRoom.h"
#include "CoastChapters.h"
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
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CoastChartUI"
namespace
{
class SChartSail final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SChartSail) {}
        SLATE_ARGUMENT(ACoastMapRoom*, Room)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args) { Room=Args._Room; }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D(1,1); }
    int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,
        int32 Layer,const FWidgetStyle&,bool) const override { return Layer; }
    FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& E) override
    {
        if (!Room.IsValid() || (!E.IsTouchEvent() && E.GetEffectingButton()!=EKeys::LeftMouseButton) || Pointer.IsSet())
            return FReply::Unhandled();
        Pointer=E.GetPointerIndex();
        return FReply::Handled().CaptureMouse(SharedThis(this));
    }
    FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E) override
    {
        if (!Room.IsValid() || !Pointer.IsSet() || *Pointer!=E.GetPointerIndex()) return FReply::Unhandled();
        const auto D=G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.AbsoluteToLocal(E.GetLastScreenSpacePosition());
        const auto Size=G.GetLocalSize();
        Room->Steer(3.2f*D.X/FMath::Max(float(Size.X),1.f),-3.2f*D.Y/FMath::Max(float(Size.Y),1.f));
        return FReply::Handled();
    }
    FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent& E) override
    {
        if (!Pointer.IsSet() || *Pointer!=E.GetPointerIndex()) return FReply::Unhandled();
        Pointer.Reset(); return FReply::Handled().ReleaseMouseCapture();
    }
    void OnMouseCaptureLost(const FCaptureLostEvent& Event) override { Pointer.Reset(); SLeafWidget::OnMouseCaptureLost(Event); }
    FReply OnTouchStarted(const FGeometry& G,const FPointerEvent& E) override { return OnMouseButtonDown(G,E); }
    FReply OnTouchMoved(const FGeometry& G,const FPointerEvent& E) override { return OnMouseMove(G,E); }
    FReply OnTouchEnded(const FGeometry& G,const FPointerEvent& E) override { return OnMouseButtonUp(G,E); }
private:
    TOptional<uint32> Pointer;
    TWeakObjectPtr<ACoastMapRoom> Room;
};
}
void ACoastMapRoom::AddControls()
{
    auto* View=GetWorld()->GetGameViewport();
    if (!View) return;
    using A=EAction;
    const TPair<FKey,A> Bindings[]={{EKeys::Q,A::DialLeft},{EKeys::E,A::DialRight},{EKeys::F,A::Read},
        {EKeys::J,A::Split},{EKeys::H,A::Reach},{EKeys::Two,A::TwoCatch},{EKeys::One,A::OneCatch},
        {EKeys::L,A::Lift},{EKeys::SpaceBar,A::Skip},{EKeys::R,A::Replay},{EKeys::M,A::Calm},{EKeys::Escape,A::Leave},{EKeys::Eight,A::Courtyard},{EKeys::Nine,A::Bench},{EKeys::T,A::Duet},{EKeys::C,A::Crane},{EKeys::P,A::Harbor},{EKeys::G,A::Bridge},{EKeys::N,A::Garden},{EKeys::O,A::Overlook}};
    for (const auto& B:Bindings)
    {
        FInputKeyBinding Key(FInputChord(B.Key),IE_Pressed);
        Key.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACoastMapRoom::Use,B.Value);
        Key.bConsumeInput=false; InputComponent->KeyBindings.Add(MoveTemp(Key));
    }

    using Seven=FCoastSevenPuzzle::EAction;
    const TPair<FKey,Seven> RailKeys[]={{EKeys::Seven,Seven::Begin},{EKeys::J,Seven::Regroup},
        {EKeys::Five,Seven::HoldRail},{EKeys::Two,Seven::BraceFeet},{EKeys::Q,Seven::TowardLamp},
        {EKeys::E,Seven::TowardScreen},{EKeys::K,Seven::KeepOutline},{EKeys::V,Seven::Recall},{EKeys::B,Seven::Back}};
    for (const auto& B:RailKeys)
    {
        FInputKeyBinding Key(FInputChord(B.Key),IE_Pressed);
        Key.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACoastMapRoom::UseSeven,B.Value);
        Key.bConsumeInput=false; InputComponent->KeyBindings.Add(MoveTemp(Key));
    }

    auto Bar=SNew(SWrapBox).UseAllottedSize(true);
    auto Button=[&](A Action,FText Label,FText Alternate=FText())
    {
        Bar->AddSlot().Padding(2.f)
        [SNew(SBox).MinDesiredHeight(44)
        .Visibility_Lambda([this,Action]{return Available(Action) && PlaceShown(Action) ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;})
        [SNew(SButton).IsFocusable(Action==A::Courtyard).HAlign(HAlign_Center).VAlign(VAlign_Center)
        .ButtonColorAndOpacity(Action==A::Leave || Action==A::Calm ? FLinearColor(.05,.16,.17) : FLinearColor(.15,.28,.23))
        .ContentPadding(FMargin(11,4))
        .OnClicked_Lambda([this,Action]{Use(Action);return FReply::Handled();})
        [SNew(STextBlock).ColorAndOpacity(FLinearColor(.98,.94,.82)).Font(FCoreStyle::GetDefaultFontStyle("Bold",13))
        .Text_Lambda([this,Action,Label,Alternate]{
            if ((Action==A::Split && Progress.Split) || (Action==A::TwoCatch && Progress.TwoOnCatch) ||
                (Action==A::OneCatch && Progress.OneOnCatch) || (Action==A::Calm && Progress.QuietCamera)) return Alternate;
            return Label;
        })]]];
    };
    Button(A::DialLeft,LOCTEXT("Prev","◀ Socket")); Button(A::DialRight,LOCTEXT("Next","Socket ▶"));
    Button(A::Read,LOCTEXT("Read","Scan the socket")); Button(A::Split,LOCTEXT("Split","Split Three"),LOCTEXT("Join","Join Two + One"));
    Button(A::Reach,LOCTEXT("Reach","Reach the high ring"));
    Button(A::TwoCatch,LOCTEXT("Two","Two · Hold the pair"),LOCTEXT("TwoOff","Two · Step off"));
    Button(A::OneCatch,LOCTEXT("One","One · Hold the dot"),LOCTEXT("OneOff","One · Step off"));
    Button(A::Lift,LOCTEXT("Lift","Lift the fold")); Button(A::Skip,LOCTEXT("Skip","Skip"));
    Button(A::Replay,LOCTEXT("Replay","Replay the reveal"));
    Button(A::Calm,LOCTEXT("Cam","Use steady camera"),LOCTEXT("Cinema","Use cut-ins"));
    auto RailButton=[&](Seven Action,FText Label,FText Alternate=FText())
    {
        auto Caption=[this,Action,Label,Alternate]
        {
            if ((Action==Seven::Regroup && SevenProgress.Split) ||
                (Action==Seven::HoldRail && SevenProgress.FiveHolding) ||
                (Action==Seven::BraceFeet && SevenProgress.TwoBracing)) return Alternate;
            return Label;
        };
        Bar->AddSlot().Padding(2.f)
        [SNew(SBox).MinDesiredWidth(44).MinDesiredHeight(44)
        .Visibility_Lambda([this,Action]{return CanSeven(Action) && (Action!=Seven::Begin || bShowPlaces || SevenProgress.Favorite<0) ?
            EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;})
        [SNew(SButton).IsFocusable(true).ButtonColorAndOpacity(FLinearColor(.15,.28,.23))
        .ContentPadding(FMargin(11,4)).HAlign(HAlign_Center)
        .OnClicked_Lambda([this,Action]{UseSeven(Action);return FReply::Handled();})
        [SNew(STextBlock).ColorAndOpacity(FLinearColor(.98,.94,.82))
            .Font(FCoreStyle::GetDefaultFontStyle("Bold",13)).Text_Lambda(Caption)]]];
    };
    RailButton(Seven::Begin,LOCTEXT("SevenEnter","7 · Visit Seven’s theatre"));
    RailButton(Seven::Regroup,LOCTEXT("SevenSplit","J · Split Seven"),LOCTEXT("SevenJoin","J · Rejoin Five and Two"));
    RailButton(Seven::HoldRail,LOCTEXT("RailOn","5 · Hold the rail"),LOCTEXT("RailOff","5 · Release the rail"));
    RailButton(Seven::BraceFeet,LOCTEXT("FeetOn","2 · Steady the feet"),LOCTEXT("FeetOff","2 · Step off"));
    RailButton(Seven::TowardLamp,LOCTEXT("NearLamp","Q · Closer to the lamp"));
    RailButton(Seven::TowardScreen,LOCTEXT("NearCloth","E · Closer to the screen"));
    RailButton(Seven::KeepOutline,LOCTEXT("SaveOutline","K · Keep this outline"));
    RailButton(Seven::Recall,LOCTEXT("RecallOutline","V · Recall my outline"));
    RailButton(Seven::Back,LOCTEXT("ReturnChart","B · Back to the harbor chart"));
    Button(A::Courtyard,LOCTEXT("EightCourtyard","8 · Enter Eight’s courtyard"));
    Button(A::Bench,LOCTEXT("NineBench","9 · Visit Nine’s listening bench"));
    Button(A::Duet,LOCTEXT("TenDuet","T · Visit Ten’s duet windows"));
    Button(A::Crane,LOCTEXT("TwelveCrane","C · Visit Twelve’s loading bay"));
    Button(A::Harbor,LOCTEXT("FifteenHarbor","P · Visit Fifteen’s quay workbench"));
    Button(A::Bridge,LOCTEXT("EighteenBridge","G · Visit Eighteen’s lock bridge"));
    Button(A::Garden,LOCTEXT("TwentyGarden","N · Visit Twenty’s garden path"));
    Button(A::Overlook,LOCTEXT("TwentyOneOverlook","O · Visit Twenty-One’s overlook"));
    // The next place always shows; the places already finished wait behind one toggle.
    for (int32 Index=0;Index<CoastChapters::LaterCount();++Index)
    {
        const int32 Number=CoastChapters::LaterNumber(Index);
        Bar->AddSlot().Padding(2.f)
        [SNew(SBox).MinDesiredHeight(44)
        .Visibility_Lambda([this,Number]{return ChapterShown(Number) ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;})
        [SNew(SButton).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
        .ButtonColorAndOpacity(FLinearColor(.15,.28,.23)).ContentPadding(FMargin(11,4))
        .OnClicked_Lambda([this,Number]{VisitChapter(Number);return FReply::Handled();})
        [SNew(STextBlock).ColorAndOpacity(FLinearColor(.98,.94,.82)).Font(FCoreStyle::GetDefaultFontStyle("Bold",13))
        .Text(CoastChapters::ButtonLabel(Number))]]];
    }
    {
        Bar->AddSlot().Padding(2.f)
        [SNew(SBox).MinDesiredHeight(44)
        .Visibility_Lambda([this]{return IsCurrent() && !SevenProgress.Active && InsertTime<0.f && Progress.Beacons==3 &&
            CoastChapters::CompleteCached(9) ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;})
        [SNew(SButton).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
        .ButtonColorAndOpacity(FLinearColor(.05,.16,.17)).ContentPadding(FMargin(11,4))
        .OnClicked_Lambda([this]{TogglePlaces();return FReply::Handled();})
        [SNew(STextBlock).ColorAndOpacity(FLinearColor(.98,.94,.82)).Font(FCoreStyle::GetDefaultFontStyle("Bold",13))
        .Text_Lambda([this]{return bShowPlaces ? LOCTEXT("HidePlaces","Hide opened places") : LOCTEXT("ShowPlaces","Show opened places");})]]];
    }
    Button(A::Leave,LOCTEXT("Leave","Return to the cab"));
    Panel=SNew(SOverlay)
        .Visibility_Lambda([this]{return IsCurrent() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;})
        +SOverlay::Slot()[SNew(SChartSail).Room(this).Visibility_Lambda([this]{
            return !SevenProgress.Active && InsertTime<0.f && Progress.Stage==FCoastShadowPuzzle::EStage::Sailing ? EVisibility::Visible : EVisibility::Collapsed;})]
        +SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
        [SNew(SSafeZone).HAlign(HAlign_Left).Padding(14)
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.018,.052,.057,.94)).Padding(FMargin(13,8))
        [SNew(SBox)
        // The full safe width keeps the two low roller feet above the controls at 4:3.
        .WidthOverride_Lambda([this]{return SevenProgress.Active || bShowPlaces ? FOptionalSize(1350.f) : FOptionalSize();})
        // The opened places are a list: it spreads across the screen in rows.
        .MaxDesiredWidth_Lambda([this]{return FOptionalSize(SevenProgress.Active || bShowPlaces ? 1350.f : 540.f);})
        [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()
        [SNew(STextBlock).Text_Lambda([this]{return SevenProgress.Active ? LOCTEXT("SevenTitle","Five positions for a shadow") : LOCTEXT("Title","The shadow ferry");}).ColorAndOpacity(FLinearColor(.92,.80,.54))
            .Font(FCoreStyle::GetDefaultFontStyle("Bold",18))]
        +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,4)
        [SNew(STextBlock).Text_Lambda([this]{return Instruction();}).WrapTextAt_Lambda([this]{return SevenProgress.Active || bShowPlaces ? 1120.f : 440.f;})
            .ColorAndOpacity(FLinearColor(.95,.93,.85)).Font(FCoreStyle::GetDefaultFontStyle("Regular",15))]
        +SVerticalBox::Slot().AutoHeight()[Bar]]]]];
    View->AddViewportWidgetContent(Panel.ToSharedRef(),28);
}
#undef LOCTEXT_NAMESPACE
