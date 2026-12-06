#include "CoastRoleSession.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CoastSiblings"
using EChapter = FCoastRoleProgress::EChapter;

FText ACoastRoleSession::Heading() const
{
    if (InPortrait()) return RoleDisplayName(PortraitRole);
    if (HandoffLeft>0.f) return LOCTEXT("Handoff","The three brass bands");
    if (IsChoosing()) return LOCTEXT("ChooseRoute","Where will you begin?");
    if (!HasMetSibling())
    {
        const FText Title = Story.Lead == ECoastSibling::Explorer ? LOCTEXT("PaperTitle","The paper windows")
            : LOCTEXT("SoundTitle","A postcard you can hear");
        if (DisplayNames[Story.Index()].IsEmpty()) return Title;
        return FText::Format(LOCTEXT("NamedChapter","{0} · {1}"),RoleDisplayName(Story.Lead),Title);
    }
    return RoleDisplayName(Story.Lead);
}

FText ACoastRoleSession::StoryLine() const
{
    if (bSaveFailed || bUnreadable) return LOCTEXT("ReadOnly","Progress is available this visit. Saving is unavailable.");
    if (HandoffLeft>0.f) return LOCTEXT("Matchcut","Both paths meet at this light.");
    if (SpeechLeft > 0.f) return Response;
    if (IsChoosing()) return LOCTEXT("FirstChoice","Two siblings, one ferry. Whose discovery comes first?");
    if (HasMetSibling()) return FText::GetEmpty();
    if (Story.Lead == ECoastSibling::Explorer)
    {
        if (Story.Step()==0) return LOCTEXT("PaperAction","I cut two little windows in this ferry. Can I get sunlight through both?");
        if (Story.Step()==1) return LOCTEXT("PaperAligned","There! Both windows catch the sun. What is that lamp under the canopy?");
        return FText::Format(LOCTEXT("PaperSawNamed","{0}: Which light can you see from up there?"),RoleDisplayName(Story.Lead));
    }
    if (Story.Step()==0) return FText::Format(LOCTEXT("RecorderReadyNamed","{0}: Rope, water… my sound postcard is missing an answer. First, that knock."),RoleDisplayName(Story.Lead));
    if (Story.Step()==1) return LOCTEXT("KnockCaught","Mooring line  •  •    •     Now listen beyond the rail for the wash of the water.");
    if (Story.Step()==2) return LOCTEXT("WaterCaught","Water  ≈ ≈ ≈     The ferry leaves one long, quiet beat. Mark the shore lamp on the chart.");
    return FText::Format(LOCTEXT("QuaySawNamed","{0}: Could you try the lamp below my balcony?"),RoleDisplayName(Story.Lead));
}

void ACoastRoleSession::AddControls()
{
    auto* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport) return;
    enum class EButton { Explorer, Navigator, Advance, Ask, Switch, Stay, Project };
    auto Visible = [this](EButton B)
    {
        if (InPortrait() || HandoffLeft>0.f) return B==EButton::Advance;
        switch (B)
        {
        case EButton::Explorer: case EButton::Navigator: return IsChoosing();
        case EButton::Advance: return Story.Chapter==EChapter::Discover || Story.Chapter==EChapter::Meet;
        case EButton::Ask: return !Story.Offered && (Story.Chapter==EChapter::Meet || HasMetSibling());
        case EButton::Switch: return Story.CanHandOver(AtMission(),EarnedFive());
        case EButton::Stay: return Story.Offered;
        case EButton::Project: return HasMetSibling() && !Story.Offered && Story.Step() < Story.LastStep(Story.Lead);
        }
        return false;
    };
    auto Label = [this](EButton B)
    {
        const bool Explorer = Story.Lead == ECoastSibling::Explorer;
        switch (B)
        {
        case EButton::Explorer: return FText::Format(LOCTEXT("StartPaperNamed","{0} · Paper ferry"),RoleDisplayName(ECoastSibling::Explorer));
        case EButton::Navigator: return FText::Format(LOCTEXT("StartSoundNamed","{0} · Sound postcard"),RoleDisplayName(ECoastSibling::Navigator));
        case EButton::Ask: return FText::Format(LOCTEXT("CallPartner","Call {0}"),RoleDisplayName(Story.Partner()));
        case EButton::Stay: return LOCTEXT("Defer","Stay here");
        case EButton::Switch: return FText::Format(LOCTEXT("AsPartner","Lead as {0}"),RoleDisplayName(Story.Partner()));
        case EButton::Project: return Explorer ? LOCTEXT("ReturnPaper","Paper ferry") : LOCTEXT("ReturnChart","Sound postcard");
        case EButton::Advance:
            if (InPortrait() || HandoffLeft>0.f) return LOCTEXT("SkipHandoff","Skip");
            if (Story.Chapter==EChapter::Meet) return LOCTEXT("Walk","Meet at the lantern");
            if (Explorer) return Story.Step()==0 ? LOCTEXT("TiltFold","Turn the fold") : LOCTEXT("Sight","Sight the lantern");
            if (Story.Step()==0) return LOCTEXT("RecordRope","Record the mooring line");
            if (Story.Step()==1) return LOCTEXT("RecordWater","Record the water");
            return LOCTEXT("MapLamp","Mark the shore lamp");
        }
        return FText::GetEmpty();
    };
    const FLinearColor Sand(1.f,.77f,.4f), SeaGlass(.49f,.83f,.75f), Pearl(.94f,.93f,.82f);
    auto Button = [this,Visible,Label](EButton B, FLinearColor Tint, TCHAR Key)
    {
        return SNew(SBox).MinDesiredHeight(48).Padding(FMargin(0,4,5,0))
            .Visibility_Lambda([Visible,B]{ return Visible(B) ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
            [
                SNew(SButton).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
                .ButtonColorAndOpacity(Tint).ContentPadding(FMargin(10,5))
                .OnClicked_Lambda([this,B]
                {
                    switch (B)
                    {
                    case EButton::Explorer: Choose(ECoastSibling::Explorer); break;
                    case EButton::Navigator: Choose(ECoastSibling::Navigator); break;
                    case EButton::Ask: Ask(); break;
                    case EButton::Stay: Stay(); break;
                    case EButton::Switch: Handover(); break;
                    case EButton::Advance: Advance(); break;
                    case EButton::Project: Revisit(); break;
                    }
                    return FReply::Handled();
                })
                [
                    SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",13))
                    .ColorAndOpacity(FLinearColor::White)
                    .Text_Lambda([Label,B,Key]
                    {
#if PLATFORM_IOS
                        return Label(B);
#else
                        return FText::FromString(FString::Printf(TEXT("%s  [%c]"),*Label(B).ToString(),Key));
#endif
                    })
                ]
            ];
    };
    Panel = SNew(SSafeZone).HAlign(HAlign_Left)
        .VAlign(VAlign_Top)
        .Visibility_Lambda([this]{ return DuringCut() || bPortraitHeld ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible; })
        .Padding(15)
        [
            SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(.012f,.036f,.047f,.94f)).Padding(FMargin(16,10))
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(STextBlock).Text_Lambda([this]{return Heading();})
                    .Font(FCoreStyle::GetDefaultFontStyle("Bold",18)).ColorAndOpacity(Pearl)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0)
                [
                    SNew(STextBlock).WrapTextAt(365).Font(FCoreStyle::GetDefaultFontStyle("Regular",14))
                    .Visibility_Lambda([this]{return StoryLine().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible;})
                    .ColorAndOpacity(Pearl).Text_Lambda([this]{return StoryLine();})
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth()[Button(EButton::Explorer,Sand,'1')]
                    + SHorizontalBox::Slot().AutoWidth()[Button(EButton::Navigator,SeaGlass,'2')]
                    + SHorizontalBox::Slot().AutoWidth()[Button(EButton::Advance,Sand,'F')]
                    + SHorizontalBox::Slot().AutoWidth()[Button(EButton::Ask,SeaGlass,'H')]
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth()[Button(EButton::Switch,Sand,'V')]
                    + SHorizontalBox::Slot().AutoWidth()[Button(EButton::Stay,Pearl,'C')]
                    + SHorizontalBox::Slot().AutoWidth()[Button(EButton::Project,Pearl,'P')]
                ]
            ]
        ];
    Viewport->AddViewportWidgetContent(Panel.ToSharedRef(),8);
}

#undef LOCTEXT_NAMESPACE
