#include "CoastLookout.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastPlayRecording.h"
#include "CoastExplorerComponent.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
void ACoastLookout::Review(float Dt)
{
    using View=FCoastLookoutWalk::EView;
    ReviewAge+=Dt;ReviewTotal+=Dt;
    auto Mark=[](const TCHAR* M){LoreCoastPlayRecording::ScriptedAction(M);UE_LOG(LogTemp,Display,TEXT("Lookout walk: %s"),M);};
    auto Fail=[&](const TCHAR* M){Mark(M);HoldMove(0,0);ReviewBeat=-1;LoreCoastPlayRecording::FinishPublicFilm(false);};
    if (ReviewTotal>43.f) {Fail(TEXT("walk did not reach its rail and return"));return;}
    // Steering and observation use the same controls as the two landscape touch pads.
    auto WalkTo=[&](FCoastLookoutWalk::FPlace P)
    {
        const double Dist=FCoastLookoutWalk::Distance(Walk.Feet,P);
        if (Dist<12.){HoldMove(0,0);return true;}
        const double Goal=FCoastLookoutWalk::Heading(Walk.Feet,P);
        const double Difference=FCoastLookoutWalk::Difference(Goal,Walk.Yaw);
        DragLook(float(-FMath::Clamp(Difference,-120.*Dt,120.*Dt)),0);
        if (std::abs(Difference)<12.) HoldMove(1,0);else HoldMove(0,0);
        return false;
    };
    auto Key=[&](EInputEvent Event)
    {
        auto* Client=GetWorld()->GetGameViewport();
        Driver->InputKey(FInputKeyEventArgs(Client->Viewport,FInputDeviceId::CreateFromInternalId(0),EKeys::W,Event,
                         Event==IE_Pressed?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto Saved=[&]()
    {
        TArray<uint8> Bytes;const auto Encoded=Walk.Encode();
        return UGameplayStatics::LoadDataFromSlot(Bytes,Slot,0) && Bytes.Num()==int(Encoded.size()) &&
                FMemory::Memcmp(Bytes.GetData(),Encoded.data(),Encoded.size())==0;
    };
    switch(ReviewBeat)
    {
    case 0:
        if (ReviewAge<.6f) return;
        if (!Walk.AtCab() || Walker->HasRole()) {Fail(TEXT("public lookout did not start on foot at the parked cab"));return;}
        Mark(TEXT("step out of the parked cab onto the promenade"));
        if(!CheckTouchControls()){Fail(TEXT("independent move and look finger handlers failed"));return;}
        Mark(TEXT("native move and look pads accepted independent touch drags and releases"));
        Key(IE_Pressed);ReviewBeat=9;ReviewAge=0.f;break;
    case 9:
        if(ReviewAge<.36f) break;
        Key(IE_Released);
        if(FCoastLookoutWalk::Distance(Walk.Feet,Walk.Door)<20.){Fail(TEXT("W key failed to move the explorer"));return;}
        Mark(TEXT("W moved the explorer using native player controller input"));ReviewBeat=1;break;
    case 1: if(WalkTo({Walk.Door.Along,605.})) ++ReviewBeat;break;
    case 2: if(WalkTo({0.,605.})) ++ReviewBeat;break;
    case 3:
        if(WalkTo({0.,812.})){Mark(TEXT("walk to the timber lookout rail"));++ReviewBeat;ReviewAge=0;}
        break;
    case 4:
    case 5:
    {
        const auto Target=ReviewBeat==4?View::HarborLight:View::CabinBoat;
        const bool Kept=(Walk.Observed & (ReviewBeat==4 ? 1:2))!=0;
        if (Kept && Instrument==EInstrument::Away)
        {
            Mark(ReviewBeat==4?TEXT("two directional buoy calls kept with the field recorder"):TEXT("cabin boat framed through both real paper windows"));
            ++ReviewBeat;ReviewAge=0;break;
        }
        auto Aim=(Landmark(Target)-Lens->GetComponentLocation()).Rotation();
        if(Instrument!=EInstrument::Away && !bTestedOffAxis) Aim.Yaw+=24.;
        const auto Facing=Lens->GetComponentRotation();
        DragLook(FMath::Clamp(FMath::FindDeltaAngleDegrees(Facing.Yaw,Aim.Yaw),-78.*Dt,78.*Dt),
                 FMath::Clamp(FMath::FindDeltaAngleDegrees(Facing.Pitch,Aim.Pitch),-45.*Dt,45.*Dt));
        if (Instrument!=EInstrument::Away)
        {
            if (!bTestedOffAxis && ToolAge>.80f)
            {
                if(InstrumentReady() || (Instrument==EInstrument::Fold && ThroughWindow()))
                    {Fail(TEXT("off-axis paper or recorder incorrectly accepted its target"));return;}
                Use();if (AfterKeep>=0.f){Fail(TEXT("an unaligned lookout observation was stored"));return;}
                Mark(Instrument==EInstrument::Fold?TEXT("misaligned paper aperture rejected the cabin"):TEXT("recorder held away from the buoy rejected the call"));
                bTestedOffAxis=true;break;
            }
            if (bTestedOffAxis && !Kept && InstrumentReady())
            {
                Use();
                if(!Saved() || AfterKeep<0.f) {Fail(TEXT("lookout note failed to persist after alignment"));return;}
            }
            break;
        }
        if (InSight()!=Target || ReviewAge<1.4f) break;
        Use();
        if (Instrument==EInstrument::Away) {Fail(TEXT("authored lookout instrument failed to open"));return;}
        bTestedOffAxis=false;
        Mark(ReviewBeat==4?TEXT("lift the field recorder toward the harbor lamp"):TEXT("raise the two-window ferry toward the cabin boat"));
        break;
    }
    case 6: if(ReviewAge>1.8 && WalkTo({0.,605.})) ++ReviewBeat;break;
    case 7: if(WalkTo({Walk.Door.Along,605.})) ++ReviewBeat;break;
    case 8:
        if(WalkTo(Walk.Door))
        {
            if (!Walk.AtCab() || Walk.Observed!=3){Fail(TEXT("walk did not return to the same parked cab"));return;}
            Mark(TEXT("walk back along the promenade and board A at the passenger door"));
            Use();ReviewBeat=-1;
        }
        break;
    }
}
#endif
