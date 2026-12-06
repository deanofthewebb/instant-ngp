#include "CoastLookout.h"
#include "CoastCabJourney.h"
#include "CoastDockFinish.h"
#include "CoastExplorerComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"
#include "Widgets/SWidget.h"

#define LOCTEXT_NAMESPACE "CoastLookout"
namespace
{
using View=FCoastLookoutWalk::EView;
const FVector LightFoot(12840.,-2680.,-53.);
const FVector BoatCabin(2900.+7.*1620.-16.,-2250.-470.*std::sin(7.*.83)-265.,45.);
}
ACoastLookout::ACoastLookout()
{
    Tags.Add(TEXT("CoastExcursion"));
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Quayside")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Walking camera"));
    Lens->SetupAttachment(GetRootComponent());Lens->SetConstraintAspectRatio(false);
    Lens->bOverrideAspectRatioAxisConstraint=true;Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainYFOV);Lens->SetFieldOfView(61.);
    Walker=CreateDefaultSubobject<UCoastExplorerComponent>(TEXT("Walking performer"));
    Walker->SetupAttachment(GetRootComponent());
    Buoy=CreateDefaultSubobject<UAudioComponent>(TEXT("Offshore buoy call"));
    Buoy->SetupAttachment(GetRootComponent());Buoy->bAutoActivate=false;
    Buoy->bAllowSpatialization=true;Buoy->bOverrideAttenuation=true;
    Buoy->AttenuationOverrides.bAttenuate=true;Buoy->AttenuationOverrides.bSpatialize=true;
    Buoy->AttenuationOverrides.AttenuationShapeExtents=FVector(3200,0,0);
    Buoy->AttenuationOverrides.FalloffDistance=2400.;
}
void ACoastLookout::BuildHarborLight(ACoastCabJourney& Ride)
{
    auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Roof=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone"));
    if (!Cylinder || !Roof) return;
    const FColor Chalk(223,210,179), Teal(49,116,115), Brick(162,71,51), LensGold(248,202,130);
    auto Turned=[&](UStaticMesh* Shape,FVector Offset,FVector Size,FColor Color,float Glow=0.f)
    {
        auto* Part=NewObject<UStaticMeshComponent>(&Ride);
        Ride.AddInstanceComponent(Part);Part->SetupAttachment(Ride.GetRootComponent());Part->SetStaticMesh(Shape);
        Part->SetRelativeLocation(LightFoot+Offset);Part->SetRelativeScale3D(Size*.01);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetCanEverAffectNavigation(false);
        CoastDockFinish(Part,FLinearColor(Color),.57f,.14f,Glow);Part->RegisterComponent();
    };
    Turned(Cylinder,{0,0,19},{202,202,49},Chalk);
    Turned(Cylinder,{0,0,94},{108,108,122},Teal);
    Turned(Cylinder,{0,0,172},{96,96,36},Chalk);
    Turned(Cylinder,{0,0,239},{89,89,104},Brick);
    Turned(Cylinder,{0,0,295},{142,142,16},Teal);
    Turned(Cylinder,{0,0,332},{41,41,54},LensGold,1.f);
    for (int I=0;I<6;++I)
    {
        const double Angle=I*UE_DOUBLE_PI/3.;
        Turned(Cylinder,{43.*std::cos(Angle),43.*std::sin(Angle),336},{5,5,66},Teal);
    }
    Turned(Roof,{0,0,389},{134,134,42},Brick);
}
bool ACoastLookout::StepOut(ACoastCabJourney& Ride)
{
    auto* PC=Ride.GetWorld()->GetFirstPlayerController();
    if (!PC || PC->GetViewTarget()!=&Ride || Ride.Route.Stop!=FCoastCabRoute::EStop::Lookout) return false;
    TActorIterator<ACoastLookout> Found(Ride.GetWorld());
    auto* Stop=Found ? *Found : Ride.GetWorld()->SpawnActor<ACoastLookout>();
    if (!Stop) return false;
    Stop->Open(Ride);return true;
}
void ACoastLookout::Open(ACoastCabJourney& Ride)
{
    Cab=&Ride;Driver=Ride.Driver;Slot=Ride.Slot+TEXT("_Lookout");
    Walk=FCoastLookoutWalk(Ride.Route.X-FCoastCabRoute::Lookout,Ride.Route.Lane);
    bReadOnly=false;bSaveFailed=false;Last={};Held=FVector2D::ZeroVector;LineTime=0.f;
    Load();SetActorTransform(Ride.GetActorTransform());
    // The currently playing pawn already selected and authorized this local role.
    // The shared first-person version needs no optional character assets.
    const APawn* Pawn=Driver->GetPawn();
    const auto* Lead=Pawn ? Pawn->FindComponentByClass<UCoastExplorerComponent>() : nullptr;
    Walker->SetVisibility(Lead && Lead->HasRole() && Walker->LoadRole(Lead->ActiveRoleKey()));
    const FVector Feet=FootLocation(Walk.Feet);
    Walker->SetWorldLocation(Feet);Walker->SetWorldRotation(FRotator(0,GetActorRotation().Yaw-Walk.Yaw-90.,0));
    bRoleVisible=Walker->IsVisible()&&Walker->HasRole();
    if (!bToolsBuilt) BuildInstruments();
    SetActorHiddenInGame(false);SetActorTickEnabled(true);Driver->SetViewTarget(this);
    if (!Panel.IsValid())
    {
        AddControls();FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this,&ACoastLookout::Pause);
        FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this,&ACoastLookout::Pause);
    }
    UpdateCamera();
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (FParse::Param(FCommandLine::Get(),TEXT("LoreCoastCabReview"))) {ReviewBeat=0;ReviewAge=0.f;ReviewTotal=0.f;}
#endif
}
bool ACoastLookout::Current() const { return Driver.IsValid() && Driver->GetViewTarget()==this && Cab.IsValid(); }
void ACoastLookout::HoldMove(float Ahead,float Right) { if (Current()) Held=FVector2D(Ahead,Right).GetClampedToMaxSize(1.); }
void ACoastLookout::DragLook(float Across,float Up) {if (Current()) Walk.Look(-Across,Up);}
FVector ACoastLookout::FootLocation(FCoastLookoutWalk::FPlace P) const
{
    const double X=FCoastCabRoute::Lookout+P.Along;
    const auto R=FCoastCabRoute::ERoad::Unchosen;
    const double S=FCoastCabRoute::Slope(X,R);
    const FVector Across=FVector(-S,1,0).GetSafeNormal();
    const double Deck=FMath::GetMappedRangeValueClamped(FVector2D(410,650),FVector2D(1,16),P.Seaward);
    return GetActorTransform().TransformPosition(FVector(X,FCoastCabRoute::Center(X,R),Deck)-Across*P.Seaward);
}
FVector ACoastLookout::Landmark(View Kind) const
{
    return GetActorTransform().TransformPosition(Kind==View::HarborLight ? LightFoot+FVector(0,0,332) : BoatCabin);
}
View ACoastLookout::InSight() const
{
    if (!Walk.AtRail()) return View::None;
    for (View V:{View::HarborLight,View::CabinBoat})
    {
        const FVector Delta=Landmark(V)-Lens->GetComponentLocation();
        if (FVector::DotProduct(Delta.GetSafeNormal(),Lens->GetForwardVector())>=.980)
            return V;
    }
    return View::None;
}
void ACoastLookout::UpdateCamera()
{
    const FVector Feet=FootLocation(Walk.Feet);
    const double Angle=Walk.Yaw*UE_DOUBLE_PI/180.;
    const auto AlongNext=FootLocation({Walk.Feet.Along+1.,Walk.Feet.Seaward});
    const FVector Along=(AlongNext-Feet).GetSafeNormal2D();
    const FVector Sea(Along.Y,-Along.X,0);
    const FVector Forward=Along*std::cos(Angle)+Sea*std::sin(Angle);
    const bool HasWalker=bRoleVisible && Instrument==EInstrument::Away;
    const double EyeHeight=bRoleVisible ? FMath::Clamp(Walker->Bounds.BoxExtent.Z*1.69,117.,164.) : 137.;
    const FVector Eye=HasWalker ? Feet-Forward*172.+FVector::UpVector*(EyeHeight+43.) : Feet+FVector::UpVector*EyeHeight;
    auto Facing=Forward.Rotation();Facing.Pitch=Walk.Pitch-(HasWalker?8.:0.);
    const float Raise=FMath::SmoothStep(0.f,.57f,ToolAge);
    Lens->SetFieldOfView(Instrument==EInstrument::Away?61.f:FMath::Lerp(61.f,49.f,Raise));
    Lens->SetWorldLocationAndRotation(Instrument==EInstrument::Away?Eye:FMath::Lerp(BeforeInsert,Eye,double(Raise)),Facing);
}
void ACoastLookout::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!Current()) return;
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (ReviewBeat>=0) {Review(Dt); if (!Current()) return;}
#endif
    auto& PC=*Driver.Get();
    if (PC.WasInputKeyJustPressed(EKeys::Escape)) {Leave(true);return;}
    const double Forward=Held.X+int(PC.IsInputKeyDown(EKeys::W)||PC.IsInputKeyDown(EKeys::Up))-int(PC.IsInputKeyDown(EKeys::S)||PC.IsInputKeyDown(EKeys::Down));
    const double Right=Held.Y+int(PC.IsInputKeyDown(EKeys::D))-int(PC.IsInputKeyDown(EKeys::A));
    DragLook((int(PC.IsInputKeyDown(EKeys::Right))-int(PC.IsInputKeyDown(EKeys::Left)))*94.f*Dt,0);
    if (Instrument!=EInstrument::Away && PC.WasInputKeyJustPressed(EKeys::F)) Stow();
    const FVector Start=FootLocation(Walk.Feet);
    if (Instrument==EInstrument::Away) Walk.Step(Dt,Forward,Right);
    const FVector Feet=FootLocation(Walk.Feet);
    Walker->SetWorldLocation(Feet);Walker->MoveBy(FVector2D(Feet-Start));UpdateCamera();PresentInstrument(Dt);
    if (PC.WasInputKeyJustPressed(EKeys::E)) {Use();if (!Current()) return;}
    LineTime=FMath::Max(0.f,LineTime-Dt);SaveClock+=Dt;
    if (SaveClock>2.5f) {SaveClock=0.f;Save();}
}
void ACoastLookout::Use()
{
    if (!Current()) return;
    if (Instrument!=EInstrument::Away)
    {
        if (InstrumentReady() && AfterKeep<0.)
        {
            Keep(Instrument==EInstrument::Fold?View::CabinBoat:View::HarborLight);
            AfterKeep=1.25f;
        }
        return;
    }
    if (Walk.AtCab()) {Leave(false);return;}
    const auto V=InSight();
    if (V!=View::None && !StartInstrument(V)) Keep(V);
}
void ACoastLookout::Keep(View V)
{
    if (!Walk.Notice(V)) return;
    Spoken=V==View::HarborLight ? LOCTEXT("Lamp","The little harbor light marks the way through the inlet.") :
        LOCTEXT("Boat","From the rail, the cabin windows look like the two windows in Five’s folded ferry.");
    LineTime=4.f;Save();
}
void ACoastLookout::Leave(bool BackToCase)
{
    if (!Current()) return;
    Stow();Pause();Walker->SetVisibility(false);SetActorHiddenInGame(true);SetActorTickEnabled(false);
    Driver->SetViewTarget(Cab.Get());
    if (BackToCase) Cab->Leave();
}
void ACoastLookout::Pause() { Held=FVector2D::ZeroVector;Save(); }
void ACoastLookout::Save()
{
    if (bReadOnly || Slot.IsEmpty()) return;
    const auto Record=Walk.Encode();if(Last==Record && !bSaveFailed) return;
    TArray<uint8> Data;Data.Append(Record.data(),int32(Record.size()));
    bSaveFailed=!UGameplayStatics::SaveDataToSlot(Data,Slot,0);if (!bSaveFailed) Last=Record;
}
void ACoastLookout::Load()
{
    if (!UGameplayStatics::DoesSaveGameExist(Slot,0)) return;
    TArray<uint8> Data;
    if (!UGameplayStatics::LoadDataFromSlot(Data,Slot,0) || Data.Num()!=int32(Last.size())) {bReadOnly=true;return;}
    FMemory::Memcpy(Last.data(),Data.GetData(),Last.size());
    if (!Walk.Restore(Last))
    {
        // A different stopping position starts at its own door. Keep malformed
        // or future records intact if they cannot even be read at their stored door.
        const double Along=Last[4]+256*Last[5]-8192, Across=Last[6]+256*Last[7]-8192;
        FCoastLookoutWalk Stored(Along,143.-Across);
        bReadOnly=!Stored.Restore(Last);
        Last={};
    }
}
void ACoastLookout::EndPlay(const EEndPlayReason::Type Why)
{
    if (Current()) Pause();
    FCoreDelegates::ApplicationWillDeactivateDelegate.RemoveAll(this);
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.RemoveAll(this);
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Why);
}
#undef LOCTEXT_NAMESPACE
