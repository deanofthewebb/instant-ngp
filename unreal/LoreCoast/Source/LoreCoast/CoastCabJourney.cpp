#include "CoastCabJourney.h"
#include "CoastCabDriveReview.h"
#include "CoastLookout.h"
#include "CoastMapRoom.h"
#include "CoastSaveSlot.h"

#include "AudioDefines.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CoreDelegates.h"
#include "Sound/SoundWaveProcedural.h"

#define LOCTEXT_NAMESPACE "CoastCab"

ACoastCabJourney::ACoastCabJourney()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("RoadOrigin")));
    Cab = CreateDefaultSubobject<USceneComponent>(TEXT("MovingCab"));
    Cab->SetupAttachment(GetRootComponent());
    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoastalCAB"));
    Body->SetupAttachment(Cab);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Motor = CreateDefaultSubobject<UAudioComponent>(TEXT("CabMotor"));
    Motor->SetupAttachment(Cab);
    Motor->bAutoActivate=false;
    Lens = CreateDefaultSubobject<UCameraComponent>(TEXT("CausewayCamera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    Lens->bOverrideAspectRatioAxisConstraint = true;
    Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainYFOV);
}

bool ACoastCabJourney::Board(AActor& PackedCase)
{
    UWorld* World=PackedCase.GetWorld();
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    if (!PC || PC->GetViewTarget()!=&PackedCase || !PC->IsLocalController()) return false;
    TActorIterator<ACoastCabJourney> Active(World);
    ACoastCabJourney* Journey=Active ? *Active : nullptr;
    if (!Journey)
    {
        auto* Art=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Coast/Materials/Props/Cab/SM_CoastCab.SM_CoastCab"));
        if (!Art) { UE_LOG(LogTemp,Error,TEXT("Coastal CAB asset is missing.")); return false; }
        Journey=World->SpawnActor<ACoastCabJourney>(FVector(21900,-23060,0),FRotator(0,90,0));
        if (!Journey) return false;
        Journey->Driver=PC;
        Journey->Body->SetStaticMesh(Art);
        // The author placed the pivot aft of center. Derive the imported forward
        // axis from the nose overhang, regardless of glTF coordinate conventions.
        const auto Bounds=Art->GetBounds();
        const FVector Forward=Bounds.BoxExtent.X>Bounds.BoxExtent.Y ?
            FVector(FMath::Sign(Bounds.Origin.X),0,0) : FVector(0,FMath::Sign(Bounds.Origin.Y),0);
        Journey->Body->SetRelativeRotation(FRotator(0,-Forward.Rotation().Yaw,0));
        Journey->Slot=CoastSaveSlot(TEXT("LoreCoastCab01"));
        Journey->Load();
        Journey->BuildStreet();
        ACoastLookout::BuildHarborLight(*Journey);
        Journey->AddControls();
        FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(Journey,&ACoastCabJourney::Suspend);
        FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(Journey,&ACoastCabJourney::Suspend);
    }
    Journey->CaseView=&PackedCase;
    Journey->ClearPedals();
    Journey->bOwnedView=false;
    Journey->SetActorHiddenInGame(false);
    Journey->SetActorTickEnabled(true);
    Journey->UpdateView(0.f,true);
    PC->SetViewTarget(Journey);
    FCoastCabDriveReview::StartIfRequested(*Journey);
    return true;
}

bool ACoastCabJourney::IsDriving(const APlayerController* Controller)
{
    return Controller && Cast<ACoastCabJourney>(Controller->GetViewTarget())!=nullptr;
}

void ACoastCabJourney::ClearPedals()
{
    bGas=bBrake=bLeft=bRight=false;
    Route.Speed=0.; Route.Steering=0.;
}

void ACoastCabJourney::UpdateMotor()
{
    if (Route.Stop!=FCoastCabRoute::EStop::Driving)
    {
        if (Motor->IsPlaying()) Motor->Stop();
        return;
    }
    constexpr int32 Rate=22050;
    if (!MotorSound)
    {
        // Use the original project's seamless three-second 55 Hz motor
        // waveform. Pitch rises with road speed while the throttle opens.
        IdleLoop.SetNumUninitialized(Rate*3);
        for (int32 I=0;I<IdleLoop.Num();++I)
        {
            const double T=double(I)/Rate, P=2.*PI*55.*T+.12*std::sin(2.*PI*4.*T);
            IdleLoop[I]=int16(4600.*(std::sin(P)+.25*std::sin(P*2.)+.09*std::sin(P*3.))*(.85+.15*std::cos(2.*PI*11.*T)));
        }
        MotorSound=NewObject<USoundWaveProcedural>(this);
        MotorSound->SetSampleRate(Rate); MotorSound->NumChannels=1; MotorSound->Duration=INDEFINITELY_LOOPING_DURATION;
        Motor->SetSound(MotorSound);
    }
    if (MotorSound->GetAvailableAudioByteCount()<Rate)
        MotorSound->QueueAudio(reinterpret_cast<const uint8*>(IdleLoop.GetData()),IdleLoop.Num()*sizeof(int16));
    const float Pace=float(Route.Speed/790.);
    Motor->SetPitchMultiplier(.93f+.71f*Pace);
    Motor->SetVolumeMultiplier(.29f+.39f*Pace);
    if (!Motor->IsPlaying()) Motor->Play();
}

void ACoastCabJourney::UpdateView(float Seconds, bool Snap)
{
    const auto Branch=Route.Road;
    const double Slope=FCoastCabRoute::Slope(Route.X,Branch);
    const FVector Forward=FVector(1,Slope,0).GetSafeNormal(), Right(-Forward.Y,Forward.X,0);
    const FVector P=FVector(Route.X,FCoastCabRoute::Center(Route.X,Branch),FCoastCabRoute::Height(Route.X,Branch))+Right*Route.Lane;
    const double Pitch=FMath::RadiansToDegrees(std::atan2(FCoastCabRoute::Height(Route.X+4,Branch)-FCoastCabRoute::Height(Route.X-4,Branch),8.*std::sqrt(1.+Slope*Slope)));
    const double Yaw=Forward.Rotation().Yaw+FMath::RadiansToDegrees(Route.Steering);
    Cab->SetRelativeLocationAndRotation(P,FRotator(Pitch,Yaw,0));
    FVector Eye=P-Forward*(610.+Route.Speed*.13)+Right*72.+FVector(0,0,265);
    FVector Aim=P+Forward*215.+FVector(0,0,94);
    float Field=56.f;
    if (Route.Stop==FCoastCabRoute::EStop::Lookout)
    {
        Eye=P+Forward*405.+Right*290.+FVector(0,0,197);
        Aim=P-Forward*18.-Right*148.+FVector(0,0,105);
        Field=59.f;
    }
    if (HasArrived())
    {
        Eye=P-Forward*430.+Right*265.+FVector(0,0,221);
        Aim=FVector(17560,-515,165); Field=61.f;
    }
    const FVector From=Snap ? Eye : FMath::VInterpTo(Lens->GetRelativeLocation(),Eye,Seconds,5.4);
    const FRotator Facing=(Aim-From).Rotation();
    Lens->SetRelativeLocationAndRotation(From,Snap ? Facing : FMath::RInterpTo(Lens->GetRelativeRotation(),Facing,Seconds,6.4f));
    Lens->SetFieldOfView(Field);
}

void ACoastCabJourney::Act()
{
    if (!Driver.IsValid() || Driver->GetViewTarget()!=this) return;
    if (HasArrived()) { Suspend(); ACoastMapRoom::Enter(*this); return; }
    if (Route.Stop==FCoastCabRoute::EStop::Lookout) Route.Stop=FCoastCabRoute::EStop::Driving;
    else if (!Route.Park()) return;
    ClearPedals(); Save();
}

void ACoastCabJourney::Replay()
{
    if (!Driver.IsValid() || Driver->GetViewTarget()!=this || !HasArrived()) return;
    Route={};
    bChart=false;
    ClearPedals(); Save(); UpdateView(0.f,true);
}

void ACoastCabJourney::Leave()
{
    if (!Driver.IsValid() || Driver->GetViewTarget()!=this) return;
    AActor* Previous=CaseView.IsValid()?CaseView.Get():Driver->GetPawn();
    if (!Previous) return;
    Suspend(); Driver->SetViewTarget(Previous); SetActorHiddenInGame(true);
    bChart=false; bOwnedView=false; SetActorTickEnabled(false);
}

void ACoastCabJourney::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if (!Driver.IsValid() || Driver->GetViewTarget()!=this)
    {
        if (bOwnedView) Suspend();
        bOwnedView=false; return;
    }
    if (!bOwnedView) { bOwnedView=true; ClearPedals(); UpdateView(0.f,true); return; }
    auto& PC=*Driver.Get();
    if (PC.WasInputKeyJustPressed(EKeys::Escape)) { Leave(); return; }
    if (PC.WasInputKeyJustPressed(EKeys::F) && ACoastLookout::StepOut(*this)) return;
    if (PC.WasInputKeyJustPressed(EKeys::M)) bChart=!bChart;
    if (PC.WasInputKeyJustPressed(EKeys::E)) { Act(); if (PC.GetViewTarget()!=this) return; }
    if (PC.WasInputKeyJustPressed(EKeys::R)) Replay();
    const double Steer=(bRight || PC.IsInputKeyDown(EKeys::D) || PC.IsInputKeyDown(EKeys::Right)) -
                       (bLeft || PC.IsInputKeyDown(EKeys::A) || PC.IsInputKeyDown(EKeys::Left));
    const auto OldRoad=Route.Road;
    Route.Drive(Seconds,bGas || PC.IsInputKeyDown(EKeys::W) || PC.IsInputKeyDown(EKeys::Up),
        bBrake || PC.IsInputKeyDown(EKeys::S) || PC.IsInputKeyDown(EKeys::Down) || PC.IsInputKeyDown(EKeys::SpaceBar),Steer);
    UpdateView(Seconds,false);
    UpdateMotor();
    SaveClock+=Seconds;
    if (SaveClock>3.f || OldRoad!=Route.Road) { SaveClock=0; Save(); }
}

void ACoastCabJourney::Suspend() { ClearPedals(); Motor->Stop(); Save(); }

void ACoastCabJourney::Load()
{
    if (!UGameplayStatics::DoesSaveGameExist(Slot,0)) return;
    TArray<uint8> Bytes;
    if (UGameplayStatics::LoadDataFromSlot(Bytes,Slot,0) && Bytes.Num()==int32(LastSaved.size()))
    {
        FMemory::Memcpy(LastSaved.data(),Bytes.GetData(),LastSaved.size());
        if (FCoastCabRoute::Decode(LastSaved,Route)) return;
    }
    bReadOnly=true;
}
void ACoastCabJourney::Save()
{
    if (Slot.IsEmpty() || bReadOnly) return;
    const auto Record=Route.Encode();
    if (Record==LastSaved && !bSaveFailed) return;
    TArray<uint8> Bytes; Bytes.Append(Record.data(),int32(Record.size()));
    bSaveFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
    if (!bSaveFailed) LastSaved=Record;
}
void ACoastCabJourney::EndPlay(const EEndPlayReason::Type Reason)
{
    Suspend();
    FCoreDelegates::ApplicationWillDeactivateDelegate.RemoveAll(this);
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.RemoveAll(this);
    if (Controls.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Controls.ToSharedRef());
    Controls.Reset();
    Super::EndPlay(Reason);
}
#undef LOCTEXT_NAMESPACE
