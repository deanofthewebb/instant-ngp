#include "CoastChapters.h"
#include "CoastEighteenLock.h"
#include "CoastFifteenHarbor.h"
#include "CoastMapRoom.h"
#include "CoastNineBench.h"
#include "CoastPlayRecording.h"
#include "CoastTenWindows.h"
#include "CoastTwelveCrane.h"
#include "CoastTwentyGarden.h"
#include "CoastTwentyOneOverlook.h"
#include "CoastChapterIncludes.inl"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Containers/Ticker.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
struct FChapter
{
    int32 Number;
    bool (*Enter)(ACoastMapRoom&);
    bool (*Saved)();
    void (*Seed)();
    const TCHAR* ReviewFlag;
    // Later chapters only: the map-room button and the album's three lines.
    const TCHAR* Button;
    const TCHAR* Place;
    const TCHAR* Meet;
    const TCHAR* Kept;
};

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#define COAST_SEED(Class) &Class::SeedComplete
#else
#define COAST_SEED(Class) nullptr
#endif
#define COAST_EARLY(Number,Class,Saved,Flag) {Number,&Class::Enter,&Class::Saved,COAST_SEED(Class),TEXT(Flag),nullptr,nullptr,nullptr,nullptr},
#define COAST_CHAPTER(Number,Class,Saved,Flag,Button,Place,Meet,Kept) \
    {Number,&Class::Enter,&Class::Saved,COAST_SEED(Class),TEXT(Flag),TEXT(Button),TEXT(Place),TEXT(Meet),TEXT(Kept)},

// Story order. The early chapters keep their own map-room buttons and album text.
const FChapter Chapters[]={
    COAST_EARLY(9,ACoastNineBench,HasSavedPhrase,"LoreCoastNineReview")
    COAST_EARLY(10,ACoastTenWindows,HasSavedDuet,"LoreCoastTenReview")
    COAST_EARLY(12,ACoastTwelveCrane,HasSavedCrates,"LoreCoastTwelveReview")
    COAST_EARLY(15,ACoastFifteenHarbor,HasSavedExhibit,"LoreCoastFifteenReview")
    COAST_EARLY(18,ACoastEighteenLock,HasSavedBridge,"LoreCoastEighteenReview")
    COAST_EARLY(20,ACoastTwentyGarden,HasSavedTrail,"LoreCoastTwentyReview")
    COAST_EARLY(21,ACoastTwentyOneOverlook,HasSavedSurvey,"LoreCoastTwentyOneReview")
#include "CoastChapterTable.inl"
};
constexpr int32 ChapterCount=UE_ARRAY_COUNT(Chapters);

int32 IndexOf(int32 Number)
{
    for (int32 I=0;I<ChapterCount;++I) if (Chapters[I].Number==Number) return I;
    return INDEX_NONE;
}

// The map room asks for every button on every frame; the saves are read at most twice a second.
struct FRemembered {double At=-1.;bool bValue=false;};
FRemembered Remembered[ChapterCount];

bool SavedCached(int32 Index)
{
    const double Now=FPlatformTime::Seconds();
    FRemembered& R=Remembered[Index];
    if (R.At<0. || Now-R.At>.5) {R.bValue=Chapters[Index].Saved();R.At=Now;}
    return R.bValue;
}
FText Line(const TCHAR* Text) { return Text ? FText::FromString(Text) : FText::GetEmpty(); }
}

bool CoastChapters::Complete(int32 Number)
{
    const int32 I=IndexOf(Number);
    return I!=INDEX_NONE && Chapters[I].Saved();
}

bool CoastChapters::Unlocked(int32 Number)
{
    const int32 I=IndexOf(Number);
    return I>0 && Chapters[I-1].Saved();
}

bool CoastChapters::CompleteCached(int32 Number)
{
    const int32 I=IndexOf(Number);
    return I!=INDEX_NONE && SavedCached(I);
}

bool CoastChapters::UnlockedCached(int32 Number)
{
    const int32 I=IndexOf(Number);
    return I>0 && SavedCached(I-1);
}

int32 CoastChapters::LaterCount()
{
    int32 Count=0;
    for (const FChapter& C:Chapters) Count+=C.Button!=nullptr;
    return Count;
}

int32 CoastChapters::LaterNumber(int32 Index)
{
    for (const FChapter& C:Chapters) if (C.Button && Index--==0) return C.Number;
    return 0;
}

bool CoastChapters::IsLater(int32 Number)
{
    const int32 I=IndexOf(Number);
    return I!=INDEX_NONE && Chapters[I].Button;
}

FText CoastChapters::ButtonLabel(int32 Number) { const int32 I=IndexOf(Number);return I==INDEX_NONE ? FText::GetEmpty() : Line(Chapters[I].Button); }
FText CoastChapters::AlbumPlace(int32 Number) { const int32 I=IndexOf(Number);return I==INDEX_NONE ? FText::GetEmpty() : Line(Chapters[I].Place); }
FText CoastChapters::AlbumMeet(int32 Number) { const int32 I=IndexOf(Number);return I==INDEX_NONE ? FText::GetEmpty() : Line(Chapters[I].Meet); }
FText CoastChapters::AlbumKept(int32 Number) { const int32 I=IndexOf(Number);return I==INDEX_NONE ? FText::GetEmpty() : Line(Chapters[I].Kept); }

bool CoastChapters::Visit(int32 Number,ACoastMapRoom& Room)
{
    const int32 I=IndexOf(Number);
    return I!=INDEX_NONE && Chapters[I].Enter(Room);
}

uint64 CoastChapters::LaterKept()
{
    uint64 Bits=0;
    for (const FChapter& C:Chapters) if (C.Button && C.Number<64 && C.Saved()) Bits|=uint64(1)<<C.Number;
    return Bits;
}

int32 CoastChapters::NextOpenCached()
{
    for (int32 I=1;I<ChapterCount;++I)
        if (Chapters[I].Button && !SavedCached(I)) return SavedCached(I-1) ? Chapters[I].Number : 0;
    return 0;
}

bool CoastChapters::StoryCompleteCached()
{
    return SavedCached(ChapterCount-1);
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
bool CoastChapters::WantsNextReview(int32 Number)
{
    const int32 I=IndexOf(Number);
    return I!=INDEX_NONE && I+1<ChapterCount && FParse::Param(FCommandLine::Get(),Chapters[I+1].ReviewFlag);
}

bool CoastChapters::EnterNext(int32 Number,ACoastMapRoom& Room)
{
    const int32 I=IndexOf(Number);
    return I!=INDEX_NONE && I+1<ChapterCount && Chapters[I+1].Enter(Room);
}

bool CoastChapters::StartReviewAt(UWorld& World)
{
    int32 Places=0;
    if (FParse::Value(FCommandLine::Get(),TEXT("LoreCoastMapRoomAt="),Places))
    {
        ACoastMapRoom::SeedComplete();
        for (const FChapter& C:Chapters) if (Places==0 || C.Number<Places) C.Seed();
        ACoastMapRoom* Room=ACoastMapRoom::OpenForChapterReview(World);
        if (!Room)
        {
            UE_LOG(LogTemp,Error,TEXT("Map room places review failed: the room did not open"));
            LoreCoastPlayRecording::FinishPublicFilm(false);
            return true;
        }
        LoreCoastPlayRecording::ScriptedAction(TEXT("the map room with its next place"));
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
            [Weak=TWeakObjectPtr<ACoastMapRoom>(Room),Viewer=TWeakObjectPtr<APlayerController>(World.GetFirstPlayerController()),
                Age=0.f,bShown=false,Places](float Dt) mutable
            {
                Age+=Dt;
                if (!Weak.IsValid() || !Viewer.IsValid() || Viewer->GetViewTarget()!=Weak.Get())
                {
                    UE_LOG(LogTemp,Error,TEXT("Map room places review failed: the room was left"));
                    LoreCoastPlayRecording::FinishPublicFilm(false);
                    return false;
                }
                if (!bShown && Age>6.f)
                {
                    Weak->TogglePlaces();bShown=true;
                    LoreCoastPlayRecording::ScriptedAction(TEXT("show the opened places"));
                }
                // A public film shorter than fifteen seconds counts as failed.
                if (Age<16.f) return true;
                UE_LOG(LogTemp,Display,TEXT("Map room places review completed before=%d next=%d story=%d"),
                    Places,NextOpenCached(),int32(StoryCompleteCached()));
                LoreCoastPlayRecording::FinishPublicFilm(true);
                return false;
            }));
        return true;
    }
    int32 Number=0;
    if (!FParse::Value(FCommandLine::Get(),TEXT("LoreCoastChapter="),Number)) return false;
    const int32 Index=IndexOf(Number);
    bool bEntered=false;
    if (Index!=INDEX_NONE)
    {
        // Every earlier chapter is played to its end through its own rules and saved, in story order.
        ACoastMapRoom::SeedComplete();
        for (int32 I=0;I<Index;++I) Chapters[I].Seed();
        if (ACoastMapRoom* Room=ACoastMapRoom::OpenForChapterReview(World)) bEntered=Chapters[Index].Enter(*Room);
    }
    UE_LOG(LogTemp,Display,TEXT("Chapter review start number=%d known=%d entered=%d"),Number,int32(Index!=INDEX_NONE),int32(bEntered));
    if (!bEntered) LoreCoastPlayRecording::FinishPublicFilm(false);
    return true;
}
#endif
