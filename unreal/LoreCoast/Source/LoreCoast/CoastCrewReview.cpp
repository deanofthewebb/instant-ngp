#include "CoastCrewReview.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT

#include "CoastCrewDock.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Layout/Children.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
using Step = FCoastCrewReview::EStep;

struct FExpected
{
    const TCHAR* Name;
    unsigned Layout, Aboard;
    bool Five;
};

constexpr FExpected Sequence[] = {
    {TEXT("02-five-empty-places"), 0, 0, false},
    {TEXT("03-split-three"), 1, 0, false},
    {TEXT("04-singleton-aboard"), 1, 16, false},
    {TEXT("05-reopened-singleton"), 1, 16, false},
    {TEXT("06-combine-two-twos"), 2, 16, false},
    {TEXT("07-board-four"), 2, 31, false},
    {TEXT("08-welcome-five"), 2, 31, true},
    {TEXT("09-reopened-five"), 2, 31, true}
};
static_assert(UE_ARRAY_COUNT(Sequence) == int(Step::Done));

bool SlotMatches(const FString& Name, const FCoastCrewPuzzle::FRecord& Expected)
{
    TArray<uint8> Bytes;
    return UGameplayStatics::LoadDataFromSlot(Bytes, Name, 0) && Bytes.Num() == int32(Expected.size()) &&
        FMemory::Memcmp(Bytes.GetData(), Expected.data(), Expected.size()) == 0;
}

bool HasVisibleText(const TSharedRef<SWidget>& Widget, const FString& Expected)
{
    if (!Widget->GetVisibility().IsVisible()) return false;
    if (Widget->GetType() == TEXT("STextBlock") && Widget->GetCachedGeometry().GetLocalSize().X > 0 &&
        StaticCastSharedRef<STextBlock>(Widget)->GetText().ToString() == Expected)
        return true;
    FChildren* Children = Widget->GetChildren();
    for (int32 I = 0; Children && I < Children->Num(); ++I)
        if (HasVisibleText(Children->GetChildAt(I), Expected)) return true;
    return false;
}
}

const TCHAR* FCoastCrewReview::Name() const { return Sequence[int(Step)].Name; }

bool FCoastCrewReview::NeedsNewWorld() const
{
    return !bReopened && (Step == EStep::RestoreOne || Step == EStep::RestoreFive);
}

bool FCoastCrewReview::CheckFresh(ACoastCrewDock& Actor, FString& Error)
{
    if (!Actor.Driver.IsValid()) return false;
    if (!Actor.SaveSlot.StartsWith(TEXT("LoreCoastCrewQA_")) || Actor.Crew.HasShoreCrew() ||
        Actor.bLoadedCrewSlot || UGameplayStatics::DoesSaveGameExist(Actor.SaveSlot, 0) ||
        !Actor.IsHidden() || Actor.CanAct(ACoastCrewDock::EAction::Dock))
    {
        Error = TEXT("A new, locked five-berth encounter and an unused QA save slot are required.");
        return false;
    }
    Dock = &Actor;
    Slot = Actor.SaveSlot;
    return true;
}

bool FCoastCrewReview::CheckUnlock(FString& Error) const
{
    if (!Dock.IsValid() || !Dock->Crew.HasShoreCrew()) return false;
    const FCoastCrewPuzzle::FRecord Earned{'L','C',1,1,0,0,0,0};
    if (Dock->IsHidden() || Dock->SaveSlot != Slot || Dock->Crew.Encode() != Earned || !SlotMatches(Slot, Earned))
    {
        Error = TEXT("Landing the final signal party did not persist the starting shore crew in the QA slot.");
        return false;
    }
    return true;
}

bool FCoastCrewReview::Stage(ACoastCrewDock& Actor, FString& Error)
{
    using Action = ACoastCrewDock::EAction;
    if (!Actor.Driver.IsValid()) return false;
    Dock = &Actor;
    const bool Restore = Step == EStep::RestoreOne || Step == EStep::RestoreFive;
    if (Actor.SaveSlot != Slot || Actor.bUnreadableSave || Actor.bWriteFailed || (Restore && !Actor.bLoadedCrewSlot))
    {
        Error = TEXT("The new dock failed to read or write its isolated QA crew slot.");
        return false;
    }
    if (!bIssued)
    {
        Action Command;
        switch (Step)
        {
        case EStep::Select: case EStep::RestoreOne: case EStep::RestoreFive: Command = Action::Dock; break;
        case EStep::Split: Command = Action::Split; break;
        case EStep::BoardOne: Command = Action::BoardC; break;
        case EStep::Mix: Command = Action::Mix; break;
        case EStep::BoardFour: Command = Action::BoardA; break;
        case EStep::Welcome: Command = Action::Welcome; break;
        default: return false;
        }
        if (!Actor.CanAct(Command)) return false;
        if (Step == EStep::BoardOne && !(Actor.CanAct(Action::BoardA) && Actor.CanAct(Action::BoardB)))
        {
            Error = TEXT("The two pairs were unavailable when the single passenger was chosen.");
            return false;
        }
        // The exact command used by both the actor's key bindings and its Slate buttons.
        Actor.Act(Command);
        bIssued = true;
    }
    if (!Actor.InDock() || Actor.Travel < 1.f) return false;
    if (Actor.IsHidden()) { Error = TEXT("The dock geometry is hidden."); return false; }
    const auto* Lens = Actor.FindComponentByClass<UCameraComponent>();
    const APlayerCameraManager* Camera = Actor.Driver->PlayerCameraManager;
    if (!Lens || !Camera || !Camera->GetCameraLocation().Equals(Lens->GetComponentLocation(), .5) ||
        !Camera->GetCameraRotation().Equals(Lens->GetComponentRotation(), .1)) return false;

    const FExpected& Want = Sequence[int(Step)];
    const FCoastCrewPuzzle::FRecord Record{'L','C',1,1,uint8(Want.Layout),uint8(Want.Aboard),uint8(Want.Five),uint8(Want.Five)};
    if (Actor.Crew.Encode() != Record || !SlotMatches(Slot, Record))
    {
        Error = TEXT("The live crew or the persisted bytes differ from the expected layout, passenger IDs or roster.");
        return false;
    }
    constexpr float WaitingX[][5] = {{45.5f,26.5f,-7.5f,-26.5f,-45.5f},
        {53,34,0,-19,-53}, {45.5f,26.5f,7.5f,-11.5f,-45.5f}};
    for (int32 Id = 0; Id < 5; ++Id)
    {
        const auto* Cell = Actor.Cells[Id].Get();
        const auto* Marker = Actor.Lamps[Id].Get();
        const FVector Target = (Want.Aboard & (1u << Id))
            ? FVector((2-Id)*32,2,12) : FVector(WaitingX[Want.Layout][Id],-18,9.5);
        if (!Cell->IsVisible() || !Cell->IsRegistered() || !Cell->GetStaticMesh() ||
            !Marker->IsVisible() || !Marker->IsRegistered() || !Marker->GetStaticMesh() ||
            !Cell->GetRelativeLocation().Equals(Target, .05) ||
            !Marker->GetRelativeLocation().Equals(FVector((2-Id)*32,2,1.25), .05))
        {
            Error = FString::Printf(TEXT("Passenger or berth marker %d was missing or misplaced."), Id);
            return false;
        }
    }
    for (int32 Id = 0; Id < 3; ++Id)
    {
        const auto* Numeral = Actor.Numerals[Id].Get();
        const int32 Count = Want.Five ? (Id == 0 ? 5 : 0) : FCoastCrewPuzzle::Count(Actor.Crew.Groups()[Id]);
        if (Numeral->IsVisible() != (Count > 0) ||
            (Count && Numeral->Text.ToString() != FText::AsNumber(Count).ToString()))
        {
            Error = TEXT("The displayed group numerals did not match the five persistent passengers.");
            return false;
        }
    }
    return true;
}

bool FCoastCrewReview::VisibleControls(const TSharedRef<SWidget>& Window) const
{
    if (!Dock.IsValid() || !Dock->Panel.IsValid()) return false;
    using Action = ACoastCrewDock::EAction;
    if (!HasVisibleText(Window, Dock->Objective().ToString()) ||
        !HasVisibleText(Window, Dock->Label(Action::Dock).ToString())) return false;
    for (Action Item : {Action::BoardA, Action::BoardB, Action::BoardC, Action::Split, Action::Mix,
                        Action::Welcome, Action::Restart})
        if (Dock->CanAct(Item) && !HasVisibleText(Window, Dock->Label(Item).ToString())) return false;
    return true;
}

FString FCoastCrewReview::Evidence() const
{
    const FExpected& Want = Sequence[int(Step)];
    return FString::Printf(TEXT("  Checked five physical IDs; aboard mask 0x%02x, roster %s, saved bytes matched%s.\n"),
        Want.Aboard, Want.Five ? TEXT("One/Two/Three/Five") : TEXT("One/Two/Three"),
        bReopened ? TEXT(" after a fresh world read") : TEXT(""));
}

void FCoastCrewReview::Next()
{
    Step = static_cast<EStep>(int(Step) + 1);
    bIssued = false;
    bReopened = false;
}
#endif
