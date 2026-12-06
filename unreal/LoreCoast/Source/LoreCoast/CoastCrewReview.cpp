#include "CoastCrewReview.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT

#include "CoastCrewDock.h"
#include "CoastFerryBench.h"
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
    {TEXT("02a-two-boards"), 0, 3, false},
    {TEXT("02a1-three-mid-pivot"), 0, 31, false},
    {TEXT("02b-three-joins-two"), 0, 31, false},
    {TEXT("02c-direct-welcome"), 0, 31, true},
    {TEXT("02d-friends-replay"), 0, 0, false},
    {TEXT("02e-three-boards-first"), 0, 28, false},
    {TEXT("02e1-two-joins-three"), 0, 31, false},
    {TEXT("02e2-reopened-three-two"), 0, 31, false},
    {TEXT("02f-return-to-the-pier"), 0, 0, false},
    {TEXT("03-split-three"), 1, 0, false},
    {TEXT("04-singleton-aboard"), 1, 16, false},
    {TEXT("05-reopened-singleton"), 1, 16, false},
    {TEXT("06-combine-two-twos"), 2, 16, false},
    {TEXT("07-board-four"), 2, 31, false},
    {TEXT("08-welcome-five"), 2, 31, true},
    {TEXT("09-reopened-five"), 2, 31, true}
};
static_assert(UE_ARRAY_COUNT(Sequence) == int(Step::OpenWorkshop));
constexpr const TCHAR* QuayShots[]={TEXT("10-five-at-workbench"),TEXT("11-paper-two-three-kept"),
    TEXT("12-sound-two-two-one-kept"),TEXT("13-move-one-before-two"),TEXT("14-play-kept-postcard"),
    TEXT("15-reopened-both-keepsakes")};
static_assert(UE_ARRAY_COUNT(QuayShots)==int(Step::Done)-int(Step::OpenWorkshop));

template<class Record>
bool SlotMatches(const FString& Name, const Record& Expected)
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

const TCHAR* FCoastCrewReview::Name() const
{
    return Step<EStep::OpenWorkshop ? Sequence[int(Step)].Name :
        QuayShots[int(Step)-int(EStep::OpenWorkshop)];
}

bool FCoastCrewReview::NeedsNewWorld() const
{
    return !bReopened && (Step == EStep::RestoreReverse || Step == EStep::RestoreOne || Step == EStep::RestoreFive || Step == EStep::RestoreWorkshop);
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
    const FCoastCrewPuzzle::FRecord Earned{'L','C',2,1,0,0,0,0};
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
    if (Step>=EStep::OpenWorkshop) return StageWorkshop(Actor,Error);
    const bool Restore = Step == EStep::RestoreReverse || Step == EStep::RestoreOne || Step == EStep::RestoreFive;
    if (Actor.SaveSlot != Slot || Actor.bUnreadableSave || Actor.bWriteFailed || (Restore && !Actor.bLoadedCrewSlot))
    {
        Error = TEXT("The new dock failed to read or write its isolated QA crew slot.");
        return false;
    }
    if (Step == EStep::DirectBoth) bIssued = true; // Continue the real move after the mid-pivot still.
    if (!bIssued)
    {
        Action Command;
        switch (Step)
        {
        case EStep::Select: case EStep::RestoreReverse: case EStep::RestoreOne: case EStep::RestoreFive: Command = Action::Dock; break;
        case EStep::DirectTwo: case EStep::ReverseBoth: Command = Action::BoardA; break;
        case EStep::MidPivot: case EStep::ThreeFirst: Command = Action::BoardB; break;
        case EStep::DirectWelcome: Command = Action::Welcome; break;
        case EStep::DirectRestart: case EStep::ResetForSplit: Command = Action::Restart; break;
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
        if (Step == EStep::MidPivot)
        {
            // Advance the ordinary movement once to half a transit. Freeze only
            // this isolated review actor while the real viewport presents it.
            Actor.Tick(.46f);
            Actor.SetActorTickEnabled(false);
        }
        bIssued = true;
    }
    if (!Actor.InDock() || (Step != EStep::MidPivot && Actor.Travel < 1.f)) return false;
    if (Actor.IsHidden()) { Error = TEXT("The dock geometry is hidden."); return false; }
    const auto* Lens = Actor.FindComponentByClass<UCameraComponent>();
    const APlayerCameraManager* Camera = Actor.Driver->PlayerCameraManager;
    if (!Lens || !Camera || !Camera->GetCameraLocation().Equals(Lens->GetComponentLocation(), .5) ||
        !Camera->GetCameraRotation().Equals(Lens->GetComponentRotation(), .1)) return false;

    const FExpected& Want = Sequence[int(Step)];
    uint8 OrderCode = 0;
    if (Step == EStep::ThreeFirst || Step == EStep::ReverseBoth || Step == EStep::RestoreReverse ||
        Step == EStep::Mix || Step == EStep::BoardFour || Step == EStep::Welcome || Step == EStep::RestoreFive) OrderCode = 2;
    if (Step == EStep::BoardOne || Step == EStep::RestoreOne) OrderCode = 4;
    const FCoastCrewPuzzle::FRecord Record{'L','C',2,1,uint8(Want.Layout),uint8(Want.Aboard),
        uint8(Step >= EStep::DirectWelcome),uint8(2*OrderCode+Want.Five)};
    if (Actor.Crew.Encode() != Record || !SlotMatches(Slot, Record))
    {
        Error = TEXT("The live crew or the persisted bytes differ from the expected layout, passenger IDs or roster.");
        return false;
    }
    if (Actor.FiveFeatures->IsVisible() != Want.Five || Actor.FiveGlove->IsVisible() != Want.Five || (Want.Five &&
        (!Actor.ShowingFive() || !Actor.FiveFeatures->IsRegistered() ||
         !Actor.FiveGlove->IsRegistered() || !Actor.FiveGlove->GetStaticMesh() ||
         Actor.FiveFeatures->GetNumMaterials() != 7 || Actor.FiveGlove->GetNumMaterials() != 2)))
    {
        Error = TEXT("Five's face, limbs or separate two-material star glove was unavailable at the welcome.");
        return false;
    }
    if (Step == EStep::Welcome)
    {
        if (Actor.FiveGreetingAge >= 0.f && Actor.FiveGreetingAge < .42f) return false;
        const FVector Cuff(78.,26.,350.);
        const FTransform Hand = Actor.FiveGlove->GetRelativeTransform();
        if (Actor.FiveGreetingAge < 0.f || Hand.GetRotation().GetAngle() < FMath::DegreesToRadians(9.) ||
            !Hand.TransformPosition(Cuff).Equals(Cuff,.02))
        {
            Error = TEXT("The offered glove did not rotate about its authored wrist.");
            return false;
        }
        // The manual greeting keeps running. Only this isolated still review waits here for Slate.
        Actor.SetActorTickEnabled(false);
    }
    if (Step == EStep::RestoreFive && (Actor.FiveGreetingAge >= 0.f ||
        !Actor.FiveGlove->GetRelativeTransform().Equals(FTransform::Identity)))
    {
        Error = TEXT("A restored dock must keep Five's original resting glove pose.");
        return false;
    }
    if (Step == EStep::MidPivot)
    {
        const FVector Segment = Actor.Cells[4]->GetRelativeLocation()-Actor.Cells[3]->GetRelativeLocation();
        const FQuat Upright=Actor.GetActorQuat()*Actor.FiveFacing.Quaternion();
        if (!FMath::IsNearlyEqual(Actor.Travel,.5f,.005f) || Actor.PivotParty != 28 ||
            Segment.X < 12. || Segment.Z < 12. || !FMath::IsNearlyEqual(Segment.Size(),19.,.16) ||
            !Actor.PassengerDetails[4]->GetComponentQuat().Equals(Upright,.001f))
        { Error=TEXT("The captured moving party must have physical cells on a diagonal and an upright crowned face."); return false; }
        return true;
    }
    if (!Actor.CheckPassengers(Error)) return false;
    const FVector Waiting[][5] = {
        {{80,15,19.475},{80,15,38.475},{-80,15,19.475},{-80,15,38.475},{-80,15,57.475}},
        {{80,15,19.475},{80,15,38.475},{-26,15,19.475},{-26,15,38.475},{-80,15,18.525}},
        {{45.5,-18,9.5},{26.5,-18,9.5},{7.5,-18,9.5},{-11.5,-18,9.5},{-80,15,18.525}},
    };
    for (int32 Id = 0; Id < 5; ++Id)
    {
        const auto* Cell = Actor.Cells[Id].Get();
        const auto Seat=CoastFerryBench::ForId(Actor.Crew,Id);
        const auto* Marker = Actor.Lamps[Seat.Place].Get();
        const FVector TickTarget=Want.Five ? FVector((2-Seat.Place)*32,2,1.25) : FVector(Seat.X,Seat.Y-11.15,5.66);
        const FVector Target = Want.Five ? FVector(0,2,21.025 + 19.0 * Id) :
            (Want.Aboard & (1u << Id)) ? FVector(Seat.X,Seat.Y,CoastFerryBench::SeatHeight) : Waiting[Want.Layout][Id];
        if (!Cell->IsVisible() || !Cell->IsRegistered() || !Cell->GetStaticMesh() ||
            !Marker->IsVisible() || !Marker->IsRegistered() || !Marker->GetStaticMesh() ||
            (Want.Five && (Cell->GetStaticMesh() != Actor.FiveCellMesh.Get() || Cell->GetNumMaterials() != 1 ||
             !Cell->GetRelativeScale3D().Equals(FVector(.2375), .0001))) ||
            !Cell->GetRelativeLocation().Equals(Target, .05) ||
            !Marker->GetRelativeLocation().Equals(TickTarget,.05))
        {
            Error = FString::Printf(TEXT("Passenger or berth marker %d was missing or misplaced."), Id);
            return false;
        }
    }
    for (int32 Id = 0; Id < 3; ++Id)
    {
        const auto* Numeral = Actor.Numerals[Id].Get();
        const int32 PartySize = FCoastCrewPuzzle::Count(Actor.Crew.Groups()[Id]);
        const int32 Count = !Want.Five && PartySize == 4 ? 4 : 0;
        if (Numeral->IsVisible() != (Count > 0) ||
            (Count && Numeral->Text.ToString() != FText::AsNumber(Count).ToString()))
        {
            Error = TEXT("The displayed group numerals did not match the five persistent passengers.");
            return false;
        }
    }
    if (Want.Five)
    {
        int32 W = 0, H = 0;
        Actor.Driver->GetViewportSize(W, H);
        if (!W || !H) return false;
        // Studio bounds in berth-local centimetres: highest numeral, sole and palm extremity.
        for (const FVector& Local : {FVector(0, 2, 119.9), FVector(0, 2, 2.5), FVector(-36.2, -7, 100)})
        {
            FVector2D P;
            if (!Actor.Driver->ProjectWorldLocationToScreen(Actor.GetActorTransform().TransformPosition(Local), P, true) ||
                P.X < .03*W || P.X > .97*W || P.Y < .03*H || P.Y > .84*H)
            {
                Error = TEXT("The greeting's numberling, sole or open palm fell outside the framed dock view.");
                return false;
            }
        }
    }
    return true;
}

bool FCoastCrewReview::StageWorkshop(ACoastCrewDock& Actor, FString& Error)
{
    using Action = ACoastCrewDock::EAction;
    using Key = ACoastCrewDock::EQuayAction;
    using Maker = FCoastQuayScore::EMaker;
    const bool Restoring=Step==EStep::RestoreWorkshop;
    const FCoastCrewPuzzle::FRecord Earned{'L','C',2,1,2,31,1,5};
    if (Actor.SaveSlot!=Slot || Actor.Crew.Encode()!=Earned || !SlotMatches(Slot,Earned) ||
        Actor.bQuayReadOnly || Actor.bQuayWriteFailed || !Actor.bLoadedCrewSlot)
    {
        Error=TEXT("The workshop lost the earned Five or its isolated save.");
        return false;
    }
    if ((Step==EStep::OpenWorkshop || Restoring) && !bIssued)
    {
        // Open the new activity from the earned dock. On reload it is already
        // the saved activity; just re-enter the dock camera through its real input.
        const Action Command=Restoring ? Action::Dock : Action::Workshop;
        if (!Actor.CanAct(Command)) return false;
        Actor.Act(Command);
        bIssued=true;
    }
    if (!Actor.InDock() || !Actor.IsQuayWorkshopOpen() || Actor.IsQuayChanging()) return false;
    const auto* Camera=Actor.Driver->PlayerCameraManager.Get();
    const auto* Lens=Actor.FindComponentByClass<UCameraComponent>();
    if (!Camera || !Lens || !Camera->GetCameraLocation().Equals(Lens->GetComponentLocation(),.5) ||
        !Camera->GetCameraRotation().Equals(Lens->GetComponentRotation(),.1)) return false;

    if (Step==EStep::Sound && PlayedPaperPulse<0)
    {
        if (!Actor.QuayPaper) { Error=TEXT("The paper ferry is missing."); return false; }
        if (!bIssued)
        {
            if (!Actor.CanUseQuay(Key::Replay)) return false;
            PaperAtRest=Actor.QuayPaper->GetRelativeLocation();
            if (!Actor.PaperProjection.HasIntersection() || !Actor.PaperProjection.HasTwoLitWindows())
            {
                Error=TEXT("The waiting paper ferry did not project two light-transmitting windows onto the screen.");
                return false;
            }
            ShadowAtRest=Actor.PaperProjection.CenterOnScreen();
            Actor.UseQuay(Key::Replay);
            bIssued=true;
            return false;
        }
        if (Actor.PulseIndex<1) return false;
        PaperShadowRise=Actor.PaperProjection.CenterOnScreen().Z-ShadowAtRest.Z;
        const FCoastQuayScore::FTake Original;
        if (Actor.Quay.Maker!=Maker::Paper || Actor.Playback.Ids!=Original.Ids ||
            Actor.Playback.Cuts!=2 || Actor.Playback.Pause!=1 || Actor.QuayPaper->GetRelativeLocation().Z<=PaperAtRest.Z+.1 ||
            !Actor.CanUseQuay(Key::Preview) || PaperShadowRise<.25 ||
            !Actor.PaperProjection.HasIntersection() || !Actor.PaperProjection.HasTwoLitWindows())
        {
            Error=TEXT("The saved paper take did not lift the fold and its two-window silhouette on the screen.");
            return false;
        }
        PlayedPaperPulse=Actor.PulseIndex;
        Actor.UseQuay(Key::Preview); // Stop through the same action as the visible Stop button.
        if (Actor.PulseIndex>=0 || !Actor.QuayPaper->GetRelativeLocation().Equals(PaperAtRest,.1) ||
            !Actor.PaperProjection.CenterOnScreen().Equals(ShadowAtRest,.1))
        {
            Error=TEXT("Stopping the paper take failed to restore the fold before editing the postcard.");
            return false;
        }
        return false;
    }

    static const Key Paper[]={Key::Seam2,Key::Keep};
    static const Key Sound[]={Key::Sound,Key::Seam4,Key::Pause,Key::Keep};
    static const Key Reorder[]={Key::Select,Key::Move,Key::Pause};
    static const Key Replay[]={Key::Replay};
    TArrayView<const Key> Commands;
    switch (Step)
    {
    case EStep::Paper: Commands=MakeArrayView(Paper); break;
    case EStep::Sound: Commands=MakeArrayView(Sound); break;
    case EStep::Reorder: Commands=MakeArrayView(Reorder); break;
    case EStep::Replay: Commands=MakeArrayView(Replay); break;
    default: break;
    }
    if (QuayCommand<Commands.Num())
    {
        const Key NextKey=Commands[QuayCommand];
        if (!Actor.CanUseQuay(NextKey)) return false;
        Actor.UseQuay(NextKey);
        ++QuayCommand;
        return false;
    }
    FCoastQuayScore Expected;
    Expected.AtBench=true;
    if (Step>=EStep::Paper)
    {
        Expected.Draft.Cuts=2; // 2 | 3
        Expected.Kept[0]=Expected.Draft;
        Expected.Saved=1;
    }
    if (Step>=EStep::Sound)
    {
        Expected.Maker=Maker::Sound;
        Expected.Draft.Cuts=10; // 2 | 2 | 1
        Expected.Draft.Pause=2;
        Expected.Kept[1]=Expected.Draft;
        Expected.Saved=3;
        Expected.Selected=1;
    }
    if (Step>=EStep::Reorder)
    {
        Expected.Draft.Ids={0,1,4,2,3};
        Expected.Draft.Cuts=6; // 2 | 1 | 2
        Expected.Draft.Pause=0;
    }
    if (Actor.Quay.Encode()!=Expected.Encode() || !SlotMatches(Slot+TEXT("_Quay01"),Expected.Encode()))
    {
        Error=TEXT("Draft order, boundaries, pause, one of the two makers' kept takes or saved bytes differed.");
        return false;
    }
    const bool Playing=Step==EStep::Replay;
    if (Playing)
    {
        if (Actor.Playback.Ids!=Expected.Kept[1].Ids || Actor.Playback.Cuts!=10 || Actor.Playback.Pause!=2)
        {
            Error=TEXT("Playing the kept sound postcard used the edited draft.");
            return false;
        }
        if (Actor.PulseIndex<2) return false;
        // Hold the actual third pulse across Slate presents, then release before reopening.
        Actor.SetActorTickEnabled(false);
    }
    else if (Actor.PulseIndex>=0)
    {
        Error=TEXT("An idle or restored workbench played without a request.");
        return false;
    }

    const auto& Visible=Playing ? Actor.Playback : Actor.Quay.Draft;
    if (Actor.Cells.Num()!=5 || Actor.Lamps.Num()!=5 || !Visible.Valid() ||
        !Actor.QuaySet || !Actor.QuaySet->IsVisible() || !Actor.QuayPaper || !Actor.QuayPaper->IsVisible() ||
        Actor.FiveFeatures->IsVisible()!=(Visible.Count()==1) ||
        Actor.FiveGlove->IsVisible()!=(Visible.Count()==1))
    {
        Error=TEXT("The five-unit workshop, paper ferry or assembled Five presentation is missing.");
        return false;
    }
    for (int Pos=0;Pos<5;++Pos)
    {
        const int Id=Visible.Ids[Pos];
        const auto* Cell=Actor.Cells[Id].Get();
        const auto* Lamp=Actor.Lamps[Pos].Get();
        if (!Cell || !Lamp || !Cell->IsVisible() || !Lamp->IsVisible() ||
            !Cell->IsRegistered() || !Lamp->IsRegistered() || !Cell->GetStaticMesh() || !Lamp->GetStaticMesh() ||
            Cell->GetFName()!=FName(*FString::Printf(TEXT("PassengerCell%d"),Id)))
        {
            Error=TEXT("A named passenger cell or its lens is missing from the visible scene.");
            return false;
        }
        if (Step==EStep::OpenWorkshop) CellObjects[Id]=Cell->GetUniqueID();
        else if (!Restoring && CellObjects[Id]!=Cell->GetUniqueID())
        {
            Error=TEXT("A passenger component was replaced within one workshop visit.");
            return false;
        }
        if (Visible.Count()>1 && Pos>0)
        {
            const auto Left=Actor.Cells[Visible.Ids[Pos-1]]->GetRelativeLocation();
            const double Gap=Left.X-Cell->GetRelativeLocation().X;
            const double ExpectedGap=Visible.PhraseAt(Pos)!=Visible.PhraseAt(Pos-1) ? 27. : 19.;
            if (!FMath::IsNearlyEqual(Gap,ExpectedGap,.1))
            {
                Error=TEXT("The physical left-to-right cells or visible separations differ from the playing score.");
                return false;
            }
        }
    }
    for (int G=0;G<Actor.QuayNumbers.Num();++G)
    {
        const auto* Number=Actor.QuayNumbers[G].Get();
        const bool Show=Visible.Count()>1 && G<Visible.Count();
        if (Number->IsVisible()!=Show || (Show && Number->Text.ToString()!=FText::AsNumber(Visible.Length(G)).ToString()))
        {
            Error=TEXT("The physical phrase numerals do not match the visible group sizes.");
            return false;
        }
    }
    return true;
}

bool FCoastCrewReview::VisibleControls(const TSharedRef<SWidget>& Window) const
{
    if (!Dock.IsValid() || !Dock->Panel.IsValid()) return false;
    using Action = ACoastCrewDock::EAction;
    if (Step>=EStep::OpenWorkshop)
    {
        const auto Key=ACoastCrewDock::EQuayAction::Preview;
        const FString Control=Dock->QuayLabel(Key).ToString()+TEXT(" [Space]");
        if (!HasVisibleText(Window,Dock->Label(Action::Dock).ToString()) || !HasVisibleText(Window,Control)) return false;
        if (Step!=EStep::Replay) return true;
        return HasVisibleText(Window,NSLOCTEXT("CoastQuay","Long","Long pause").ToString()) &&
            !HasVisibleText(Window,Dock->QuayLabel(ACoastCrewDock::EQuayAction::Move).ToString()+TEXT(" [M]"));
    }
    if (!HasVisibleText(Window, Dock->Objective().ToString()) ||
        !HasVisibleText(Window, Dock->Label(Action::Dock).ToString())) return false;
    for (Action Item : {Action::BoardA, Action::BoardB, Action::BoardC, Action::Split, Action::Mix,
                        Action::Welcome, Action::Restart})
        if (Dock->CanAct(Item) && !HasVisibleText(Window, Dock->Label(Item).ToString())) return false;
    return true;
}

FString FCoastCrewReview::Evidence() const
{
    if (Step>=EStep::OpenWorkshop && Dock.IsValid())
    {
        const auto& Q=Dock->Quay;
        FString Result=FString::Printf(TEXT("  Five cell IDs [%u,%u,%u,%u,%u]; draft cuts=%u pause=%u; saved paper cuts=%u, sound cuts=%u; keepsakes=%u; pulse=%d; save bytes match%s.\n"),
            unsigned(Q.Draft.Ids[0]),unsigned(Q.Draft.Ids[1]),unsigned(Q.Draft.Ids[2]),unsigned(Q.Draft.Ids[3]),unsigned(Q.Draft.Ids[4]),
            unsigned(Q.Draft.Cuts),unsigned(Q.Draft.Pause),unsigned(Q.Kept[0].Cuts),unsigned(Q.Kept[1].Cuts),unsigned(Q.Saved),Dock->PulseIndex,
            bReopened ? TEXT(" after a new game world loaded the workshop") : TEXT(""));
        if (Step==EStep::Sound && PlayedPaperPulse>=1)
            Result+=FString::Printf(TEXT("  The saved 2|3 paper score raised the fold and its screen silhouette %.2f cm at pulse %d. Both cutouts transmitted light; Stop restored the original projection.\n"),PaperShadowRise,PlayedPaperPulse+1);
        return Result;
    }
    const FExpected& Want = Sequence[int(Step)];
    return FString::Printf(TEXT("  Checked five physical IDs; aboard mask 0x%02x, roster %s, saved bytes matched%s.\n"),
        Want.Aboard, Step >= EStep::DirectWelcome ? TEXT("One/Two/Three/Five") : TEXT("One/Two/Three"),
        bReopened ? TEXT(" after a fresh world read") : TEXT(""));
}

void FCoastCrewReview::Next()
{
    if ((Step==EStep::MidPivot || Step==EStep::Welcome || Step==EStep::Replay) && Dock.IsValid()) Dock->SetActorTickEnabled(true);
    Step = static_cast<EStep>(int(Step) + 1);
    if (Step==EStep::OpenWorkshop && !bIncludeWorkshop) Step=EStep::Done;
    QuayCommand=0;
    bIssued = false;
    bReopened = false;
}
#endif
