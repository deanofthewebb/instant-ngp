#pragma once

#include "CoreMinimal.h"
#include "CoastAlbumProgress.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SCompoundWidget.h"

class SButton;
class SUniformGridPanel;
class SScrollBox;

/** Read-only story/crew album. Crew flags come from the existing dock save;
 * browsing and bookmarking never change encounter or recruitment progress.
 * The owning controller handles modal input mode, pause and focus restoration.
 */
class LORECOAST_API SCoastCrewAlbum : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SCoastCrewAlbum)
        : _HasShoreCrew(false), _HasFive(false), _HasSix(false), _AtSevenTheatre(false), _HasSeven(false), _HasEight(false), _HasNine(false), _HasTen(false), _HasTwelve(false), _HasFifteen(false), _HasEighteen(false), _HasTwenty(false), _HasTwentyOne(false), _LaterKept(0) {}
        SLATE_ARGUMENT(bool, HasShoreCrew)
        SLATE_ARGUMENT(bool, HasFive)
        SLATE_ARGUMENT(bool, HasSix)
        SLATE_ARGUMENT(bool, AtSevenTheatre)
        SLATE_ARGUMENT(bool, HasSeven)
        SLATE_ARGUMENT(bool, HasEight)
        SLATE_ARGUMENT(bool, HasNine)
        SLATE_ARGUMENT(bool, HasTen)
        SLATE_ARGUMENT(bool, HasTwelve)
        SLATE_ARGUMENT(bool, HasFifteen)
        SLATE_ARGUMENT(bool, HasEighteen)
        SLATE_ARGUMENT(bool, HasTwenty)
        SLATE_ARGUMENT(bool, HasTwentyOne)
        SLATE_ARGUMENT(uint64, LaterKept)
        SLATE_EVENT(FSimpleDelegate, OnClosed)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    void SetCollectionState(bool bInHasShoreCrew, bool bInHasFive, bool bInHasSix = false,
        bool bInAtSevenTheatre = false, bool bInHasSeven = false, bool bInHasEight = false, bool bInHasNine = false, bool bInHasTen = false, bool bInHasTwelve = false, bool bInHasFifteen = false, bool bInHasEighteen = false, bool bInHasTwenty = false, bool bInHasTwentyOne = false, uint64 InLaterKept = 0);
    void SelectNumber(int32 Number);
    int32 GetSelectedNumber() const { return SelectedNumber; }
    int32 GetDecadeIndex() const { return DecadeIndex; }
    int32 GetBookmarkedNumber() const { return BookmarkedNumber; }

    virtual bool SupportsKeyboardFocus() const override { return true; }
    virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
    virtual FReply OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override;
    virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnTouchStarted(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnTouchMoved(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnTouchEnded(const FGeometry& Geometry, const FPointerEvent& Event) override;

private:
    TSharedRef<SWidget> BuildCard(int32 Number);
    TSharedRef<SWidget> BuildPortrait(int32 Number, float Size);
    TSharedRef<SWidget> BuildDetails();
    void RebuildPage();
    void RebuildFocusOrder();
    void ChangePage(int32 NewPage);
    void ToggleBookmark();
    FReply CloseAlbum();
    FReply CycleFocus(bool bBackwards);
    ECoastAlbumEntryState StateFor(int32 Number) const;
    FText NumberName(int32 Number) const;
    FText RoleText(int32 Number) const;
    FText StatusText(int32 Number) const;
    FText StatusExplanation(int32 Number) const;
    FText SummaryText() const;
    FText BookmarkLabel() const;
    FLinearColor StatusColor(int32 Number) const;

    bool bHasShoreCrew = false;
    bool bHasFive = false;
    bool bHasSix = false;
    bool bAtSevenTheatre = false;
    bool bHasSeven = false;
    bool bHasEight = false;
    bool bHasNine = false;
    bool bHasTen = false;
    bool bHasTwelve = false;
    bool bHasFifteen = false;
    bool bHasEighteen = false;
    bool bHasTwenty = false;
    bool bHasTwentyOne = false;
    uint64 LaterKept = 0;
    int32 SelectedNumber = 1;
    int32 DecadeIndex = 0;
    int32 BookmarkedNumber = 0;
    FText BookmarkFeedback;
    FSimpleDelegate Closed;
    FButtonStyle QuietButtonStyle;
    FButtonStyle CardButtonStyle;
    FButtonStyle PrimaryButtonStyle;
    TSharedPtr<SUniformGridPanel> CardGrid;
    TSharedPtr<SScrollBox> DetailScroll;
    TSharedPtr<SButton> BackButton;
    TSharedPtr<SButton> PreviousButton;
    TSharedPtr<SButton> NextButton;
    TSharedPtr<SButton> BookmarkButton;
    TArray<TSharedPtr<SButton>> DecadeButtons;
    TArray<TSharedPtr<SButton>> CardButtons;
    TArray<TSharedPtr<SWidget>> FocusOrder;
};
