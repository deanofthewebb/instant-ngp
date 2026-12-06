#include "CoastCabCase.h"
#include "CoastCabJourney.h"
#include "CoastCrewDock.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Widgets/SWidget.h"

#define LOCTEXT_NAMESPACE "CoastCabCase"

namespace
{
FString CaseSlot(const FString& CrewSlot) { return CrewSlot+TEXT("_CabCase01"); }

bool ReadCase(const FString& Slot,FCoastCabPacking& State)
{
    TArray<uint8> Bytes;
    FCoastCabPacking::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Slot,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastCabPacking::Decode(Record,State);
}
}

ACoastCabCase::ACoastCabCase()
{
    PrimaryActorTick.bCanEverTick = true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("CabStand")));
    CaseSound = CreateDefaultSubobject<UAudioComponent>(TEXT("Paper case sounds"));
    CaseSound->SetupAttachment(GetRootComponent());
    CaseSound->bAutoActivate = false;
    CaseSound->SetVolumeMultiplier(.71f);
    Lens = CreateDefaultSubobject<UCameraComponent>(TEXT("CaseCamera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetFieldOfView(51.f);
    Lens->SetConstraintAspectRatio(false);
    Lens->bOverrideAspectRatioAxisConstraint = true;
    Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainYFOV);
}

bool ACoastCabCase::Open(ACoastCrewDock& Dock, const FString& CrewSlot)
{
    UWorld* World=Dock.GetWorld();
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    if (!PC || PC->GetViewTarget()!=&Dock || !PC->IsLocalController() || !Dock.HasFive()) return false;
    TActorIterator<ACoastCabCase> Prior(World);
    ACoastCabCase* Case=Prior ? *Prior : nullptr;
    if (!Case)
    {
        Case=World->SpawnActor<ACoastCabCase>(FVector(4380,-5140,10),FRotator::ZeroRotator);
        if (!Case) return false;
        Case->Driver=PC;
        Case->ReturnDock=&Dock;
        Case->Slot=CaseSlot(CrewSlot);
        Case->Load();
        Case->BuildStage();
        Case->AddControls();
    }
    Case->SetActorHiddenInGame(false);
    Case->SetActorTickEnabled(true);
    PC->SetViewTarget(Case);
    Case->StartMove(true);
    return true;
}

bool ACoastCabCase::InCase() const { return Driver.IsValid() && Driver->GetViewTarget()==this; }

void ACoastCabCase::Load()
{
    if (!UGameplayStatics::DoesSaveGameExist(Slot,0)) return;
    bReadOnly=!ReadCase(Slot,State);
}

bool ACoastCabCase::HasEarnedSix(const FString& CrewSlot)
{
    const FString Slot=CaseSlot(CrewSlot);
    FCoastCabPacking State;
    return UGameplayStatics::DoesSaveGameExist(Slot,0) && ReadCase(Slot,State) && State.EarnedSix;
}

void ACoastCabCase::Save()
{
    if (bReadOnly) return;
    const auto Record=State.Encode();
    TArray<uint8> Bytes;
    Bytes.Append(Record.data(),int32(Record.size()));
    bSaveFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

void ACoastCabCase::Act(EAction Action)
{
    if (!InCase() || Motion<1.f || !State.Apply(Action)) return;
    Notice=FText::GetEmpty();
    Save();
    StartMove(Action==EAction::FormCab);
    PlayCaseSound(Action);
    UE_LOG(LogTemp,Display,TEXT("Paper case action=%d invited=%u step=%d groups=%u,%u"),
        int(Action),unsigned(State.Invited),int(State.Step),unsigned(State.Groups()[0]),unsigned(State.Groups()[1]));
}

void ACoastCabCase::Leave()
{
    if (!InCase() || !ReturnDock.IsValid()) return;
    if (bSaveFailed) Save();
    CaseSound->Stop();
    Driver->SetViewTarget(ReturnDock.Get());
    SetActorHiddenInGame(true);
    SetActorTickEnabled(false);
}

void ACoastCabCase::Board()
{
    if (!InCase() || Motion<1.f || !State.CanDrive()) return;
    if (ACoastCabJourney::Board(*this))
    {
        SetActorHiddenInGame(true);
        if (bSaveFailed) Save();
    }
    else Notice=LOCTEXT("Unavailable","A’s cab is still at the stand. Try boarding again.");
}

void ACoastCabCase::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if (!InCase()) return;
    if (IsHidden()) SetActorHiddenInGame(false);
    if (Motion<1.f)
    {
        Motion=FMath::Min(1.f,Motion+Seconds/.82f);
        Pose(FMath::SmoothStep(0.f,1.f,Motion));
    }
}

void ACoastCabCase::EndPlay(const EEndPlayReason::Type Reason)
{
    if (bSaveFailed) Save();
    if (Controls.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Controls.ToSharedRef());
    Controls.Reset();
    Super::EndPlay(Reason);
}

FText ACoastCabCase::Prompt() const
{
    using S=FCoastCabPacking::EStep;
    if (!Notice.IsEmpty()) return Notice;
    switch (State.Step)
    {
    case S::Shelters: return State.Invited==7 ? LOCTEXT("Spell","C, A and B are here. Spell their ride!") :
        LOCTEXT("Meet","Who should we collect next? Find C, A and B at their shelters.");
    case S::BesideCase: return LOCTEXT("Join","The paper ferry needs a padded seat. Can Five and One lift the lid together?");
    case S::Six: return LOCTEXT("Together","5 + 1 = 6. Six can reach both lifting handles.");
    case S::Lifted: return LOCTEXT("Separate","The hinge is holding. Who can steady the five pads while a friend clips the catch?");
    case S::Divided: return LOCTEXT("Place","6 = 5 + 1. Five can support the tray and leave One free.");
    case S::Braced: return LOCTEXT("Catch","Five is on all five pads. Send One to the brass catch.");
    case S::Packed: return LOCTEXT("Drive","Paper ferry secured. A has saved you a seat for the map room.");
    }
    return FText::GetEmpty();
}
#undef LOCTEXT_NAMESPACE
