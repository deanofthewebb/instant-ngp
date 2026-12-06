#include "CoastAlbumReview.h"

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT

#include "CoastAlbumBookmark.h"
#include "CoastCrewDock.h"
#include "CoastCrewPortraits.h"
#include "CoastGameMode.h"
#include "CoastNumberEncounter.h"
#include "CoastPlayerController.h"
#include "CoastRoleSession.h"
#include "SCoastCrewAlbum.h"
#include "Containers/Ticker.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "InputCoreTypes.h"
#include "Input/Events.h"
#include "UObject/Package.h"
#include "Kismet/GameplayStatics.h"
#include "Layout/Children.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Widgets/SViewport.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogCoastAlbumReview, Log, All);

namespace
{
struct FPage
{
    int32 Number, CrewCount;
    const TCHAR* Detail;
    const TCHAR* File;
};
constexpr FPage Pages[] = {
    {1, 0, TEXT("The first part of your adventure begins at the shore lantern and ferry."), TEXT("01-locked-one")},
    {3, 3, TEXT("This friend has joined your crew."), TEXT("02-shore-crew-three")},
    {5, 4, TEXT("This friend has joined your crew."), TEXT("03-reloaded-five")},
    {100, 4, TEXT("A story for another day. This place is not on your map yet."), TEXT("04-one-hundred-story")}
};

void ReadVisible(const TSharedRef<SWidget>& Widget, TSharedPtr<SWidget>& Detail, TArray<FString>& Text)
{
    if (!Widget->GetVisibility().IsVisible() || Widget->GetCachedGeometry().GetLocalSize().X <= 0.) return;
    if (Widget->GetTag() == FName(TEXT("AlbumDetailPortrait"))) Detail = Widget;
    if (Widget->GetType() == FName(TEXT("STextBlock")))
        Text.Add(StaticCastSharedRef<STextBlock>(Widget)->GetText().ToString());
    FChildren* Children = Widget->GetChildren();
    for (int32 I = 0; Children && I < Children->Num(); ++I)
        ReadVisible(Children->GetChildAt(I), Detail, Text);
}

bool SaveShot(const TSharedRef<SWidget>& Widget, const FString& File, bool bPortrait, FString& Log)
{
    TArray<FColor> Pixels;
    FIntVector Size(0, 0, 0);
    if (!FSlateApplication::Get().TakeScreenshot(Widget, Pixels, Size) ||
        Pixels.Num() != int64(Size.X) * Size.Y || Size.X < (bPortrait ? 120 : 640) ||
        Size.Y < (bPortrait ? 120 : 480)) return false;
    if (bPortrait)
    {
        // A white fallback tile can have a correctly sized widget and a loaded atlas.
        // Require the actual detail crop to contain colored artwork and spatial contrast.
        int32 Colored = 0, Lo = 765, Hi = 0;
        for (const FColor& P : Pixels)
        {
            const int32 Bright = int32(P.R) + P.G + P.B;
            Lo = FMath::Min(Lo, Bright);
            Hi = FMath::Max(Hi, Bright);
            if (FMath::Max3(P.R, P.G, P.B) - FMath::Min3(P.R, P.G, P.B) > 34) ++Colored;
        }
        if (Hi - Lo < 120 || Colored < Pixels.Num() / 200) return false;
    }
    for (FColor& P : Pixels) P.A = 255;
    TArray64<uint8> PNG;
    FImageUtils::PNGCompressImageArray(Size.X, Size.Y, TArrayView64<const FColor>(Pixels.GetData(), Pixels.Num()), PNG);
    if (!FFileHelper::SaveArrayToFile(PNG, *File, &IFileManager::Get(), FILEWRITE_NoReplaceExisting)) return false;
    Log += FString::Printf(TEXT("%s | %dx%d | RGB CRC %08x\n"), *FPaths::GetCleanFilename(File), Size.X, Size.Y,
        FCrc::MemCrc32(Pixels.GetData(), Pixels.Num() * sizeof(FColor)));
    return true;
}
}

struct FCoastAlbumReview
{
    TWeakObjectPtr<UWorld> World;
    FString Folder, Report, CrewSlot;
    int32 Phase = 0, Input = 0;
    double Deadline = FPlatformTime::Seconds() + 95., Opened = 0.;
    bool bReloading = false;
    FTransform PawnBefore, LensBefore;
    float FovBefore = 0.f;
    ECoastSibling LeadBefore = ECoastSibling::Explorer;

    bool Finish(bool bOK, const FString& Reason)
    {
        Report += Reason + LINE_TERMINATOR;
        bOK = FFileHelper::SaveStringToFile(Report, *(Folder / (bOK ? TEXT("COMPLETE.txt") : TEXT("FAILED.txt")))) && bOK;
        if (bOK) { UE_LOG(LogCoastAlbumReview, Display, TEXT("%s: %s"), *Reason, *Folder); }
        else { UE_LOG(LogCoastAlbumReview, Error, TEXT("%s: %s"), *Reason, *Folder); }
        FPlatformMisc::RequestExitWithStatus(false, bOK ? 0 : 1, TEXT("LoreCoastAlbumReview"));
        return false;
    }

    bool Page(int32 Index, ACoastPlayerController& PC, ACoastViewPawn& Pawn, ACoastRoleSession& Role)
    {
        const auto& Want = Pages[Index];
        if (Opened == 0.)
        {
            if (PC.GetViewTarget() != &Pawn || !PC.CanOpenCrewAlbum()) return true;
            PawnBefore = Pawn.GetActorTransform();
            LensBefore = Pawn.ViewTransform();
            FovBefore = Pawn.ViewFOV();
            LeadBefore = Role.ActiveRole();
            PC.OpenCrewAlbum();
            if (!PC.CrewAlbum || !UGameplayStatics::IsGamePaused(&PC)) return Finish(false, TEXT("Album failed to open and pause gameplay."));
            if (Index >= 2 && (PC.CrewAlbum->GetSelectedNumber() != 3 || PC.CrewAlbum->GetBookmarkedNumber() != 3))
                return Finish(false, TEXT("The current reader's saved bookmark did not survive reload."));
            if (Index == 3)
            {
                const FKeyEvent End(EKeys::End, FModifierKeysState(), 0, false, 0, 0);
                PC.CrewAlbum->OnKeyDown(PC.CrewAlbum->GetCachedGeometry(), End);
            }
            else PC.CrewAlbum->SelectNumber(Want.Number);
            if (Index == 1)
            {
                const FKeyEvent Bookmark(EKeys::Enter, FModifierKeysState(), 0, false, 0, 0);
                PC.CrewAlbum->OnKeyDown(PC.CrewAlbum->GetCachedGeometry(), Bookmark);
                if (FCoastAlbumBookmark::Read() != 3) return Finish(false, TEXT("The local review bookmark failed to save."));
            }
            Opened = FPlatformTime::Seconds();
            return true;
        }
        if (FPlatformTime::Seconds() - Opened < .8) return true;
        const auto Album = PC.CrewAlbum;
        if (!Album || !Album->HasKeyboardFocus() || !PC.IsMoveInputIgnored() || !PC.IsLookInputIgnored() ||
            Album->GetSelectedNumber() != Want.Number || Album->GetDecadeIndex() != (Want.Number-1)/10)
            return Finish(false, TEXT("Modal focus, selected decade or input suppression failed."));
        TArray<FString> Text;
        TSharedPtr<SWidget> Detail;
        ReadVisible(Album.ToSharedRef(), Detail, Text);
        const FString Summary = FString::Printf(TEXT("%d in your crew / 100 story entries. More adventures are waiting."), Want.CrewCount);
        if (!Detail || !Text.Contains(Summary) || !Text.Contains(FString(Want.Detail)))
            return Finish(false, TEXT("The visible native album did not present the expected count and selected state."));
        const auto* Brush = FCoastCrewPortraits::Get().GetBrush(Want.Number);
        auto* Texture = Brush ? Cast<UTexture2D>(Brush->GetResourceObject()) : nullptr;
#if WITH_EDITOR
        if (Texture && Texture->IsCompiling()) return true;
#endif
        if (!Texture || Texture->GetSizeX() != 1024 || Texture->GetSizeY() != 1024)
            return Finish(false, TEXT("The selected portrait has no live 1024px cooked atlas."));
        const FString Path = Folder / Want.File;
        if (!SaveShot(Detail.ToSharedRef(), Path + TEXT("-detail.png"), true, Report) ||
            !SaveShot(World->GetGameViewport()->GetGameViewportWidget().ToSharedRef(), Path + TEXT(".png"), false, Report))
            return Finish(false, TEXT("Unreadable detail portrait or viewport screenshot failed."));
        Report += Summary + TEXT(" ") + Want.Detail + LINE_TERMINATOR;
        // Escape takes the normal Slate dismiss delegate and restores the game input mode.
        const FKeyEvent Escape(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
        Album->OnKeyDown(Album->GetCachedGeometry(), Escape);
        if (PC.CrewAlbum || UGameplayStatics::IsGamePaused(&PC) || PC.IsMoveInputIgnored() || PC.IsLookInputIgnored() ||
            Role.ActiveRole() != LeadBefore || PC.GetViewTarget() != &Pawn ||
            !Pawn.GetActorTransform().Equals(PawnBefore, .01) || !Pawn.ViewTransform().Equals(LensBefore, .01) ||
            !FMath::IsNearlyEqual(Pawn.ViewFOV(), FovBefore, .01f))
            return Finish(false, TEXT("Closing the album did not restore the player, position, lens and input."));
        Report += TEXT("Escape returned to the same lead, player view target, transform and field of view. Movement and look resumed.\n");
        Opened = 0.;
        ++Phase;
        return true;
    }

    bool Tick()
    {
        if (FPlatformTime::Seconds() > Deadline) return Finish(false, FString::Printf(TEXT("Timed out at phase %d input %d."), Phase, Input));
        if (bReloading) return true;
        auto* W = World.Get();
        if (!W) return Finish(false, TEXT("Game world closed unexpectedly."));
        auto* PC = Cast<ACoastPlayerController>(W->GetFirstPlayerController());
        auto* Pawn = PC ? Cast<ACoastViewPawn>(PC->GetPawn()) : nullptr;
        TActorIterator<ACoastCrewDock> Dock(W);
        TActorIterator<ACoastRoleSession> Role(W);
        if (!Pawn || !W->GetGameViewport() || !W->GetGameViewport()->GetGameViewportWidget() ||
            !Dock || !Role || !Role->Driver.IsValid() || !Dock->Driver.IsValid()) return true;
        using Action = ACoastCrewDock::EAction;
        switch (Phase)
        {
        case 0:
            if (Dock->bLoadedCrewSlot || Dock->HasShoreCrew() || !Role->IsChoosing() || PC->CanOpenCrewAlbum() ||
                FCoastAlbumBookmark::Read() != 0 || !Dock->SaveSlot.Contains(TEXT("_AlbumQA_")))
                return Finish(false, TEXT("The run needs an isolated fresh story and a locked crew."));
            CrewSlot = Dock->SaveSlot;
            Role->Choose(ECoastSibling::Explorer);
            ++Phase;
            break;
        case 1:
            if (!Role->HasMetSibling()) { Role->Advance(); break; }
            if (PC->GetViewTarget() == Pawn) ++Phase;
            break;
        case 2: return Page(0, *PC, *Pawn, **Role);
        case 3:
        {
            if (!Pawn->IsAtSignal()) PC->ReturnToSignal();
            auto* Signal = PC->FindNearbyEncounter();
            if (!Signal || Signal->IsChangingShape()) break;
            switch (Input)
            {
            case 0: case 1: if (Signal->CanJoin()) { PC->Join(); ++Input; } break;
            case 2: if (Signal->CanReach()) { PC->UseSignal(); ++Input; } break;
            case 3: if (Signal->CanSplit()) { PC->Split(); ++Input; } break;
            case 4: case 6: if (Signal->CanPlace()) { PC->UseSignal(); ++Input; } break;
            case 5: if (Signal->CanSwitchGroup()) { PC->SwitchGroup(); ++Input; } break;
            default:
                if (Dock->HasShoreCrew() && !Pawn->IsFerryAnswerPlaying()) { ++Phase; Input = 0; }
                break;
            }
            break;
        }
        case 4: return Page(1, *PC, *Pawn, **Role);
        case 5:
        {
            constexpr Action Route[] = {Action::Dock, Action::BoardA, Action::BoardB, Action::Welcome, Action::Dock};
            if (Input < int32(UE_ARRAY_COUNT(Route)))
            {
                if (Dock->CanAct(Route[Input])) { Dock->Act(Route[Input]); ++Input; }
                break;
            }
            if (!Dock->HasFive() || PC->GetViewTarget() != Pawn || Dock->bWriteFailed) break;
            Role->Suspend();
            bReloading = true;
            ++Phase;
            UGameplayStatics::OpenLevel(W, FName(*W->GetOutermost()->GetName()));
            break;
        }
        case 6:
            if (!Dock->bLoadedCrewSlot || !Dock->HasFive() || Dock->SaveSlot != CrewSlot || !Role->HasMetSibling())
                return Finish(false, TEXT("Fresh world did not reload the earned Five and original lead."));
            return Page(2, *PC, *Pawn, **Role);
        case 7: return Page(3, *PC, *Pawn, **Role);
        case 8:
            if (!PC->HasPierView()) break;
            if (!SaveShot(W->GetGameViewport()->GetGameViewportWidget().ToSharedRef(), Folder / TEXT("05-return-to-pier.png"), false, Report))
                return Finish(false, TEXT("The returned gameplay viewport could not be read."));
            return Finish(true, TEXT("Four album pages, four detail crops and restored gameplay captured."));
        }
        return true;
    }
};

void LoreCoastAlbumReview::StartIfRequested(UWorld& World)
{
    if (!FParse::Param(FCommandLine::Get(), TEXT("LoreCoastAlbumReview")) || World.WorldType != EWorldType::Game) return;
    static TWeakPtr<FCoastAlbumReview> Current;
    if (auto Active = Current.Pin())
    {
        if (!Active->bReloading || Active->World.Get() == &World) { Active->Finish(false, TEXT("Unexpected world transition.")); return; }
        Active->World = &World;
        Active->bReloading = false;
        return;
    }
    auto Run = MakeShared<FCoastAlbumReview>();
    Run->World = &World;
    Run->Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("LoreCoastAlbumReviews") /
        FGuid::NewGuid().ToString(EGuidFormats::Digits));
    IFileManager::Get().MakeDirectory(*Run->Folder, true);
    if (!FApp::CanEverRender() || !FApp::GetGraphicsRHI().Contains(TEXT("Metal")) || !FSlateApplication::IsInitialized())
    { Run->Finish(false, TEXT("The album review requires standalone Mac Metal and Slate.")); return; }
    Run->Report = TEXT("Scripted native Mac gameplay and Slate album. English review. Public cast art.\n");
    UE_LOG(LogCoastAlbumReview, Display, TEXT("Writing album review to %s"), *Run->Folder);
    Current = Run;
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Run](float) { return Run->Tick(); }));
}

#endif
