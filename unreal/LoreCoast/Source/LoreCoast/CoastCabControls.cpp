#include "CoastCabJourney.h"
#include "CoastLookout.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CoastCab"
namespace
{
using Route=FCoastCabRoute;
using Road=Route::ERoad;
class SCabChart final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SCabChart) {} SLATE_ARGUMENT(const Route*, Trip) SLATE_END_ARGS()
    void Construct(const FArguments& In) { Trip=In._Trip; SetCanTick(false); }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(330,94); }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Draw,int32 L,const FWidgetStyle&,bool) const override
    {
        if (!Trip) return L;
        const auto Size=G.GetLocalSize();
        auto Point=[&](double X,double Y)
        {
            return FVector2f(12.+(Size.X-24.)*X/Route::End,Size.Y*.55+(Size.Y*.43)*Y/2650.);
        };
        for (auto Branch:{Road::Harbor,Road::Market})
        {
            TArray<FVector2f> Points;
            for (int I=0;I<=72;++I)
            {
                double X=Route::End*I/72.;
                Points.Add(Point(X,Route::Center(X,Branch)));
            }
            const FLinearColor Ink=Trip->Road==Branch ? FLinearColor(.99f,.79f,.38f) :
                Branch==Road::Harbor ? FLinearColor(.39f,.78f,.74f) : FLinearColor(.85f,.63f,.52f);
            FSlateDrawElement::MakeLines(Draw,L,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::None,Ink,true,3.f);
        }
        auto Mark=[&](FVector2f Mid,float Radius,FLinearColor Tint)
        {
            const TArray<FVector2f> Shape={Mid+FVector2f(-Radius,0),Mid+FVector2f(0,-Radius),Mid+FVector2f(Radius,0),Mid+FVector2f(0,Radius),Mid+FVector2f(-Radius,0)};
            FSlateDrawElement::MakeLines(Draw,L+1,G.ToPaintGeometry(),Shape,ESlateDrawEffect::None,Tint,true,2.f);
        };
        Mark(Point(Route::Lookout,Route::Center(Route::Lookout,Road::Unchosen)),4.f,FLinearColor(.46f,.86f,.84f));
        Mark(Point(Route::End,Route::Center(Route::End,Road::Unchosen)),5.f,FLinearColor(.95f,.78f,.45f));
        Mark(Point(Trip->X,Route::Center(Trip->X,Trip->Road)+Trip->Lane),6.f,FLinearColor::White);
        return L+1;
    }
private:
    const Route* Trip=nullptr;
};
}

FText ACoastCabJourney::Directions() const
{
    if (bReadOnly || bSaveFailed) return LOCTEXT("Unsaved","The cab can keep going. This trip could not be saved.");
    if (HasArrived()) return LOCTEXT("Parked","Map room · A has pulled up beside the brass doors.");
    if (Route.Stop==FCoastCabRoute::EStop::Lookout) return LOCTEXT("AtLookout","Tide lookout · Walk to the timber rail, or keep driving with Five.");
    if (Route.NearFork()) return LOCTEXT("ChooseRoad","Choose your road. Harbor bends left. Market bends right.");
    if (Route.X>=Route.End-1270.) return LOCTEXT("ApproachMap","Map room ahead · Brake by the brass doors to park.");
    if (std::abs(Route.X-Route.Lookout)<900.) return LOCTEXT("ApproachLook","Tide lookout · Brake beside the rail to stop, or keep driving.");
    if (Route.X<Route.Fork) return LOCTEXT("PullOut","Ferry stand · Hold Drive to pull away with A.");
    if (Route.X>=Route.Merge) return LOCTEXT("Promenade","The map-room promenade · Look for the harbor chart above the doors.");
    if (Route.Road==FCoastCabRoute::ERoad::Harbor) return LOCTEXT("Bridge","Harbor causeway · Follow the white bridge rail toward the lookout.");
    return LOCTEXT("Market","Market street · Follow the awnings downhill to the promenade.");
}
FText ACoastCabJourney::ActionName() const
{
    if (HasArrived()) return LOCTEXT("Enter","Enter map room");
    if (Route.Stop==FCoastCabRoute::EStop::Lookout) return LOCTEXT("Roll","Keep driving");
    if (Route.CanVisitLookout()) return LOCTEXT("View","Stop at lookout");
    return LOCTEXT("Park","Park at map room");
}
void ACoastCabJourney::AddControls()
{
    auto* View=GetWorld()->GetGameViewport();
    if (!View) return;
    const FLinearColor Sea(.11f,.37f,.36f), Sand(.53f,.32f,.13f), Dark(.10f,.18f,.22f);
    const FLinearColor Ink(.012f,.042f,.05f,.95f);
    auto Visible=[](bool Value){return Value?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;};
    auto Tap=[&](FText Label,const FLinearColor Tint,TFunction<void()> Fn)
    {
        return SNew(SBox).MinDesiredWidth(78).MinDesiredHeight(48).Padding(2)
            [SNew(SButton).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
                .ButtonColorAndOpacity(Tint).ContentPadding(FMargin(10,4)).Text(Label)
                .OnClicked_Lambda([Fn=MoveTemp(Fn)]{ Fn(); return FReply::Handled(); })];
    };
    auto Hold=[&](FText Label,bool ACoastCabJourney::*Field,const FLinearColor Tint)
    {
        return SNew(SBox).MinDesiredWidth(74).MinDesiredHeight(54).Padding(2)
            [SNew(SButton).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
                .ButtonColorAndOpacity(Tint).Text(Label)
                .OnPressed_Lambda([this,Field]{ this->*Field=true; })
                .OnReleased_Lambda([this,Field]{ this->*Field=false; })];
    };
#if PLATFORM_IOS
    const auto ChartLabel=LOCTEXT("Chart","Chart"), LeftLabel=LOCTEXT("Left","◀ Left"), RightLabel=LOCTEXT("Right","Right ▶");
    const auto GasLabel=LOCTEXT("Gas","Drive"), BrakeLabel=LOCTEXT("Brake","Brake");
#else
    const auto ChartLabel=LOCTEXT("ChartKey","Chart [M]"), LeftLabel=LOCTEXT("LeftKey","◀ [A]"), RightLabel=LOCTEXT("RightKey","[D] ▶");
    const auto GasLabel=LOCTEXT("GasKey","Drive [W]"), BrakeLabel=LOCTEXT("BrakeKey","Brake [S]");
#endif
    Controls=SNew(SSafeZone)
        .Padding(12)
        .Visibility_Lambda([this,Visible]{return Visible(Driver.IsValid() && Driver->GetViewTarget()==this);})
        [SNew(SOverlay)
          +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)
          [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Ink).Padding(9)
           [SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).WrapTextAt(375).ColorAndOpacity(FLinearColor::White)
                .Font(FCoreStyle::GetDefaultFontStyle("Bold",16)).Text_Lambda([this]{return Directions();})]
            +SVerticalBox::Slot().AutoHeight().Padding(0,4)
                [SNew(SHorizontalBox)
                  +SHorizontalBox::Slot().AutoWidth()[Tap(ChartLabel,Dark,[this]{bChart=!bChart;})]
                  +SHorizontalBox::Slot().AutoWidth()[Tap(LOCTEXT("Back","Back to case"),Dark,[this]{Leave();})]]
            +SVerticalBox::Slot().AutoHeight()[SNew(SBox).Visibility_Lambda([this,Visible]{return Visible(bChart);})
                [SNew(SVerticalBox)
                 +SVerticalBox::Slot().AutoHeight()[SNew(SCabChart).Trip(&Route)]
                 +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("Legend","Harbor above · Market below · ◆ Lookout and map room"))]]]
            +SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox).Visibility_Lambda([this,Visible]{return Visible(Route.NearFork());})
                +SHorizontalBox::Slot().AutoWidth()[Tap(LOCTEXT("ToHarbor","Harbor left"),Sea,[this]{if(Route.Choose(Road::Harbor)) Save();})]
                +SHorizontalBox::Slot().AutoWidth()[Tap(LOCTEXT("ToMarket","Market right"),Sand,[this]{if(Route.Choose(Road::Market)) Save();})]]]]
          +SOverlay::Slot().VAlign(VAlign_Bottom).HAlign(HAlign_Fill)
          [SNew(SHorizontalBox)
           +SHorizontalBox::Slot().AutoWidth()[SNew(SHorizontalBox).Visibility_Lambda([this,Visible]{return Visible(Route.Stop==FCoastCabRoute::EStop::Driving);})
                +SHorizontalBox::Slot().AutoWidth()[Hold(LeftLabel,&ACoastCabJourney::bLeft,Dark)]
                +SHorizontalBox::Slot().AutoWidth()[Hold(RightLabel,&ACoastCabJourney::bRight,Dark)]]
           +SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Center)
                [SNew(SHorizontalBox)
                 +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).MinDesiredHeight(54).Visibility_Lambda([this,Visible]{
                    return Visible(HasArrived() || Route.Stop==FCoastCabRoute::EStop::Lookout || Route.CanVisitLookout() || Route.CanPark());})
                    [SNew(SButton).IsFocusable(false).HAlign(HAlign_Center).ButtonColorAndOpacity(Sand)
                     .Text_Lambda([this]{return ActionName();}).OnClicked_Lambda([this]{Act();return FReply::Handled();})]]
                 +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Visibility_Lambda([this,Visible]{return Visible(Route.Stop==FCoastCabRoute::EStop::Lookout);})
                    [Tap(LOCTEXT("StepOut","Step out"),Sea,[this]{ACoastLookout::StepOut(*this);})]]
                 +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Visibility_Lambda([this,Visible]{return Visible(HasArrived());})
                    [Tap(LOCTEXT("Reride","Drive again"),Dark,[this]{Replay();})]]]
           +SHorizontalBox::Slot().AutoWidth()[SNew(SHorizontalBox).Visibility_Lambda([this,Visible]{return Visible(Route.Stop==FCoastCabRoute::EStop::Driving);})
                +SHorizontalBox::Slot().AutoWidth()[Hold(BrakeLabel,&ACoastCabJourney::bBrake,Sand)]
                +SHorizontalBox::Slot().AutoWidth()[Hold(GasLabel,&ACoastCabJourney::bGas,Sea)]]]];
    View->AddViewportWidgetContent(Controls.ToSharedRef(),23);
}
#undef LOCTEXT_NAMESPACE
