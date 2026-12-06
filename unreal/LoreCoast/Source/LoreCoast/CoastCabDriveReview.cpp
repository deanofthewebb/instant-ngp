#include "CoastCabDriveReview.h"

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastCabJourney.h"
#include "CoastMapRoom.h"
#include "CoastLookout.h"
#include "CoastPlayRecording.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void FCoastCabDriveReview::StartIfRequested(ACoastCabJourney& Journey)
{
    if (!FParse::Param(FCommandLine::Get(),TEXT("LoreCoastCabReview")) || Journey.GetWorld()->WorldType!=EWorldType::Game) return;
    using Road=FCoastCabRoute::ERoad;
    using Stop=FCoastCabRoute::EStop;
    struct FRun
    {
        enum class EPhase { Board, Travel, WatchTide, OnFoot, Arrived } Phase=EPhase::Board;
        TWeakObjectPtr<ACoastCabJourney> Cab;
        Road Expected=Road::Harbor;
        double Start=FPlatformTime::Seconds(), Hold=0.;
        bool SawFork=false, SawMiddle=false;
    };
    auto Run=MakeShared<FRun>();
    Run->Cab=&Journey;
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Run](float Dt)
    {
        auto* Cab=Run->Cab.Get();
        auto Fail=[Cab](const TCHAR* Why)
        {
            UE_LOG(LogTemp,Error,TEXT("Cab gameplay review failed: %s"),Why);
            if (Cab) Cab->ClearPedals();
            LoreCoastPlayRecording::ScriptedAction(Why);
            LoreCoastPlayRecording::FinishPublicFilm(false);
            return false;
        };
        if (Cab && Cab->Driver.IsValid() && Run->Phase==FRun::EPhase::OnFoot && Cast<ACoastLookout>(Cab->Driver->GetViewTarget())) return true;
        if (!Cab || !Cab->Driver.IsValid() || Cab->Driver->GetViewTarget()!=Cab)
            return Fail(TEXT("lost cab view before entering map room"));
        if (FPlatformTime::Seconds()-Run->Start>120.) return Fail(TEXT("cab drive exceeded time limit"));
        if (!Cab->bOwnedView) return true;
        auto& Route=Cab->Route;
        auto Mark=[&](const TCHAR* Label)
        {
            UE_LOG(LogTemp,Display,TEXT("Cab review %s at x=%.1f lane=%.1f speed=%.2f"),Label,Route.X,Route.Lane,Route.Speed);
            return LoreCoastPlayRecording::ScriptedAction(Label);
        };
        auto Saved=[&]()
        {
            TArray<uint8> Bytes;
            auto Record=Route.Encode();
            return !Cab->bSaveFailed && !Cab->bReadOnly && UGameplayStatics::LoadDataFromSlot(Bytes,Cab->Slot,0)
                && Bytes.Num()==int32(Record.size()) && FMemory::Memcmp(Bytes.GetData(),Record.data(),Record.size())==0;
        };
        const bool Harbor=Run->Expected==Road::Harbor;
        switch (Run->Phase)
        {
        case FRun::EPhase::Board:
            if (Route.Stop!=Stop::Driving || Route.Road!=Road::Unchosen || Route.X!=0.) return Fail(TEXT("cab did not start at ferry stand"));
            if (!Mark(Harbor?TEXT("cab boarded at ferry stand"):TEXT("cab second departure"))) return Fail(TEXT("recorder missing on cab departure"));
            Run->Phase=FRun::EPhase::Travel;
            return true;

        case FRun::EPhase::Travel:
        {
            // Set the same held inputs as the touch pedals. Only normal actor Tick moves the cab.
            const bool Pick=Route.Road==Road::Unchosen && Route.X>=FCoastCabRoute::Fork-620.;
            Cab->bLeft=Pick ? Harbor : Route.Lane>23.;
            Cab->bRight=Pick ? !Harbor : Route.Lane< -23.;
            bool StopForView=Harbor && !Route.VisitedLookout;
            const double Target=StopForView ? FCoastCabRoute::Lookout : FCoastCabRoute::End;
            Cab->bBrake=Route.X>=Target-395.;
            Cab->bGas=!Cab->bBrake;
            if (!Run->SawFork && Route.Road!=Road::Unchosen)
            {
                if (Route.Road!=Run->Expected) return Fail(TEXT("cab chose unexpected fork"));
                Run->SawFork=true;
                Mark(Harbor?TEXT("steered left onto harbor causeway"):TEXT("steered right onto market street"));
            }
            if (Run->SawFork && !Run->SawMiddle && Route.X>=7600.)
            {
                Run->SawMiddle=true; Cab->bChart=Harbor;
                Mark(Harbor?TEXT("harbor bridge chart opened"):TEXT("market awnings passed"));
            }
            if (Cab->bChart && Route.X>=8950.) { Cab->bChart=false; Mark(TEXT("harbor bridge chart closed")); }
            if (!Cab->bBrake || Route.Speed>1.) return true;
            Cab->Act();
            if (!Saved()) return Fail(TEXT("cab park did not persist the driven route and position"));
            if (StopForView)
            {
                if (Route.Stop!=Stop::Lookout || !Route.VisitedLookout) return Fail(TEXT("cab failed to stop at tide lookout"));
                Mark(TEXT("cab stopped at tide lookout")); Run->Phase=FRun::EPhase::WatchTide;
            }
            else
            {
                if (!Run->SawFork || !Run->SawMiddle || !Cab->HasArrived() || (Harbor!=Route.VisitedLookout))
                    return Fail(TEXT("cab arrival missed route conditions"));
                Mark(Harbor?TEXT("harbor ride parked at map room"):TEXT("market ride parked at map room"));
                Run->Phase=FRun::EPhase::Arrived;
            }
            Run->Hold=0.;
            return true;
        }
        case FRun::EPhase::WatchTide:
            Run->Hold+=Dt;
            if (Run->Hold<2.2) return true;
            if (!ACoastLookout::StepOut(*Cab)) return Fail(TEXT("cab could not open the on-foot promenade"));
            Run->Phase=FRun::EPhase::OnFoot;return true;
        case FRun::EPhase::OnFoot:
            Cab->Act();
            if (Route.Stop!=Stop::Driving || !Saved()) return Fail(TEXT("cab could not leave tide lookout"));
            Mark(TEXT("cab leaving tide lookout"));
            Run->Phase=FRun::EPhase::Travel; return true;
        case FRun::EPhase::Arrived:
            Run->Hold+=Dt;
            if (Run->Hold<2.2) return true;
            if (Harbor)
            {
                Cab->Replay();
                if (!Saved()) return Fail(TEXT("drive-again failed to reset cab save"));
                Mark(TEXT("drive again from map room"));
                Run->Expected=Road::Market; Run->SawFork=false; Run->SawMiddle=false;
                Run->Phase=FRun::EPhase::Board; return true;
            }
            Cab->Act();
            if (!Cast<ACoastMapRoom>(Cab->Driver->GetViewTarget())) return Fail(TEXT("map room failed to take the cab view"));
            Mark(TEXT("entered map room from market ride"));
            return false;
        }
        return false;
    }));
}
#endif
