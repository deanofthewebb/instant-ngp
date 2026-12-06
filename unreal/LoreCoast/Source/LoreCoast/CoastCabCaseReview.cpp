#include "CoastCabCaseReview.h"

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT

#include "CoastCabCase.h"
#include "CoastCabJourney.h"
#include "CoastChapters.h"
#include "CoastCrewDock.h"
#include "CoastPlayRecording.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogCoastCabCaseReview, Log, All);

struct FCoastCabCaseReview
{
    using DockAction = ACoastCrewDock::EAction;
    using Action = FCoastCabPacking::EAction;
    using Step = FCoastCabPacking::EStep;

    TWeakObjectPtr<ACoastCrewDock> Dock;
    int32 Prerequisite = 0;
    int32 Shot = 0;
    double Started = FPlatformTime::Seconds();
    double NextInput = 0.;
    bool bRecording = false;
    bool bLeftCase = false;
    bool bReopened = false;
    uint32 FirstCaseId = 0;
    FCoastCabPacking::FRecord SavedSplit{};

    bool Fail(const TCHAR* Why)
    {
        UE_LOG(LogCoastCabCaseReview, Error, TEXT("Cab case review at shot %d: %s"), Shot, Why);
        if (bRecording)
        {
            LoreCoastPlayRecording::ScriptedAction(Why);
            LoreCoastPlayRecording::FinishPublicFilm(false);
        }
        return false;
    }

    void Mark(const TCHAR* Event, double Hold = 1.30)
    {
        LoreCoastPlayRecording::ScriptedAction(Event);
        UE_LOG(LogCoastCabCaseReview, Display, TEXT("%s"), Event);
        NextInput = FPlatformTime::Seconds() + Hold;
    }

    bool Prepare(ACoastCrewDock& Actor)
    {
        constexpr DockAction Inputs[] = {DockAction::BoardA, DockAction::BoardB, DockAction::Welcome};
        if (Prerequisite < int32(UE_ARRAY_COUNT(Inputs)))
        {
            const DockAction Input = Inputs[Prerequisite];
            if (Actor.CanAct(Input)) { Actor.Act(Input); ++Prerequisite; }
            return true;
        }
        if (!Actor.CanAct(DockAction::CabCase) || Actor.FiveGreetingAge >= 0.f) return true;
        if (!Actor.HasFive() || Actor.bWriteFailed || !Actor.SaveSlot.Contains(TEXT("_CabQA_")))
            return Fail(TEXT("Five or isolated dock progress missing"));
        bRecording = LoreCoastPlayRecording::StartCabFilm(*Actor.GetWorld());
        if (!bRecording) return Fail(TEXT("Could not start public Metal recorder"));
        Mark(TEXT("Five waits at the dock"), 1.65);
        // A review that begins at a later chapter leaves the dock here, with the film running.
        if (CoastChapters::StartReviewAt(*Actor.GetWorld())) return false;
        return true;
    }

    bool SavedState(const ACoastCabCase& Case) const
    {
        TArray<uint8> Bytes;
        const auto Expected = Case.State.Encode();
        return !Case.bSaveFailed && !Case.bReadOnly &&
            UGameplayStatics::LoadDataFromSlot(Bytes,Case.Slot,0) &&
            Bytes.Num()==int32(Expected.size()) &&
            FMemory::Memcmp(Bytes.GetData(),Expected.data(),Expected.size())==0;
    }

    bool CheckPose(const ACoastCabCase& Case) const
    {
        if (Case.State.Step==Step::Shelters)
        {
            if (Case.LetterArt.Num()!=3) return false;
            float Previous=-1.f;
            for (auto& Letter : Case.LetterArt)
            {
                if (!Letter || !Letter->GetStaticMesh()) return false;
                if (Case.State.Invited!=0 && Case.State.Invited!=7) continue;
                FVector2D At;
                if (!Case.Driver->ProjectWorldLocationToScreen(Letter->Bounds.Origin,At,true) || At.X<=Previous) return false;
                Previous=At.X;
            }
            return true;
        }
        if (Case.Cells.Num()!=6 || Case.Pads.Num()!=5 || !Case.SixCell || !Case.FiveCell || !Case.OneCell ||
            !Case.OneFace->GetStaticMesh() || !Case.SixFace->GetStaticMesh() || !Case.BracedFace->GetStaticMesh() ||
            Case.BracedFace->IsVisible()!=Case.State.IsBraced()) return false;
        for (int Id=0; Id<6; ++Id)
        {
            const auto* Mesh = Case.State.IsJoined() ? Case.SixCell.Get() : Id<5 ? Case.FiveCell.Get() : Case.OneCell.Get();
            if (Case.Cells[Id]->GetStaticMesh()!=Mesh || !Case.ActualCells[Id].Equals(Case.Destination(Id),.05)) return false;
            if (Id<5 && Case.State.IsBraced())
            {
                const FVector Offset = Case.ActualCells[Id]-Case.Pads[Id]->GetRelativeLocation();
                if (FMath::Abs(Offset.X)>.05 || FMath::Abs(Offset.Y)>.05 || Offset.Z<=0.) return false;
            }
        }
        return true;
    }

    bool Tick()
    {
        auto* Actor = Dock.Get();
        const double Now = FPlatformTime::Seconds();
        if (!Actor || Now-Started>100.) return Fail(TEXT("Timed out at the cab stand"));
        if (!bRecording) return Prepare(*Actor);
        if (Now<NextInput) return true;
        auto* PC = Actor->Driver.Get();
        if (!PC) return Fail(TEXT("Dock driver unavailable"));
        auto* Case = Cast<ACoastCabCase>(PC->GetViewTarget());
        if (!Case)
        {
            if (!Actor->InDock() || !Actor->CanAct(DockAction::CabCase))
                return Fail(TEXT("Cab stand entrance lost"));
            Actor->Act(DockAction::CabCase);
            Case = Cast<ACoastCabCase>(PC->GetViewTarget());
            if (!Case) return Fail(TEXT("Dock did not open cab stand"));
            if (bLeftCase)
            {
                if (Case->GetUniqueID()==FirstCaseId || Case->State.Encode()!=SavedSplit || !SavedState(*Case) ||
                    !CheckPose(*Case)) return Fail(TEXT("New case did not restore the split and six visible cells"));
                bReopened=true;
                Mark(TEXT("fresh case actor restored six split cells from disk"),1.65);
            }
            else
            {
                if (Case->State.Invited!=0 || Case->State.Step!=Step::Shelters)
                    return Fail(TEXT("Unexpected prior invitation"));
                FirstCaseId=Case->GetUniqueID();
                Mark(TEXT("visit the three letter shelters"),1.75);
            }
            return true;
        }
        if (Case->Motion<1.f) return true;
        if (!CheckPose(*Case)) return Fail(TEXT("Settled cell count or support placement mismatch"));
        struct FBeat { Action Input; Step Result; uint8 Invited; bool Rejected; const TCHAR* Event; };
        constexpr FBeat Beats[] = {
            {Action::InviteB,Step::Shelters,4,false,TEXT("invite B first")},
            {Action::FormCab,Step::Shelters,4,true,TEXT("early CAB formation rejected with two letters absent")},
            {Action::InviteC,Step::Shelters,5,false,TEXT("invite C second")},
            {Action::InviteA,Step::Shelters,7,false,TEXT("invite A third")},
            {Action::FormCab,Step::BesideCase,7,false,TEXT("form CAB at the paper case")},
            {Action::Clip,Step::BesideCase,7,true,TEXT("early catch rejected while the ferry is unsecured")},
            {Action::Join,Step::Six,7,false,TEXT("join Five and One into Six")},
            {Action::Lift,Step::Lifted,7,false,TEXT("Six lifts the lid")},
            {Action::Lower,Step::Six,7,false,TEXT("undo the lift and lower the lid")},
            {Action::Lift,Step::Lifted,7,false,TEXT("Six lifts the lid again")},
            {Action::Split,Step::Divided,7,false,TEXT("split Six into Five and One")},
            {Action::Brace,Step::Braced,7,false,TEXT("Five steadies the five pads")},
            {Action::Clip,Step::Packed,7,false,TEXT("One clips the paper ferry catch")},
        };
        if (Case->State.Step==Step::Divided && !bLeftCase)
        {
            SavedSplit=Case->State.Encode();
            if (!SavedState(*Case)) return Fail(TEXT("Partially packed case missing on disk"));
            Case->Leave();
            if (!Actor->InDock() || !Case->Destroy()) return Fail(TEXT("Case did not unload after returning to dock"));
            bLeftCase=true;
            Mark(TEXT("leave the partially packed case and unload its actor"),.72);
            return true;
        }
        if (Shot<int32(UE_ARRAY_COUNT(Beats)))
        {
            const FBeat& Beat=Beats[Shot];
            const auto Before=Case->State.Encode();
            Case->Act(Beat.Input);
            const auto After=Case->State.Encode();
            if (Case->State.Step!=Beat.Result || Case->State.Invited!=Beat.Invited ||
                ((After==Before)!=Beat.Rejected) || !SavedState(*Case) ||
                Actor->HasSix()!=(Beat.Result==Step::Packed))
                return Fail(TEXT("Case action or persistent state differed from the player-facing sequence"));
            ++Shot;
            Mark(Beat.Event, Beat.Rejected ? .60 : 1.70);
            return true;
        }
        if (!bReopened || !Case->State.CanDrive()) return Fail(TEXT("Case was not packed after restore"));
        Case->Board();
        if (!ACoastCabJourney::IsDriving(PC)) return Fail(TEXT("Packed case did not board the cab"));
        Mark(TEXT("board A cab with the packed case"));
        return false;
    }
};

bool LoreCoastCabCaseReview::IsRequested()
{
    return FParse::Param(FCommandLine::Get(),TEXT("LoreCoastCabReview"));
}

void LoreCoastCabCaseReview::StartFromDock(ACoastCrewDock& Dock)
{
    auto Review=MakeShared<FCoastCabCaseReview>();
    Review->Dock=&Dock;
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Review](float){return Review->Tick();}));
}
#endif
