#include "SCoastCrewAlbum.h"
#include "CoastChapters.h"

#include "CoastAlbumBookmark.h"
#include "CoastCrewPortraits.h"
#include "LoreCrewAlbumContent.h"
#include "Brushes/SlateColorBrush.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CoastCrewAlbum"

namespace CoastAlbumStyle
{
const FLinearColor Ink(0.055f, 0.12f, 0.16f);
const FLinearColor Paper(0.965f, 0.945f, 0.885f);
const FLinearColor Card(0.995f, 0.985f, 0.95f);
const FLinearColor Quiet(0.87f, 0.90f, 0.855f);
const FLinearColor Muted(0.08f, 0.12f, 0.13f);
const FLinearColor Mint(0.035f, 0.14f, 0.085f);
const FLinearColor Blue(0.045f, 0.12f, 0.22f);
const FLinearColor Gold(0.17f, 0.095f, 0.025f);
const FLinearColor Selection(0.06f, 0.19f, 0.28f);

FButtonStyle FlatButton(const FLinearColor& Normal, const FLinearColor& Hover)
{
    FButtonStyle Style = FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("Button");
    Style.SetNormal(FSlateColorBrush(Normal));
    Style.SetHovered(FSlateColorBrush(Hover));
    Style.SetPressed(FSlateColorBrush(Hover));
    Style.SetDisabled(FSlateColorBrush(Quiet));
    Style.SetNormalPadding(FMargin(8, 4));
    Style.SetPressedPadding(FMargin(8, 4));
    return Style;
}

FText ContentText(const char* Text)
{
    return FText::FromString(UTF8_TO_TCHAR(Text));
}
}

void SCoastCrewAlbum::Construct(const FArguments& InArgs)
{
    using namespace CoastAlbumStyle;
    bHasShoreCrew = InArgs._HasShoreCrew;
    bHasFive = InArgs._HasFive;
    bHasSix = InArgs._HasSix;
    bAtSevenTheatre = InArgs._AtSevenTheatre;
    bHasSeven = InArgs._HasSeven;
    bHasEight = InArgs._HasEight;
    bHasNine = InArgs._HasNine;
    bHasTen = InArgs._HasTen;
    bHasTwelve = InArgs._HasTwelve;
    bHasFifteen = InArgs._HasFifteen;
    bHasEighteen = InArgs._HasEighteen;
    bHasTwenty = InArgs._HasTwenty;
    bHasTwentyOne = InArgs._HasTwentyOne;
    LaterKept = InArgs._LaterKept;
    Closed = InArgs._OnClosed;
    BookmarkedNumber = FCoastAlbumBookmark::Read();
    if (BookmarkedNumber < 1 || BookmarkedNumber > 100) BookmarkedNumber = 0;
    SelectedNumber = BookmarkedNumber > 0 ? BookmarkedNumber : 1;
    DecadeIndex = (SelectedNumber - 1) / 10;
    QuietButtonStyle = FlatButton(Quiet, FLinearColor(0.78f, 0.85f, 0.84f));
    CardButtonStyle = FlatButton(Card, FLinearColor(0.92f, 0.95f, 0.91f));
    PrimaryButtonStyle = FlatButton(Ink, FLinearColor(0.07f, 0.16f, 0.19f));

#if PLATFORM_IOS
    const FText FooterHint = LOCTEXT("TouchHint", "Tap a portrait to look closer. Swipe its story to read more. Bookmark a place to return to next time.");
#else
    const FText FooterHint = LOCTEXT("KeyboardHint", "Tap a portrait to look closer.  /  Arrows: browse   Page Up/Down: decades   Tab: controls   Esc: back");
#endif

    TSharedRef<SHorizontalBox> DecadeRow = SNew(SHorizontalBox);
    DecadeRow->AddSlot().AutoWidth().Padding(0, 0, 7, 0)
    [
        SNew(SBox).WidthOverride(56).HeightOverride(56)
        [
            SAssignNew(PreviousButton, SButton)
            .ButtonStyle(&QuietButtonStyle).IsFocusable(true)
            .HAlign(HAlign_Center).VAlign(VAlign_Center)
            .ToolTipText(LOCTEXT("PreviousDecadeTip", "Previous ten entries (Page Up)"))
            .IsEnabled_Lambda([this] { return DecadeIndex > 0; })
            .OnClicked_Lambda([this] { ChangePage(DecadeIndex - 1); return FReply::Handled(); })
            [SNew(STextBlock).Text(LOCTEXT("Previous", "<"))
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 24)).ColorAndOpacity(Ink)]
        ]
    ];
    for (int32 Page = 0; Page < 10; ++Page)
    {
        TSharedPtr<SButton> Button;
        DecadeRow->AddSlot().FillWidth(1).Padding(3, 0)
        [
            SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor_Lambda([this, Page] { return DecadeIndex == Page ? Selection : Quiet; })
            .Padding(2)
            [
                SAssignNew(Button, SButton)
                .ButtonStyle(&QuietButtonStyle).IsFocusable(true)
                .HAlign(HAlign_Center).VAlign(VAlign_Center)
                .ToolTipText(FText::Format(LOCTEXT("DecadeTip", "Show entries {0} to {1}"), FText::AsNumber(Page * 10 + 1), FText::AsNumber(Page * 10 + 10)))
                .OnClicked_Lambda([this, Page] { ChangePage(Page); return FReply::Handled(); })
                [
                    SNew(STextBlock)
                    .Text(FText::FromString(FString::Printf(TEXT("%d-%d"), Page * 10 + 1, Page * 10 + 10)))
                    .Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)).ColorAndOpacity(Ink)
                ]
            ]
        ];
        DecadeButtons.Add(Button);
    }
    DecadeRow->AddSlot().AutoWidth().Padding(7, 0, 0, 0)
    [
        SNew(SBox).WidthOverride(56).HeightOverride(56)
        [
            SAssignNew(NextButton, SButton)
            .ButtonStyle(&QuietButtonStyle).IsFocusable(true)
            .HAlign(HAlign_Center).VAlign(VAlign_Center)
            .ToolTipText(LOCTEXT("NextDecadeTip", "Next ten entries (Page Down)"))
            .IsEnabled_Lambda([this] { return DecadeIndex < 9; })
            .OnClicked_Lambda([this] { ChangePage(DecadeIndex + 1); return FReply::Handled(); })
            [SNew(STextBlock).Text(LOCTEXT("Next", ">"))
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 24)).ColorAndOpacity(Ink)]
        ]
    ];

    ChildSlot
    [
        SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(0.015f, 0.035f, 0.045f, 0.97f))
        .Padding(0)
        [
            SNew(SSafeZone).Padding(14).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
            [
                SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                .HAlign(HAlign_Center).VAlign(VAlign_Center)
                [
                    SNew(SBox).WidthOverride(1180).HeightOverride(800)
                    [
                        SNew(SBorder)
                        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                        .BorderBackgroundColor(Paper).Padding(26)
                        [
                            SNew(SVerticalBox)
                            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 18)
                            [
                                SNew(SHorizontalBox)
                                + SHorizontalBox::Slot().FillWidth(1)
                                [
                                    SNew(SVerticalBox)
                                    + SVerticalBox::Slot().AutoHeight()
                                    [SNew(STextBlock).Text(LOCTEXT("Eyebrow", "LORE COAST / OUR STORY TOGETHER"))
                                        .Font(FCoreStyle::GetDefaultFontStyle("Bold", 12)).ColorAndOpacity(Muted)]
                                    + SVerticalBox::Slot().AutoHeight().Padding(0, 5, 0, 4)
                                    [SNew(STextBlock).Text(LOCTEXT("AlbumTitle", "Crew Album"))
                                        .Font(FCoreStyle::GetDefaultFontStyle("Bold", 34)).ColorAndOpacity(Ink)]
                                    + SVerticalBox::Slot().AutoHeight()
                                    [SNew(STextBlock).Text_Lambda([this] { return SummaryText(); })
                                        .Font(FCoreStyle::GetDefaultFontStyle("Regular", 15)).ColorAndOpacity(Muted)]
                                ]
                                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                                [
                                    SNew(SBox).MinDesiredWidth(180).MinDesiredHeight(56)
                                    [
                                        SAssignNew(BackButton, SButton)
                                        .ButtonStyle(&PrimaryButtonStyle).IsFocusable(true)
                                        .HAlign(HAlign_Center).VAlign(VAlign_Center)
                                        .ToolTipText(LOCTEXT("BackTip", "Close the Crew Album and return to the coast (Escape)"))
                                        .OnClicked(this, &SCoastCrewAlbum::CloseAlbum)
                                        [SNew(STextBlock).Text(LOCTEXT("Back", "Back to the coast"))
                                            .Font(FCoreStyle::GetDefaultFontStyle("Bold", 16)).ColorAndOpacity(Paper)]
                                    ]
                                ]
                            ]
                            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 16)
                            [DecadeRow]
                            + SVerticalBox::Slot().FillHeight(1)
                            [
                                SNew(SHorizontalBox)
                                + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 18, 0)
                                [
                                    SNew(SVerticalBox)
                                    + SVerticalBox::Slot().AutoHeight().Padding(5, 0, 0, 8)
                                    [SNew(STextBlock)
                                        .Text_Lambda([this] { return FText::Format(LOCTEXT("Entries", "ENTRIES {0}-{1} / 100"), FText::AsNumber(DecadeIndex * 10 + 1), FText::AsNumber(DecadeIndex * 10 + 10)); })
                                        .Font(FCoreStyle::GetDefaultFontStyle("Bold", 12)).ColorAndOpacity(Muted)]
                                    + SVerticalBox::Slot().FillHeight(1).VAlign(VAlign_Top)
                                    [SAssignNew(CardGrid, SUniformGridPanel).SlotPadding(FMargin(5))]
                                ]
                                + SHorizontalBox::Slot().AutoWidth()
                                [SNew(SBox).WidthOverride(350)[BuildDetails()]]
                            ]
                            + SVerticalBox::Slot().AutoHeight().Padding(5, 14, 0, 0)
                            [
                                SNew(STextBlock)
                                .Text(FooterHint)
                                .Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).ColorAndOpacity(Muted)
                            ]
                        ]
                    ]
                ]
            ]
        ]
    ];
    RebuildPage();
}

TSharedRef<SWidget> SCoastCrewAlbum::BuildPortrait(int32 Number, float Size)
{
    using namespace CoastAlbumStyle;
    return SNew(SBox).WidthOverride(Size).HeightOverride(Size)
    [
        SNew(SOverlay)
        + SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Fill)
        [
            SNew(SImage)
            .Tag(Number == 0 ? FName(TEXT("AlbumDetailPortrait")) : NAME_None)
            .Image_Lambda([this, Number] { return FCoastCrewPortraits::Get().GetBrush(Number > 0 ? Number : SelectedNumber); })
            .ColorAndOpacity_Lambda([this, Number]
            {
                const ECoastAlbumEntryState State = StateFor(Number > 0 ? Number : SelectedNumber);
                return State == ECoastAlbumEntryState::Story ? FLinearColor(0.75f, 0.79f, 0.77f, 0.65f) : FLinearColor::White;
            })
        ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
        [
            SNew(STextBlock)
            .Visibility_Lambda([this, Number]
            {
                return FCoastCrewPortraits::Get().GetBrush(Number > 0 ? Number : SelectedNumber)
                    ? EVisibility::Collapsed : EVisibility::HitTestInvisible;
            })
            .Text_Lambda([this, Number] { return FText::AsNumber(Number > 0 ? Number : SelectedNumber); })
            .Font(FCoreStyle::GetDefaultFontStyle("Bold", Size > 150 ? 76 : 44)).ColorAndOpacity(Muted)
        ]
    ];
}

TSharedRef<SWidget> SCoastCrewAlbum::BuildCard(int32 Number)
{
    using namespace CoastAlbumStyle;
    TSharedPtr<SButton> Button;
    TSharedRef<SWidget> CardWidget = SNew(SBox).WidthOverride(140).HeightOverride(238)
    [
        SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor_Lambda([this, Number] { return Number == SelectedNumber ? Selection : Quiet; })
        .Padding(2)
        [
            SAssignNew(Button, SButton)
            .ButtonStyle(&CardButtonStyle).IsFocusable(true)
            .ContentPadding(FMargin(8, 5)).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
            .ToolTipText_Lambda([this, Number] { return FText::Format(LOCTEXT("PortraitTip", "{0}. {1}. Select to read this story."), NumberName(Number), StatusText(Number)); })
            .OnClicked_Lambda([this, Number]
            {
                SelectNumber(Number);
                return FReply::Handled().SetUserFocus(SharedThis(this), EFocusCause::SetDirectly);
            })
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1)
                    [SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%02d"), Number)))
                        .Font(FCoreStyle::GetDefaultFontStyle("Bold", 12)).ColorAndOpacity(Muted)]
                    + SHorizontalBox::Slot().AutoWidth()
                    [SNew(STextBlock).Text(LOCTEXT("CardBookmark", "BOOKMARK"))
                        .Visibility_Lambda([this, Number] { return Number == BookmarkedNumber ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
                        .Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)).ColorAndOpacity(Blue)]
                ]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 3, 0, 1)
                [BuildPortrait(Number, 115)]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Fill)
                [SNew(STextBlock).Text(NumberName(Number)).Justification(ETextJustify::Center).AutoWrapText(true)
                    .Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)).ColorAndOpacity(Ink)]
                + SVerticalBox::Slot().FillHeight(1).VAlign(VAlign_Bottom).HAlign(HAlign_Center).Padding(0, 4, 0, 3)
                [SNew(STextBlock).Text_Lambda([this, Number] { return StatusText(Number); })
                    .Justification(ETextJustify::Center).WrapTextAt(120)
                    .Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
                    .ColorAndOpacity_Lambda([this, Number] { return StatusColor(Number); })]
            ]
        ]
    ];
    CardButtons.Add(Button);
    return CardWidget;
}

TSharedRef<SWidget> SCoastCrewAlbum::BuildDetails()
{
    using namespace CoastAlbumStyle;
    return SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(Card).Padding(18)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()
            [SNew(STextBlock).Text_Lambda([this] { return RoleText(SelectedNumber); })
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 12)).ColorAndOpacity(Muted)]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 5, 0, 6)
            [SNew(STextBlock).Text_Lambda([this] { return NumberName(SelectedNumber); }).WrapTextAt(310)
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 28)).ColorAndOpacity(Ink)]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
            [SNew(STextBlock).Text_Lambda([this] { return StatusText(SelectedNumber); })
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
                .ColorAndOpacity_Lambda([this] { return StatusColor(SelectedNumber); })]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
            [SNew(STextBlock).Text_Lambda([this] { return StatusExplanation(SelectedNumber); })
                .WrapTextAt(310).Font(FCoreStyle::GetDefaultFontStyle("Regular", 15)).ColorAndOpacity(Muted)]
            + SVerticalBox::Slot().FillHeight(1)
            [
                SAssignNew(DetailScroll, SScrollBox)
                + SScrollBox::Slot().Padding(0, 0, 8, 8)
                [SNew(STextBlock)
                    .Text_Lambda([this]
                    {
                        const LoreCrewAlbum::FCrewAlbumEntry* Entry = LoreCrewAlbum::Find(SelectedNumber);
                        return Entry ? ContentText(Entry->Title) : FText::GetEmpty();
                    })
                    .WrapTextAt(293).Font(FCoreStyle::GetDefaultFontStyle("Bold", 20)).ColorAndOpacity(Ink)]
                + SScrollBox::Slot().HAlign(HAlign_Center).Padding(0, 0, 0, 8)
                [BuildPortrait(0, 172)]
                + SScrollBox::Slot().Padding(0, 0, 8, 12)
                [SNew(STextBlock)
                    .Text_Lambda([this]
                    {
                        const LoreCrewAlbum::FCrewAlbumEntry* Entry = LoreCrewAlbum::Find(SelectedNumber);
                        return Entry ? ContentText(Entry->Clue) : FText::GetEmpty();
                    })
                    .WrapTextAt(293).Font(FCoreStyle::GetDefaultFontStyle("Regular", 17)).ColorAndOpacity(Ink)]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)
            [
                SNew(SBox).MinDesiredHeight(56)
                [
                    SAssignNew(BookmarkButton, SButton)
                    .ButtonStyle(&PrimaryButtonStyle).IsFocusable(true)
                    .HAlign(HAlign_Center).VAlign(VAlign_Center)
                    .ToolTipText_Lambda([this] { return BookmarkLabel(); })
                    .OnClicked_Lambda([this] { ToggleBookmark(); return FReply::Handled(); })
                    [SNew(STextBlock).Text_Lambda([this] { return BookmarkLabel(); })
                        .Font(FCoreStyle::GetDefaultFontStyle("Bold", 16)).ColorAndOpacity(Paper)]
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
            [SNew(STextBlock)
                .Text_Lambda([this] { return BookmarkFeedback.IsEmpty() ? LOCTEXT("BookmarkHelp", "Keep one place in your album for next time.") : BookmarkFeedback; })
                .WrapTextAt(310).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).ColorAndOpacity(Muted)]
        ];
}

void SCoastCrewAlbum::SetCollectionState(bool bInHasShoreCrew, bool bInHasFive, bool bInHasSix,
    bool bInAtSevenTheatre, bool bInHasSeven, bool bInHasEight, bool bInHasNine, bool bInHasTen, bool bInHasTwelve, bool bInHasFifteen, bool bInHasEighteen, bool bInHasTwenty, bool bInHasTwentyOne, uint64 InLaterKept)
{
    bHasShoreCrew = bInHasShoreCrew;
    bHasFive = bInHasFive;
    bHasSix = bInHasSix;
    bAtSevenTheatre = bInAtSevenTheatre;
    bHasSeven = bInHasSeven;
    bHasEight = bInHasEight;
    bHasNine = bInHasNine;
    bHasTen = bInHasTen;
    bHasTwelve = bInHasTwelve;
    bHasFifteen = bInHasFifteen;
    bHasEighteen = bInHasEighteen;
    bHasTwenty = bInHasTwenty;
    bHasTwentyOne = bInHasTwentyOne;
    LaterKept = InLaterKept;
}

void SCoastCrewAlbum::SelectNumber(int32 Number)
{
    SelectedNumber = FMath::Clamp(Number, 1, 100);
    BookmarkFeedback = FText::GetEmpty();
    if (DetailScroll.IsValid()) DetailScroll->SetScrollOffset(0.0f);
    const int32 NewPage = (SelectedNumber - 1) / 10;
    if (NewPage != DecadeIndex)
    {
        DecadeIndex = NewPage;
        RebuildPage();
    }
    // A decade rebuild retires the old card widgets. Keep a live focus target;
    // within a page this also makes Enter apply to the newly selected entry.
    FSlateApplication::Get().SetKeyboardFocus(SharedThis(this), EFocusCause::SetDirectly);
}

void SCoastCrewAlbum::ChangePage(int32 NewPage)
{
    const int32 Clamped = FMath::Clamp(NewPage, 0, 9);
    if (Clamped != DecadeIndex)
    {
        const int32 WithinPage = (SelectedNumber - 1) % 10;
        DecadeIndex = Clamped;
        SelectedNumber = DecadeIndex * 10 + WithinPage + 1;
        BookmarkFeedback = FText::GetEmpty();
        if (DetailScroll.IsValid()) DetailScroll->SetScrollOffset(0.0f);
        RebuildPage();
    }
    FSlateApplication::Get().SetKeyboardFocus(SharedThis(this), EFocusCause::SetDirectly);
}

void SCoastCrewAlbum::RebuildPage()
{
    if (!CardGrid.IsValid()) return;
    CardGrid->ClearChildren();
    CardButtons.Reset();
    for (int32 Offset = 0; Offset < 10; ++Offset)
    {
        CardGrid->AddSlot(Offset % 5, Offset / 5)[BuildCard(DecadeIndex * 10 + Offset + 1)];
    }
    RebuildFocusOrder();
}

void SCoastCrewAlbum::RebuildFocusOrder()
{
    FocusOrder.Reset();
    FocusOrder.Add(BackButton);
    FocusOrder.Add(PreviousButton);
    for (const TSharedPtr<SButton>& Button : DecadeButtons) FocusOrder.Add(Button);
    FocusOrder.Add(NextButton);
    for (const TSharedPtr<SButton>& Button : CardButtons) FocusOrder.Add(Button);
    FocusOrder.Add(BookmarkButton);
}

void SCoastCrewAlbum::ToggleBookmark()
{
    const int32 NewBookmark = BookmarkedNumber == SelectedNumber ? 0 : SelectedNumber;
    if (FCoastAlbumBookmark::Write(NewBookmark))
    {
        BookmarkedNumber = NewBookmark;
        BookmarkFeedback = NewBookmark ? LOCTEXT("BookmarkSaved", "Bookmarked for your next visit.") : LOCTEXT("BookmarkRemoved", "Bookmark removed.");
    }
    else
    {
        BookmarkFeedback = LOCTEXT("BookmarkFailed", "Couldn't save this bookmark.");
    }
}

ECoastAlbumEntryState SCoastCrewAlbum::StateFor(int32 Number) const
{
    return CoastAlbumEntryState(Number, bHasShoreCrew, bHasFive, bHasSix, bAtSevenTheatre, bHasSeven, bHasEight, bHasNine, bHasTen, bHasTwelve, bHasFifteen, bHasEighteen, bHasTwenty, bHasTwentyOne, LaterKept);
}

FText SCoastCrewAlbum::NumberName(int32 Number) const
{
    const LoreCrewAlbum::FCrewAlbumEntry* Entry = LoreCrewAlbum::Find(Number);
    return Entry ? CoastAlbumStyle::ContentText(Entry->Name) : FText::AsNumber(Number);
}

FText SCoastCrewAlbum::RoleText(int32 Number) const
{
    const LoreCrewAlbum::FCrewAlbumEntry* Entry = LoreCrewAlbum::Find(Number);
    if (!Entry) return FText::GetEmpty();
    const bool bMain = FCStringAnsi::Strcmp(Entry->Role, "Main") == 0;
    return FText::Format(bMain ? LOCTEXT("MainRole", "NUMBER {0} / MAIN STORY") : LOCTEXT("SideRole", "NUMBER {0} / SIDE STORY"), FText::AsNumber(Number));
}

FText SCoastCrewAlbum::StatusText(int32 Number) const
{
    switch (StateFor(Number))
    {
    case ECoastAlbumEntryState::InCrew: return LOCTEXT("InCrew", "In your crew");
    case ECoastAlbumEntryState::AtTheFerry: return LOCTEXT("AtFerry", "At the ferry");
    case ECoastAlbumEntryState::AtTheCourtyard: return LOCTEXT("AtCourtyard","At the courtyard rollers");
    case ECoastAlbumEntryState::AtTheBench: return LOCTEXT("AtBench","At the listening bench");
    case ECoastAlbumEntryState::AtTheWindows: return LOCTEXT("AtWindows","At the duet windows");
    case ECoastAlbumEntryState::AtTheCrane: return LOCTEXT("AtCrane","At the loading bay");
    case ECoastAlbumEntryState::AtTheWorkbench: return LOCTEXT("AtWorkbench","At the quay workbench");
    case ECoastAlbumEntryState::AtTheLock: return LOCTEXT("AtLock","At the dry lock");
    case ECoastAlbumEntryState::AtTheGarden: return LOCTEXT("AtGarden","On the garden path");
    case ECoastAlbumEntryState::AtTheOverlook: return LOCTEXT("AtOverlook","At the garden overlook");
    case ECoastAlbumEntryState::AtTheNextPlace:
        return CoastChapters::AlbumPlace(Number).IsEmpty() ? LOCTEXT("AtNext","At the next place on your map") : CoastChapters::AlbumPlace(Number);
    case ECoastAlbumEntryState::AtTheTheatre: return LOCTEXT("AtTheatre","At the paper theatre");
    case ECoastAlbumEntryState::AtTheCabStand: return LOCTEXT("AtCabStand", "At the cab stand");
    case ECoastAlbumEntryState::Formation: return LOCTEXT("Formation", "Dock formation");
    default: return LOCTEXT("StoryAhead", "Story ahead");
    }
}

FText SCoastCrewAlbum::StatusExplanation(int32 Number) const
{
    if (CoastChapters::IsLater(Number) && StateFor(Number)==ECoastAlbumEntryState::AtTheNextPlace)
        return CoastChapters::AlbumMeet(Number);
    if (CoastChapters::IsLater(Number) && StateFor(Number)==ECoastAlbumEntryState::InCrew)
        return CoastChapters::AlbumKept(Number);
    if (StateFor(Number)==ECoastAlbumEntryState::AtTheOverlook)
        return LOCTEXT("MeetAtOverlook","Twenty-One waits on the garden overlook, where the old map ends at twenty marks. Split Twenty-One into Twenty and One and look one step beyond.");
    if (Number==21 && StateFor(Number)==ECoastAlbumEntryState::InCrew)
        return LOCTEXT("KeptSurvey","The shared map shows the inlet path and its bend, one step past the old map. Twenty-One can walk the measured route again.");
    if (StateFor(Number)==ECoastAlbumEntryState::AtTheGarden)
        return LOCTEXT("MeetAtGarden","Twenty waits on the garden sound path, between the wind leaves and the water rill. Split Twenty into two Tens and bring the two voices into step.");
    if (Number==20 && StateFor(Number)==ECoastAlbumEntryState::InCrew)
        return LOCTEXT("KeptTrail","The garden keeps its two voices as a listening trail, and the overlook gate is open. Twenty can walk it again: ten beats and ten more.");
    if (StateFor(Number)==ECoastAlbumEntryState::AtTheLock)
        return LOCTEXT("MeetAtLock","Eighteen waits at the dry lock between the market and the garden. Split Eighteen into two Nines, one for the winch on each bank, and lower both bridge leaves.");
    if (Number==18 && StateFor(Number)==ECoastAlbumEntryState::InCrew)
        return LOCTEXT("KeptBridge","The bridge opens both ways between the market and the garden. Eighteen can raise and lower it, and the bank path is always open.");
    if (StateFor(Number)==ECoastAlbumEntryState::AtTheWorkbench)
        return LOCTEXT("MeetAtWorkbench","Fifteen waits at the quay workbench. Split Fifteen into Ten and Five, fold the travel screen into its case and pack a saved phrase.");
    if (Number==15 && StateFor(Number)==ECoastAlbumEntryState::InCrew)
        return LOCTEXT("KeptExhibit","The portable harbor rides the quay cart: ten folded panels and the phrase you packed. The originals stay in their workshops.");
    if (StateFor(Number)==ECoastAlbumEntryState::AtTheCrane)
        return LOCTEXT("MeetAtCrane","Twelve waits beside a little hand-crane in the dry loading bay. Split Twelve into two Sixes, level the beam and carry both display crates across.");
    if (Number==12 && StateFor(Number)==ECoastAlbumEntryState::InCrew)
        return LOCTEXT("KeptCrates","Both display crates stand on their plinths as exhibit cases. The loading bay stays open for more balance experiments.");
    if (StateFor(Number)==ECoastAlbumEntryState::AtTheWindows)
        return LOCTEXT("MeetAtWindows","Ten has two listening windows across the quay. Split Ten into two Fives and keep a verse and its reply.");
    if (Number==10 && StateFor(Number)==ECoastAlbumEntryState::InCrew)
        return LOCTEXT("KeptDuet","Both verses wait on the window sills. Ten can play the duet again: five slots and five more.");
    if (StateFor(Number)==ECoastAlbumEntryState::AtTheBench)
        return LOCTEXT("MeetAtBench","Nine is at the listening bench beside the map room. Split Nine into Five and Four and keep a harbor phrase.");
    if (Number==9 && StateFor(Number)==ECoastAlbumEntryState::InCrew)
        return LOCTEXT("KeptPhrase","Your harbor phrase waits on the tray: four counted pulses and five slots. Nine can play it again.");
    if (StateFor(Number)==ECoastAlbumEntryState::AtTheCourtyard)
        return LOCTEXT("MeetAtCourtyard","Eight has two rollers in the sunny courtyard. Try two Fours and keep a shade.");
    if (Number==8 && StateFor(Number)==ECoastAlbumEntryState::InCrew)
        return LOCTEXT("KeptCanopy","Your canopy shades the small outdoor screen. You can visit Eight to practice again.");
    if (Number == 7 && StateFor(7) == ECoastAlbumEntryState::InCrew)
        return LOCTEXT("SevenKept","Seven helped you save a silhouette. You can show it again at the map-room theatre.");
    if (StateFor(Number) == ECoastAlbumEntryState::AtTheTheatre)
        return LOCTEXT("MeetAtRail","Meet Seven after lighting the harbor beacons. Keep a favorite shadow to welcome Seven into your crew.");
    if (StateFor(Number) == ECoastAlbumEntryState::InCrew)
        return LOCTEXT("CrewExplanation", "This friend has joined your crew.");
    if (StateFor(Number) == ECoastAlbumEntryState::Formation)
        return LOCTEXT("FormationExplanation", "A useful way to group your passengers at the dock.");
    if (Number == 4)
        return LOCTEXT("FourAhead", "Light the shore lamp first. Then try another way to fill the ferry.");
    if (Number == 5 && !bHasShoreCrew)
        return LOCTEXT("FiveAhead", "Light the shore lamp to help the first crew reach the ferry.");
    if (StateFor(Number) == ECoastAlbumEntryState::AtTheCabStand)
        return LOCTEXT("SixAtCab", "Find C, A and B at the shelters. Help Five and One pack the paper ferry into their cab.");
    if (StateFor(Number) == ECoastAlbumEntryState::AtTheFerry)
        return LOCTEXT("FerryExplanation", "The first part of your adventure begins at the shore lantern and ferry.");
    return LOCTEXT("FutureExplanation", "A story for another day. This place is not on your map yet.");
}

FText SCoastCrewAlbum::SummaryText() const
{
    int32 CrewCount = 0;
    for (int32 Number = 1; Number <= 100; ++Number)
        if (StateFor(Number) == ECoastAlbumEntryState::InCrew) ++CrewCount;
    return FText::Format(LOCTEXT("Summary", "{0} in your crew / 100 story entries. More adventures are waiting."), FText::AsNumber(CrewCount));
}

FText SCoastCrewAlbum::BookmarkLabel() const
{
    return BookmarkedNumber == SelectedNumber
        ? LOCTEXT("RemoveBookmark", "Remove bookmark")
        : FText::Format(LOCTEXT("BookmarkEntry", "Bookmark {0}"), NumberName(SelectedNumber));
}

FLinearColor SCoastCrewAlbum::StatusColor(int32 Number) const
{
    using namespace CoastAlbumStyle;
    switch (StateFor(Number))
    {
    case ECoastAlbumEntryState::InCrew: return Mint;
    case ECoastAlbumEntryState::AtTheFerry: return Blue;
    case ECoastAlbumEntryState::AtTheCabStand: case ECoastAlbumEntryState::AtTheTheatre:
    case ECoastAlbumEntryState::AtTheCourtyard: case ECoastAlbumEntryState::AtTheBench:
    case ECoastAlbumEntryState::AtTheWindows: case ECoastAlbumEntryState::AtTheCrane:
    case ECoastAlbumEntryState::AtTheWorkbench: case ECoastAlbumEntryState::AtTheLock:
    case ECoastAlbumEntryState::AtTheGarden: case ECoastAlbumEntryState::AtTheOverlook:
    case ECoastAlbumEntryState::AtTheNextPlace: return Blue;
    case ECoastAlbumEntryState::Formation: return Gold;
    default: return Muted;
    }
}

FReply SCoastCrewAlbum::CloseAlbum()
{
    Closed.ExecuteIfBound();
    return FReply::Handled();
}

FReply SCoastCrewAlbum::CycleFocus(bool bBackwards)
{
    int32 Current = bBackwards ? 0 : -1;
    for (int32 Index = 0; Index < FocusOrder.Num(); ++Index)
        if (FocusOrder[Index].IsValid() && FocusOrder[Index]->HasKeyboardFocus()) { Current = Index; break; }
    for (int32 Attempt = 0; Attempt < FocusOrder.Num(); ++Attempt)
    {
        Current = (Current + (bBackwards ? -1 : 1) + FocusOrder.Num()) % FocusOrder.Num();
        const TSharedPtr<SWidget>& Target = FocusOrder[Current];
        if (Target.IsValid() && Target->IsEnabled() && Target->GetVisibility().IsVisible())
            return FReply::Handled().SetUserFocus(Target.ToSharedRef(), EFocusCause::Navigation);
    }
    return FReply::Handled();
}

FReply SCoastCrewAlbum::OnKeyDown(const FGeometry&, const FKeyEvent& Event)
{
    const FKey Key = Event.GetKey();
    if (Key == EKeys::Escape || Key == EKeys::B || Key == EKeys::I || Key == EKeys::Gamepad_FaceButton_Right)
        return CloseAlbum();
    if (Key == EKeys::Tab) return CycleFocus(Event.IsShiftDown());
    if (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left) SelectNumber(SelectedNumber - 1);
    else if (Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right) SelectNumber(SelectedNumber + 1);
    else if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up) { if (SelectedNumber > 5) SelectNumber(SelectedNumber - 5); }
    else if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down) { if (SelectedNumber <= 95) SelectNumber(SelectedNumber + 5); }
    else if (Key == EKeys::PageUp) ChangePage(DecadeIndex - 1);
    else if (Key == EKeys::PageDown) ChangePage(DecadeIndex + 1);
    else if (Key == EKeys::Home) SelectNumber(1);
    else if (Key == EKeys::End) SelectNumber(100);
    else if (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom)
    {
        if (!Event.IsRepeat()) ToggleBookmark();
    }
    return FReply::Handled();
}

FReply SCoastCrewAlbum::OnKeyUp(const FGeometry&, const FKeyEvent&) { return FReply::Handled(); }
FReply SCoastCrewAlbum::OnMouseButtonDown(const FGeometry&, const FPointerEvent&) { return FReply::Handled().SetUserFocus(SharedThis(this), EFocusCause::Mouse); }
FReply SCoastCrewAlbum::OnMouseButtonUp(const FGeometry&, const FPointerEvent&) { return FReply::Handled(); }
FReply SCoastCrewAlbum::OnMouseMove(const FGeometry&, const FPointerEvent&) { return FReply::Handled(); }
FReply SCoastCrewAlbum::OnMouseWheel(const FGeometry&, const FPointerEvent&) { return FReply::Handled(); }
FReply SCoastCrewAlbum::OnTouchStarted(const FGeometry&, const FPointerEvent&) { return FReply::Handled().SetUserFocus(SharedThis(this), EFocusCause::Mouse); }
FReply SCoastCrewAlbum::OnTouchMoved(const FGeometry&, const FPointerEvent&) { return FReply::Handled(); }
FReply SCoastCrewAlbum::OnTouchEnded(const FGeometry&, const FPointerEvent&) { return FReply::Handled(); }

#undef LOCTEXT_NAMESPACE
