#include "CoastCrewDock.h"
#include "CoastCabCase.h"
#include "CoastCrewFilm.h"
#include "CoastFerryBench.h"
#include "CoastDockFinish.h"
#include "CoastSaveSlot.h"

#include "Camera/CameraComponent.h"
#include "CoastGameMode.h"
#include "CoastNumberEncounter.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Guid.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Styling/CoreStyle.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Framework/Commands/InputChord.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CoastCrewDock"

void CoastDockFinish(UStaticMeshComponent* Part, FLinearColor Color, float Roughness,
          float Metallic, float Glow)
{
    auto* Material = Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0));
    if (!Material)
    {
        // The engine shape's default material can show a gray checker even when
        // a Color parameter is set on an instance. Use the cooked dock finish.
        auto* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Coast/Materials/M_CoastFinish.M_CoastFinish"));
        if (!Paint) Paint = LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        Material = Part->CreateDynamicMaterialInstance(0, Paint);
    }
    if (!Material) return;
    Material->SetVectorParameterValue(TEXT("Color"), Color);
    Material->SetScalarParameterValue(TEXT("Roughness"), Roughness);
    Material->SetScalarParameterValue(TEXT("Metallic"), Metallic);
    Material->SetScalarParameterValue(TEXT("Glow"), Glow);
}

namespace
{
constexpr float SeatSpacing = 32.f;
constexpr float TransitSeconds = .53f;
constexpr float FiveScale = 19.f / 80.f;
const FVector FiveFeet(0, 2, 2.5);

void InstallBoardingLamp(ACoastCrewDock& Dock, UStaticMesh* Cylinder)
{
    if (!Cylinder) return;
    const FVector Head(-104, -23, 93);
    const FVector Aim = FVector(.90, .32, -.14).GetSafeNormal();
    const FLinearColor Bronze(FColor(84, 72, 56));
    const FLinearColor Opal(FColor(255, 231, 205));
    auto Hardware = [&](const TCHAR* Name, FVector At, FRotator Rotation, FVector Size,
                        FLinearColor Color, float Metal, float Glow)
    {
        auto* Part = NewObject<UStaticMeshComponent>(&Dock, Name);
        Dock.AddInstanceComponent(Part);
        Part->SetupAttachment(Dock.GetRootComponent());
        Part->SetStaticMesh(Cylinder);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetRelativeLocationAndRotation(At, Rotation);
        Part->SetRelativeScale3D(Size / 100.);
        CoastDockFinish(Part, Color, .43f, Metal, Glow);
        Part->RegisterComponent();
    };
    const FRotator Face = FRotationMatrix::MakeFromZ(Aim).Rotator();
    Hardware(TEXT("BoardingLampStem"), FVector(Head.X, Head.Y, 46), FRotator::ZeroRotator,
             FVector(3.2, 3.2, 92), Bronze, .48f, 0.f);
    Hardware(TEXT("BoardingLampHood"), Head, Face, FVector(11, 11, 12), Bronze, .48f, 0.f);
    Hardware(TEXT("BoardingLampOpal"), Head + Aim * 6.05, Face, FVector(8.8, 8.8, .5), Opal, 0.f, .75f);

    // A hooded task lamp at the front edge of the timber dock. Its opal aperture
    // remains visible on mobile tiers that omit local-light shading.
    auto* Light = NewObject<UPointLightComponent>(&Dock, TEXT("BoardingLampLight"));
    Dock.AddInstanceComponent(Light);
    Light->SetupAttachment(Dock.GetRootComponent());
    Light->SetRelativeLocation(Head + Aim * 7.);
    Light->SetLightColor(Opal);
    Light->IntensityUnits = ELightUnits::Lumens;
    Light->SetIntensity(58.f);
    Light->SetAttenuationRadius(164.f);
    Light->SetSourceRadius(4.4f);
    Light->SetCastShadows(false);
    Light->RegisterComponent();
}

void ApplyMobileGloveFill(ACoastCrewDock& Dock)
{
    const auto* LocalLights = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Mobile.Forward.EnableLocalLights"));
    if (Dock.GetWorld()->GetFeatureLevel() != ERHIFeatureLevel::ES3_1 || !LocalLights || LocalLights->GetInt() != 0)
        return;
    // On the forward tier with no local lights, the ambient term still shades
    // the authored fingers. Lift the two glove paints a fraction of a stop.
    const FName ColorParameter(TEXT("BaseColorFactor"));
    TInlineComponentArray<UStaticMeshComponent*> Parts(&Dock);
    for (auto* Part : Parts)
    {
        for (const FName Slot : {FName(TEXT("Five_DeepBlueGlove")), FName(TEXT("Five_PalmStar"))})
        {
            const int32 Index = Part->GetMaterialIndex(Slot);
            if (Index == INDEX_NONE) continue;
            auto* Paint = Part->GetMaterial(Index);
            FLinearColor Color;
            if (!Paint || !Paint->GetVectorParameterValue(ColorParameter, Color)) continue;
            if (auto* Instance = Part->CreateDynamicMaterialInstance(Index, Paint))
                Instance->SetVectorParameterValue(ColorParameter, Color * FLinearColor(1.25f, 1.21f, 1.16f));
        }
    }
}
}

ACoastCrewDock::ACoastCrewDock()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("BoardingBerth")));
    auto* Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("BoardingCamera"));
    Camera->SetupAttachment(GetRootComponent());
    const FVector Eye(5, -191, 108);
    Camera->SetRelativeLocation(Eye);
    Camera->SetRelativeRotation((FVector(0, 3, 5) - Eye).Rotation());
    Camera->SetFieldOfView(57.f);
    Camera->SetConstraintAspectRatio(false);
    Camera->bOverrideAspectRatioAxisConstraint = true;
    Camera->SetAspectRatioAxisConstraint(AspectRatio_MaintainYFOV);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    PassengerCube = Cube.Object;
    FiveFeatures = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FiveGreetingFeatures"));
    FiveFeatures->SetupAttachment(GetRootComponent());
    FiveFeatures->SetRelativeLocationAndRotation(FiveFeet, FRotator(0, 180, 0));
    FiveFeatures->SetRelativeScale3D(FVector(FiveScale));
    FiveFeatures->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FiveFeatures->SetCanEverAffectNavigation(false);
    FiveFeatures->SetVisibility(false);
    FiveGlove = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FiveRaisedGlove"));
    FiveGlove->SetupAttachment(FiveFeatures);
    FiveGlove->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FiveGlove->SetCanEverAffectNavigation(false);
    FiveGlove->SetVisibility(false);
    for (int32 I = 0; I < 5; ++I)
    {
        auto* Cell = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("PassengerCell%d"), I));
        Cell->SetupAttachment(GetRootComponent());
        Cell->SetStaticMesh(Cube.Object);
        Cell->SetRelativeScale3D(FVector(.19f));
        Cell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Cells.Add(Cell);

        auto* Lamp = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("SeatMarker%d"), I));
        Lamp->SetupAttachment(GetRootComponent());
        Lamp->SetStaticMesh(Cylinder.Object);
        Lamp->SetRelativeLocation(FVector((2 - I) * SeatSpacing, 2, 1.25f));
        Lamp->SetRelativeScale3D(FVector(.28f, .28f, .025f));
        Lamp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Lamps.Add(Lamp);
    }
    for (int32 I = 0; I < 3; ++I)
    {
        auto* Number = CreateDefaultSubobject<UTextRenderComponent>(*FString::Printf(TEXT("GroupNumeral%d"), I));
        Number->SetupAttachment(GetRootComponent());
        Number->SetRelativeRotation(FRotator(0, -90, 0));
        Number->SetHorizontalAlignment(EHTA_Center);
        Number->SetWorldSize(14.f);
        Numerals.Add(Number);
    }
}

void ACoastCrewDock::BeginPlay()
{
    Super::BeginPlay();
    SaveSlot = CoastSaveSlot(TEXT("LoreCoastCrew01"));
    // Automated coverage of the first encounter uses a fresh world and cannot earn player progress.
    if (GetNetMode() == NM_DedicatedServer || FParse::Param(FCommandLine::Get(), TEXT("LoreCoastReview")))
    {
        SetActorHiddenInGame(true);
        SetActorTickEnabled(false);
        return;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("LoreCoastCrewReview")) || LoreCoastCrewFilm::IsRequested())
    {
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
        // Kept across real level reopens, unique to this game process.
        static const FString ReviewSlot = []
        {
            FString Candidate;
            do
            {
                Candidate = FString(TEXT("LoreCoastCrewQA_")) + FGuid::NewGuid().ToString(EGuidFormats::Digits);
            }
            while (UGameplayStatics::DoesSaveGameExist(Candidate, 0));
            return Candidate;
        }();
        SaveSlot = ReviewSlot;
#else
        SetActorHiddenInGame(true);
        SetActorTickEnabled(false);
        return;
#endif
    }
    TActorIterator<ACoastNumberEncounter> FirstSignal(GetWorld());
    if (FirstSignal)
    {
        Signal = *FirstSignal;
    }
    InstallBoardingLamp(*this, Lamps[0]->GetStaticMesh());
    LoadFiveStudy();
    LoadPassengerArt();
    BuildFerryBench();
    ApplyMobileGloveFill(*this);
    LoadProgress();
    LoadQuay();
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this, &ACoastCrewDock::SuspendQuay);
    SetActorHiddenInGame(!Crew.HasShoreCrew());
    for (int32 I = 0; I < Cells.Num(); ++I)
        CoastDockFinish(Cells[I], I < 2 ? FLinearColor(.92f, .27f, .035f) : FLinearColor(1.f, .73f, .09f));
    RefreshBoard(false);
    if (IsQuayWorkshopOpen()) RefreshQuay();
    LoreCoastCrewFilm::StartIfRequested(*this);
}

void ACoastCrewDock::LoadProgress()
{
    if (!UGameplayStatics::DoesSaveGameExist(SaveSlot, 0)) return;
    TArray<uint8> Bytes;
    FCoastCrewPuzzle::FRecord Record{};
    if (UGameplayStatics::LoadDataFromSlot(Bytes, SaveSlot, 0) && Bytes.Num() == int32(Record.size()))
    {
        FMemory::Memcpy(Record.data(), Bytes.GetData(), Record.size());
        if (FCoastCrewPuzzle::Decode(Record, Crew))
        {
            bLoadedCrewSlot = true;
            return;
        }
    }
    bUnreadableSave = true;
    UE_LOG(LogTemp, Warning, TEXT("Lore Coast crew save could not be read. Preserving the existing slot."));
}

void ACoastCrewDock::SaveProgress()
{
    if (bUnreadableSave) return;
    const auto Record = Crew.Encode();
    TArray<uint8> Bytes;
    Bytes.Append(Record.data(), int32(Record.size()));
    bWriteFailed = !UGameplayStatics::SaveDataToSlot(Bytes, SaveSlot, 0);
    if (bWriteFailed)
        UE_LOG(LogTemp, Warning, TEXT("Lore Coast crew save failed. Crew progress is available in this session."));
}

bool ACoastCrewDock::InDock() const
{
    return Driver.IsValid() && Driver->GetViewTarget() == this;
}

bool ACoastCrewDock::HasSix() const
{
    return Crew.HasFive() && ACoastCabCase::HasEarnedSix(SaveSlot);
}

bool ACoastCrewDock::CanAct(EAction Action) const
{
    if (!Driver.IsValid() || !Crew.HasShoreCrew()) return false;
    if (Action == EAction::Dock)
    {
        const auto* Pawn = Cast<ACoastViewPawn>(Driver->GetPawn());
        return Pawn && (InDock() || Driver->GetViewTarget() == Pawn) && !Pawn->IsFerryAnswerPlaying();
    }
    if (!InDock() || Travel < 1.f) return false;
    if (Action == EAction::Workshop) return Crew.IsWelcomed() && !IsQuayWorkshopOpen();
    if (IsQuayWorkshopOpen()) return false;
    if (Action == EAction::CabCase) return Crew.HasFive();
    switch (Action)
    {
    case EAction::BoardA:
    case EAction::BoardB:
    case EAction::BoardC: return Crew.CanBoard(static_cast<int>(Action));
    case EAction::Split: return Crew.CanSplit();
    case EAction::Mix: return Crew.CanMix();
    case EAction::Welcome: return Crew.CanWelcome();
    case EAction::Restart: return Crew.CanRestart();
    default: return false;
    }
}

void ACoastCrewDock::Act(EAction Action)
{
    if (!CanAct(Action)) return;
    if (Action == EAction::CabCase)
    {
        ACoastCabCase::Open(*this, SaveSlot);
        return;
    }
    if (Action == EAction::Workshop || (Action == EAction::Dock && InDock() && IsQuayWorkshopOpen()))
    {
        ToggleQuay();
        return;
    }
    if (Action == EAction::Dock)
    {
        AActor* Destination = InDock() ? static_cast<AActor*>(Driver->GetPawn()) : this;
        Driver->SetViewTarget(Destination);
        return;
    }
    switch (Action)
    {
    case EAction::BoardA:
    case EAction::BoardB:
    case EAction::BoardC:
        PivotParty = Crew.Groups()[static_cast<int>(Action)];
        Crew.Board(static_cast<int>(Action)); break;
    case EAction::Split: Crew.SplitThree(); break;
    case EAction::Mix: Crew.MixTwos(); break;
    case EAction::Welcome:
        if (Crew.WelcomeFive()) FiveGreetingAge = 0.f;
        break;
    case EAction::Restart: Crew.Restart(); break;
    default: return;
    }
    RefreshBoard(Action != EAction::Welcome || ShowingFive());
    SaveProgress();
}

FVector ACoastCrewDock::UnitTarget(int32 Id) const
{
    if (ShowingFive()) return FiveFeet + FVector(0, 0, (78.f + 80.f * Id) * FiveScale);
    if (Crew.Boarded() & (1u << Id))
    {
        const auto Seat = CoastFerryBench::ForId(Crew, Id);
        return FVector(Seat.X, Seat.Y, CoastFerryBench::SeatHeight);
    }
    // Keep the same left-to-right identity order as the five berth markers.
    // Within a party the blocks touch. Separate waiting parties have a visible gap.
    const auto Groups = Crew.Groups();
    const int32 Gaps = Groups[2] ? 2 : 1;
    float X = (4.f * 19.f + Gaps * 15.f) * .5f;
    for (int Slot = 0; Slot < 3; ++Slot)
    {
        const unsigned Group = Groups[Slot];
        const int Count = FCoastCrewPuzzle::Count(Group);
        if ((Group & (1u << Id)) && HasPassengerArt(Count))
        {
            const int Rank = FCoastCrewPuzzle::Count(Group & ((1u << Id) - 1u));
            const float WaitX = Count == 1 || Count == 3 ? -80.f : Slot == 0 ? 80.f : -26.f;
            const float Base = Count == 1 ? 78.f : 82.f;
            return FVector(WaitX, 15, (Base + 80.f * Rank) * FiveScale);
        }
        for (int32 Other = 0; Other < 5; ++Other)
        {
            if (!(Group & (1u << Other))) continue;
            if (Other == Id) return FVector(X, -18, 9.5f);
            X -= 19.f;
        }
        X -= 15.f;
    }
    return FVector::ZeroVector;
}

void ACoastCrewDock::LoadFiveStudy()
{
    const FString Stem = TEXT("/Game/Coast/Characters/Five/SM_CoastFive_Study01_");
    auto LoadPart = [&Stem](const TCHAR* Name) -> UStaticMesh*
    {
        const FString Package = Stem + Name;
        if (!FPackageName::DoesPackageExist(Package)) return nullptr;
        const FString Object = Package + TEXT(".") + FPackageName::GetShortName(Package);
        return LoadObject<UStaticMesh>(nullptr, *Object);
    };
    FiveCellMesh = LoadPart(TEXT("Cell"));
    auto* Glove = LoadPart(TEXT("RaisedGlove"));
    auto* Features = Glove ? LoadPart(TEXT("StationaryFeatures")) : nullptr;
    if (!Features)
    {
        Glove = nullptr;
        Features = LoadPart(TEXT("Features"));
    }
    FiveFeatures->SetStaticMesh(Features);
    FiveGlove->SetStaticMesh(Glove);
    if (Features)
    {
        // The outstretched glove spans the wider horizontal axis. The face and
        // palm project forward on the narrower one in the imported mesh.
        FBox Bounds = Features->GetBoundingBox();
        if (Glove) Bounds += Glove->GetBoundingBox();
        const FVector Extent = Bounds.GetExtent(), Center = Bounds.GetCenter();
        const FVector Forward = Extent.X < Extent.Y ? FVector(FMath::Sign(Center.X), 0, 0)
                                                   : FVector(0, FMath::Sign(Center.Y), 0);
        FiveFacing.Yaw = -90.0 - Forward.Rotation().Yaw;
    }
}

bool ACoastCrewDock::ShowingFive() const
{
    return Crew.IsWelcomed() && !IsQuayWorkshopOpen() && FiveCellMesh && FiveFeatures->GetStaticMesh();
}

void ACoastCrewDock::SetFivePresentation(bool Animate)
{
    const bool Formed = ShowingFive();
    // The passengers keep their faces while their own cells rise. The dock
    // settles into the single Five character at the end of the invitation.
    bPassengersBecomingFive = Formed && Animate && HasPassengerArt(1) && HasPassengerArt(2) && HasPassengerArt(3);
    bSeparatingFive = Animate && FiveCellMesh && Cells[0]->GetStaticMesh() == FiveCellMesh && !Formed;
    FiveFeatures->SetVisibility(Formed && !Animate, true);
    if (Formed)
    {
        FiveFeatures->SetRelativeLocationAndRotation(FiveFeet, FiveFacing);
        FiveFeatures->SetRelativeScale3D(FVector(FiveScale));
    }
    for (int32 I = 0; I < Cells.Num(); ++I)
    {
        if (bPassengersBecomingFive) break;
        auto* Cell = Cells[I].Get();
        auto* Mesh = Formed ? FiveCellMesh.Get() : PassengerCube.Get();
        if (!Formed && Cell->GetStaticMesh() == Mesh) continue;
        Cell->SetMaterial(0, nullptr);
        if (Cell->GetStaticMesh() != Mesh) Cell->SetStaticMesh(Mesh);
        Cell->SetVisibility(true);
        Cell->SetRelativeRotation(Formed ? FiveFacing : FRotator::ZeroRotator);
        Cell->SetRelativeScale3D(FVector(Formed ? FiveScale : .19f));
        if (!Formed) CoastDockFinish(Cell, I < 2 ? FLinearColor(.92f, .27f, .035f) : FLinearColor(1.f, .73f, .09f));
    }
    if (auto* Lens = FindComponentByClass<UCameraComponent>())
    {
        Lens->SetAspectRatio(Formed ? 4.f / 3.f : 16.f / 9.f);
        if (!IsQuayWorkshopOpen())
        {
            const bool Cast = HasPassengerArt(2) && HasPassengerArt(3);
            const FVector Eye = Formed ? FVector(1, -209, 75) : Cast ? FVector(3, -262, 85) : FVector(5, -191, 108);
            const FVector Aim = Formed ? FVector(-8, 2, 47) : Cast ? FVector(0, 7, 38) : FVector(0, 3, 5);
            if (Cast) Lens->SetAspectRatio(4.f / 3.f);
            Lens->SetRelativeLocationAndRotation(Eye, (Aim - Eye).Rotation());
        }
    }
}

void ACoastCrewDock::RefreshBoard(bool Animate)
{
    Travel = Animate ? 0.f : 1.f;
    SetFivePresentation(Animate);
    SetPassengerArt();
    RefreshFerryBench();
    if (!Animate) PivotParty = 0;
    if (IsQuayWorkshopOpen()) return;
    for (int32 I = 0; I < Cells.Num(); ++I)
    {
        StartPositions[I] = Cells[I]->GetRelativeLocation();
        if (!Animate) Cells[I]->SetRelativeLocation(UnitTarget(I));

    }
    if (!Animate) PosePassengers(1.f);
    bGatheringPassengers = false;
    if (Animate && !bSeparatingFive)
        for (int32 I = 1; I < 5; ++I)
            if (FVector::Dist2D(UnitTarget(I), UnitTarget(I - 1)) < 1.f &&
                FVector::Dist2D(StartPositions[I], StartPositions[I - 1]) > 18.f)
                bGatheringPassengers = true;
    const auto Parties = Crew.Groups();
    for (int32 Slot = 0; Slot < Numerals.Num(); ++Slot)
    {
        auto* Number = Numerals[Slot].Get();
        const unsigned Party = Parties[Slot];
        if (!Party) { Number->SetVisibility(false); continue; }
        FVector Center = FVector::ZeroVector;
        for (int32 I = 0; I < 5; ++I)
            if (Party & (1u << I)) Center += UnitTarget(I);
        Center /= double(FCoastCrewPuzzle::Count(Party));
        Number->SetRelativeLocation(Center + FVector(0, 0, 16));
        Number->SetText(FText::AsNumber(FCoastCrewPuzzle::Count(Party)));
        Number->SetVisibility(!Animate && !Crew.IsWelcomed() && !HasPassengerArt(FCoastCrewPuzzle::Count(Party)));
    }
    if (Crew.IsWelcomed() && !ShowingFive())
    {
        Numerals[0]->SetRelativeLocation(FVector(0, 2, 31));
        Numerals[0]->SetText(FText::AsNumber(5));
        Numerals[0]->SetVisibility(true);
    }
}

void ACoastCrewDock::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Driver.IsValid())
    {
        auto* Local = GetWorld()->GetFirstPlayerController();
        if (Local && Local->IsLocalController())
        {
            Driver = Local;
            EnableInput(Local);
            const TPair<FKey, EAction> Keys[] = {{EKeys::One, EAction::BoardA}, {EKeys::Two, EAction::BoardB},
                {EKeys::Three, EAction::BoardC}, {EKeys::R, EAction::Split}, {EKeys::M, EAction::Mix},
                {EKeys::Enter, EAction::Welcome}, {EKeys::T, EAction::Restart}, {EKeys::B, EAction::Dock},
                {EKeys::U, EAction::Workshop}, {EKeys::G, EAction::CabCase}};
            for (const auto& Key : Keys)
            {
                FInputKeyBinding Binding(FInputChord(Key.Key), IE_Pressed);
                Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this, &ACoastCrewDock::Act, Key.Value);
                Binding.bConsumeInput = false;
                InputComponent->KeyBindings.Add(MoveTemp(Binding));
            }
            BindQuayKeys();
            AddControls();
        }
    }
    if (!Crew.HasShoreCrew() && Signal.IsValid() && Signal->IsSignalSolved())
    {
        Crew.EarnShoreCrew();
        SetActorHiddenInGame(false);
        SaveProgress();
    }
    TickFiveGreeting(DeltaSeconds);
    if (IsQuayWorkshopOpen()) { TickQuay(DeltaSeconds); return; }
    if (Travel >= 1.f) return;
    const bool Stacking = ShowingFive() || bSeparatingFive;
    Travel = FMath::Min(1.f, Travel + DeltaSeconds / (Stacking || PivotParty ? .92f : TransitSeconds));
    const float T = FMath::SmoothStep(0.f, 1.f, Travel);
    for (int32 I = 0; I < Cells.Num(); ++I)
    {
        const FVector End = UnitTarget(I);
        FVector At = FMath::Lerp(StartPositions[I], End, T);
        if (Stacking || HasPassengerArt(2))
        {
            // Keep all five bodies resolved. Raise into their own tiers before
            // moving them inward, and move them apart before lowering on replay.
            const float First = FMath::SmoothStep(0.f, .5f, Travel);
            const float Second = FMath::SmoothStep(.5f, 1.f, Travel);
            const bool LiftFirst = ShowingFive() || bGatheringPassengers;
            At = FMath::Lerp(StartPositions[I], End, LiftFirst ? Second : First);
            At.Z = FMath::Lerp(StartPositions[I].Z, End.Z, LiftFirst ? First : Second);
        }
        else if (StartPositions[I].Y != End.Y) At.Z += 10.f * FMath::Sin(PI * T);
        if ((PivotParty & (1u << I)) && HasPassengerArt(FCoastCrewPuzzle::Count(PivotParty)))
            At = BoardingPoint(I, T);
        Cells[I]->SetRelativeLocation(At);
    }
    PosePassengers(Travel);
    if (Travel >= 1.f) RefreshBoard(false);
}

FText ACoastCrewDock::Label(EAction Action) const
{
    const int Slot = static_cast<int>(Action);
    if (Slot < 3)
    {
        const auto Groups = Crew.Groups();
        if (Groups[2] && Slot < 2)
            return Slot == 0 ? LOCTEXT("LeftTwo", "Board left 2") : LOCTEXT("RightTwo", "Board middle 2");
        return FText::Format(LOCTEXT("BoardParty", "Board {0}"), FText::AsNumber(FCoastCrewPuzzle::Count(Groups[Slot])));
    }
    switch (Action)
    {
    case EAction::Split: return LOCTEXT("Split", "Split 3");
    case EAction::Mix: return LOCTEXT("Mix", "Mix 2 + 2");
    case EAction::Welcome: return LOCTEXT("Welcome", "Welcome Five");
    case EAction::Restart: return LOCTEXT("Reboard", "Start again");
    case EAction::CabCase: return LOCTEXT("CabStand", "Visit the cab stand");
    case EAction::Workshop: return LOCTEXT("OpenWorkshop", "Make a postcard with Five");
    case EAction::Dock: if (InDock() && IsQuayWorkshopOpen()) return LOCTEXT("BackToBerth", "Back to boarding dock");
        break;
    default: break;
    }
    return InDock() ? LOCTEXT("Return", "Back to lantern") : LOCTEXT("Dock", "Boarding dock");
}

FText ACoastCrewDock::Objective() const
{
    if (Crew.IsWelcomed()) return LOCTEXT("Friends", "Crew • One, Two, Three and Five. All five places filled!");
    if (Crew.CanWelcome()) return LOCTEXT("Full", "All five places are full. Welcome Five to the crew!");
    const int Count = FCoastCrewPuzzle::Count(Crew.Boarded());
    return FText::Format(Crew.HasFive() ? LOCTEXT("Replay", "Crew • One, Two, Three, Five   |   {0} ashore + {1} aboard = 5") :
        LOCTEXT("Waiting", "Crew • One, Two, Three   |   {0} ashore + {1} aboard = 5"),
        FText::AsNumber(5 - Count), FText::AsNumber(Count));
}

void ACoastCrewDock::AddControls()
{
    auto* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport) return;
    auto Button = [this](EAction Action)
    {
        return SNew(SBox).MinDesiredWidth(88).MinDesiredHeight(48).Padding(3)
            .Visibility_Lambda([this, Action]
            {
                return CanAct(Action) ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
            })
            [
                SNew(SButton).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
                .ContentPadding(FMargin(9, 5))
                .Text_Lambda([this, Action] { return Label(Action); })
                .OnClicked_Lambda([this, Action] { Act(Action); return FReply::Handled(); })
            ];
    };
    const auto Row = SNew(SHorizontalBox);
    for (EAction Action : {EAction::BoardA, EAction::BoardB, EAction::BoardC, EAction::Split, EAction::Mix, EAction::Welcome, EAction::Workshop, EAction::CabCase, EAction::Restart})
        Row->AddSlot().AutoWidth()[Button(Action)];
    Panel = SNew(SSafeZone).Visibility(EVisibility::SelfHitTestInvisible).Padding(12)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Button(EAction::Dock)]
            + SVerticalBox::Slot().FillHeight(1.f)[SNullWidget::NullWidget]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
            [
                SNew(SBorder)
                .Visibility_Lambda([this] { return InDock() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(.012f,.055f,.063f,.96f)).Padding(FMargin(12, 8))
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                    [
                        SNew(STextBlock)
                        .Visibility_Lambda([this] { return bWriteFailed || bUnreadableSave ? EVisibility::Visible : EVisibility::Collapsed; })
                        .Text(LOCTEXT("NoSave", "Progress is available this visit. Saving is unavailable."))
                        .ColorAndOpacity(FLinearColor(1.f,.75f,.3f))
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                    [
                        SNew(STextBlock).Text_Lambda([this]{ return Objective(); })
                        .Visibility_Lambda([this]{ return IsQuayWorkshopOpen() ? EVisibility::Collapsed : EVisibility::Visible; })
                        .ColorAndOpacity(FLinearColor(.98f,.94f,.81f))
                        .Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Row]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[QuayControls()]
                ]
            ]
        ];
    Viewport->AddViewportWidgetContent(Panel.ToSharedRef(), 2);
}

void ACoastCrewDock::EndPlay(const EEndPlayReason::Type Reason)
{
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.RemoveAll(this);
    if (bQuayWriteFailed) SaveQuay();
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();
    if (bWriteFailed) SaveProgress();
    Super::EndPlay(Reason);
}

#undef LOCTEXT_NAMESPACE
