#include "CoastCrewDock.h"

#include "Camera/CameraComponent.h"
#include "CoastGameMode.h"
#include "CoastNumberEncounter.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Guid.h"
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

namespace
{
constexpr float SeatSpacing = 32.f;
constexpr float TransitSeconds = .53f;
const FLinearColor SeaGlass(.12f, .78f, .60f);
const FLinearColor Brass(.90f, .56f, .17f);

void Tint(UStaticMeshComponent* Part, FLinearColor Color)
{
    auto* Material = Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0));
    if (!Material) Material = Part->CreateDynamicMaterialInstance(0);
    if (Material) Material->SetVectorParameterValue(TEXT("Color"), Color);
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
    // Automated coverage of the first encounter uses a fresh world and cannot earn player progress.
    if (GetNetMode() == NM_DedicatedServer || FParse::Param(FCommandLine::Get(), TEXT("LoreCoastReview")))
    {
        SetActorHiddenInGame(true);
        SetActorTickEnabled(false);
        return;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("LoreCoastCrewReview")))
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
    LoadProgress();
    SetActorHiddenInGame(!Crew.HasShoreCrew());
    for (int32 I = 0; I < Cells.Num(); ++I)
        Tint(Cells[I], I < 2 ? FLinearColor(.92f, .27f, .035f) : FLinearColor(1.f, .73f, .09f));
    RefreshBoard(false);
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

bool ACoastCrewDock::CanAct(EAction Action) const
{
    if (!Driver.IsValid() || !Crew.HasShoreCrew()) return false;
    if (Action == EAction::Dock)
    {
        const auto* Pawn = Cast<ACoastViewPawn>(Driver->GetPawn());
        return Pawn && (InDock() || Driver->GetViewTarget() == Pawn) && !Pawn->IsFerryAnswerPlaying();
    }
    if (!InDock() || Travel < 1.f) return false;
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
    case EAction::BoardC: Crew.Board(static_cast<int>(Action)); break;
    case EAction::Split: Crew.SplitThree(); break;
    case EAction::Mix: Crew.MixTwos(); break;
    case EAction::Welcome: Crew.WelcomeFive(); break;
    case EAction::Restart: Crew.Restart(); break;
    default: return;
    }
    RefreshBoard(Action != EAction::Welcome);
    SaveProgress();
}

FVector ACoastCrewDock::UnitTarget(int32 Id) const
{
    if (Crew.Boarded() & (1u << Id)) return FVector((2 - Id) * SeatSpacing, 2, 12);
    // Keep the same left-to-right identity order as the five berth markers.
    // Within a party the blocks touch. Separate waiting parties have a visible gap.
    const auto Groups = Crew.Groups();
    const int32 Gaps = Groups[2] ? 2 : 1;
    float X = (4.f * 19.f + Gaps * 15.f) * .5f;
    for (unsigned Group : Groups)
    {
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

void ACoastCrewDock::RefreshBoard(bool Animate)
{
    Travel = Animate ? 0.f : 1.f;
    for (int32 I = 0; I < Cells.Num(); ++I)
    {
        StartPositions[I] = Cells[I]->GetRelativeLocation();
        if (!Animate) Cells[I]->SetRelativeLocation(UnitTarget(I));
        Tint(Lamps[I], Crew.IsWelcomed() ? Brass :
            (Crew.Boarded() & (1u << I)) ? SeaGlass : FLinearColor(.055f, .22f, .22f));
    }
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
        Number->SetVisibility(!Animate && !Crew.IsWelcomed());
    }
    if (Crew.IsWelcomed())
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
                {EKeys::Enter, EAction::Welcome}, {EKeys::T, EAction::Restart}, {EKeys::B, EAction::Dock}};
            for (const auto& Key : Keys)
            {
                FInputKeyBinding Binding(FInputChord(Key.Key), IE_Pressed);
                Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this, &ACoastCrewDock::Act, Key.Value);
                Binding.bConsumeInput = false;
                InputComponent->KeyBindings.Add(MoveTemp(Binding));
            }
            AddControls();
        }
    }
    if (!Crew.HasShoreCrew() && Signal.IsValid() && Signal->IsSignalSolved())
    {
        Crew.EarnShoreCrew();
        SetActorHiddenInGame(false);
        SaveProgress();
    }
    if (Travel >= 1.f) return;
    Travel = FMath::Min(1.f, Travel + DeltaSeconds / TransitSeconds);
    const float T = FMath::SmoothStep(0.f, 1.f, Travel);
    for (int32 I = 0; I < Cells.Num(); ++I)
    {
        const FVector End = UnitTarget(I);
        FVector At = FMath::Lerp(StartPositions[I], End, T);
        if (StartPositions[I].Y != End.Y) At.Z += 10.f * FMath::Sin(PI * T);
        Cells[I]->SetRelativeLocation(At);
    }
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
    default: return InDock() ? LOCTEXT("Return", "Back to lantern") : LOCTEXT("Dock", "Boarding dock");
    }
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
    for (EAction Action : {EAction::BoardA, EAction::BoardB, EAction::BoardC, EAction::Split, EAction::Mix, EAction::Welcome, EAction::Restart})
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
                        .ColorAndOpacity(FLinearColor(.98f,.94f,.81f))
                        .Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Row]
                ]
            ]
        ];
    Viewport->AddViewportWidgetContent(Panel.ToSharedRef(), 2);
}

void ACoastCrewDock::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();
    if (bWriteFailed) SaveProgress();
    Super::EndPlay(Reason);
}

#undef LOCTEXT_NAMESPACE
