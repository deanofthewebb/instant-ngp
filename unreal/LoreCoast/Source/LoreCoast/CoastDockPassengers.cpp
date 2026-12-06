#include "CoastDockPassengers.h"
#include "CoastCrewDock.h"
#include "CoastFerryBench.h"
#include "CoastDockFinish.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"

namespace
{
constexpr float ArtScale = 19.f / 80.f;

UStaticMesh* PassengerPart(const FString& Role, const FString& Suffix)
{
    const FString Name = TEXT("SM_Coast") + Role + TEXT("_Dock_") + Suffix;
    const FString Package = TEXT("/Game/Coast/Characters/") + Role + TEXT("/") + Name;
    return FPackageName::DoesPackageExist(Package) ? LoadObject<UStaticMesh>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
}
}

void ACoastCrewDock::LoadPassengerArt()
{
    PassengerSkins.SetNum(4);
    const TCHAR* Names[] = {TEXT(""), TEXT("One"), TEXT("Two"), TEXT("Three")};
    for (int32 Count = 1; Count <= 3; ++Count)
    {
        auto& Skin = PassengerSkins[Count];
        Skin.Body = PassengerPart(Names[Count], TEXT("Cell"));
        Skin.Feet = PassengerPart(Names[Count], TEXT("Feet"));
        Skin.Arms.Add(PassengerPart(Names[Count], TEXT("ArmNeg")));
        Skin.Arms.Add(PassengerPart(Names[Count], TEXT("ArmPos")));
        Skin.Ready = Skin.Body && Skin.Feet && Skin.Arms[0] && Skin.Arms[1];
        for (int32 Rank = 0; Rank < Count; ++Rank)
        {
            // Three's bottom cell carries her legs only; both arms and all three buttons belong on the middle tier.
            const bool HasDetail = Count == 1 || Rank != 0;
            auto* Mesh = HasDetail ? PassengerPart(Names[Count], FString::Printf(TEXT("Tier%d"), Rank)) : nullptr;
            Skin.Tiers.Add(Mesh);
            if (HasDetail && !Mesh) Skin.Ready = false;
        }
    }
    for (int32 Id = 0; Id < Cells.Num(); ++Id)
    {
        auto Make = [this, Id](const TCHAR* Kind)
        {
            auto* Piece = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("Passenger%s%d"), Kind, Id));
            AddInstanceComponent(Piece);
            Piece->SetupAttachment(Cells[Id]);
            Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Piece->SetCanEverAffectNavigation(false);
            Piece->SetVisibility(false);
            Piece->RegisterComponent();
            return Piece;
        };
        PassengerDetails.Add(Make(TEXT("Features")));
        PassengerFeet.Add(Make(TEXT("Feet")));
        PassengerArms.Add(Make(TEXT("ArmNegative")));
        PassengerArms.Add(Make(TEXT("ArmPositive")));
    }
}

bool ACoastCrewDock::HasPassengerArt(int32 Count) const
{
    return PassengerSkins.IsValidIndex(Count) && PassengerSkins[Count].Ready;
}

void ACoastCrewDock::SetPassengerArt()
{
    if (PassengerDetails.Num() != 5 || bPassengersBecomingFive) return;
    const bool Show = !Crew.IsWelcomed() && !IsQuayWorkshopOpen();
    for (unsigned Party : Crew.Groups())
    {
        const int32 Count = FCoastCrewPuzzle::Count(Party);
        const auto* Skin = Show && HasPassengerArt(Count) ? &PassengerSkins[Count] : nullptr;
        int32 Rank = 0;
        for (int32 Id = 0; Id < 5; ++Id)
        {
            if (!(Party & (1u << Id))) continue;
            FromSeat[Id] = Seated[Id];
            FromTilt[Id] = CellTilt[Id];
            if (Skin)
            {
                Cells[Id]->SetMaterial(0, nullptr);
                Cells[Id]->SetStaticMesh(Skin->Body);
                Cells[Id]->SetRelativeScale3D(FVector(ArtScale));
                Cells[Id]->SetRelativeRotation(FiveFacing);
            }
            auto* Detail = PassengerDetails[Id].Get();
            auto* Feet = PassengerFeet[Id].Get();
            Detail->SetStaticMesh(Skin ? Skin->Tiers[Rank].Get() : nullptr);
            Feet->SetStaticMesh(Skin && !Rank ? Skin->Feet.Get() : nullptr);
            Detail->SetVisibility(Detail->GetStaticMesh() != nullptr);
            Feet->SetVisibility(Feet->GetStaticMesh() != nullptr);
            const int ArmRank = Count == 3 ? 1 : 0;
            for (int Side = 0; Side < 2; ++Side)
            {
                auto* Arm = PassengerArms[Id * 2 + Side].Get();
                Arm->SetStaticMesh(Skin && Rank == ArmRank ? Skin->Arms[Side].Get() : nullptr);
                Arm->SetVisibility(Arm->GetStaticMesh() != nullptr);
            }
            ++Rank;
        }
    }
    PosePassengers(Travel);
}

void ACoastCrewDock::PosePassengers(float Progress)
{
    if (PassengerFeet.Num() != 5 || (Crew.IsWelcomed() && !bPassengersBecomingFive)) return;
    const FVector Axis = FiveFacing.UnrotateVector(FVector::XAxisVector);
    const FVector Front = FiveFacing.UnrotateVector(FVector(0, -1, 0));
    const float Weight = bPassengersBecomingFive ? 1.f - FMath::SmoothStep(.72f, 1.f, Progress) : 1.f;
    for (int32 Id = 0; Id < 5; ++Id)
    {
        const bool OnSeat = (Crew.Boarded() & (1u << Id)) != 0;
        const float Move = FMath::SmoothStep(0.f, 1.f, Progress);
        Seated[Id] = FMath::Lerp(FromSeat[Id], OnSeat ? 1.f : 0.f, Move);
        const int Run = CoastFerryBench::ForId(Crew, Id).Run;
        const float Direction = Run == 1 ? 1.f : -1.f;
        CellTilt[Id] = FMath::Lerp(FromTilt[Id], OnSeat && !Crew.IsWelcomed() ? Direction*90.f : 0.f, Move);
        auto* Cell = Cells[Id].Get();
        const FQuat Tilt(FVector::YAxisVector, FMath::DegreesToRadians(CellTilt[Id]));
        const FQuat Facing = FiveFacing.Quaternion();
        if (!bPassengersBecomingFive && Cell->GetStaticMesh() == PassengerCube) continue;
        Cell->SetRelativeRotation(Tilt * Facing);
        const FQuat Upright = Facing.Inverse() * Tilt.Inverse() * Facing;
        auto* Foot = PassengerFeet[Id].Get();
        Foot->SetRelativeLocationAndRotation(Upright.RotateVector(FVector(0, 0, -40.f + 13.2f * Seated[Id]) + Front * (18.f * Seated[Id])),
            Upright * FQuat(Axis, FMath::DegreesToRadians(-90.f * Seated[Id])));
        Foot->SetRelativeScale3D(FVector(Weight));
        PassengerDetails[Id]->SetRelativeRotation(Upright);
        PassengerDetails[Id]->SetRelativeScale3D(FVector(Weight));
        // The face and numberling stay upright. Each separate authored arm follows
        // its outside socket as the same tiers pivot from a column into a row.
        for (int Side=0; Side<2; ++Side)
        {
            auto* Arm=PassengerArms[Id*2+Side].Get();
            const UStaticMesh* Mesh = Arm->GetStaticMesh();
            if (!Mesh) continue;
            const float XSide=FMath::Sign(Facing.RotateVector(Mesh->GetBoundingBox().GetCenter()).X);
            int Edge=Id;
            for (unsigned Group : Crew.Groups())
                if (Group & (1u<<Id))
                    for (int Other=0; Other<5; ++Other)
                        if ((Group & (1u<<Other)) && XSide*(Cells[Other]->GetRelativeLocation().X-Cells[Edge]->GetRelativeLocation().X)>.01)
                            Edge=Other;
            const FVector Here=Cell->GetRelativeLocation();
            const FVector Span=Cells[Edge]->GetRelativeLocation()-Here;
            const FVector Socket(XSide*8.9,0,0);
            const FQuat Tuck(FVector::ZAxisVector,FMath::DegreesToRadians(-XSide*64.f*Seated[Id]));
            const FVector Shift=FVector(Span.X,Span.Y*Seated[Id],Span.Z*Seated[Id])+Socket-Tuck.RotateVector(Socket);
            const FQuat CellRotation=Cell->GetRelativeRotation().Quaternion();
            Arm->SetRelativeLocationAndRotation(CellRotation.UnrotateVector(Shift)/ArtScale,CellRotation.Inverse()*Tuck*Facing);
            Arm->SetRelativeScale3D(FVector(Weight));
        }
    }
}

bool ACoastCrewDock::CheckPassengers(FString& Error) const
{
    if (PassengerFeet.Num() != 5 || PassengerDetails.Num() != 5) { Error = TEXT("Dock passenger art not initialized."); return false; }
    for (unsigned Party : Crew.Groups())
    {
        const int32 Count = FCoastCrewPuzzle::Count(Party);
        const bool Draw = !Crew.IsWelcomed() && Count >= 1 && Count <= 3;
        if (Draw && !HasPassengerArt(Count)) { Error = TEXT("A reviewed passenger's body, head or feet are missing."); return false; }
        int32 Rank = 0;
        for (int32 Id = 0; Id < 5; ++Id)
        {
            if (!(Party & (1u << Id))) continue;
            const auto* Face = PassengerDetails[Id].Get();
            const auto* Foot = PassengerFeet[Id].Get();
            const bool Detail = Draw && (Count == 1 || Rank != 0);
            if ((Draw && Cells[Id]->GetStaticMesh() != PassengerSkins[Count].Body.Get()) ||
                Face->IsVisible() != Detail || Foot->IsVisible() != (Draw && Rank == 0) ||
                (Detail && (Face->GetStaticMesh() != PassengerSkins[Count].Tiers[Rank].Get() || !Face->IsRegistered())) ||
                Face->GetAttachParent() != Cells[Id] || Foot->GetAttachParent() != Cells[Id] ||
                (Draw && Rank == 0 && (!Foot->IsRegistered() || Foot->GetStaticMesh() != PassengerSkins[Count].Feet.Get())))
            { Error = FString::Printf(TEXT("The body, face or feet of passenger ID %d did not match its party."), Id); return false; }
            if (Draw && Rank == 0 && (Crew.Boarded() & Party) &&
                Foot->Bounds.GetBox().Min.Z < GetActorLocation().Z + 2.45)
            { Error = TEXT("A seated passenger's folded footwear intersects its berth."); return false; }
            ++Rank;
        }
    }
    return true;
}

FVector ACoastCrewDock::BoardingPoint(int32 Id, float T) const
{
    const int32 Count = FCoastCrewPuzzle::Count(PivotParty);
    FVector From = FVector::ZeroVector, To = FVector::ZeroVector;
    for (int32 Other = 0; Other < 5; ++Other)
        if (PivotParty & (1u << Other)) { From += StartPositions[Other]; To += UnitTarget(Other); }
    From /= double(Count);
    To /= double(Count);
    const FVector Start = StartPositions[Id] - From, End = UnitTarget(Id) - To;
    const auto Point=CoastFerryBench::PivotPoint(T,{From.X,From.Y,From.Z},{To.X,To.Y,To.Z},
        {Start.X,Start.Y,Start.Z},{End.X,End.Y,End.Z});
    return FVector(Point.X,Point.Y,Point.Z);
}

void ACoastCrewDock::BuildFerryBench()
{
    auto Make=[this](const FString& Name, FVector At, FVector Size, FLinearColor Finish)
    {
        auto* Part=NewObject<UStaticMeshComponent>(this,*Name);
        AddInstanceComponent(Part);
        Part->SetupAttachment(GetRootComponent());
        Part->SetStaticMesh(PassengerCube);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetRelativeLocation(At);
        Part->SetRelativeScale3D(Size/100.);
        CoastDockFinish(Part,Finish,.60);
        Part->RegisterComponent();
        return Part;
    };
    // Short transverse teak slats follow the boat's shallow sweep. The front
    // edge reveals the count ticks directly below each seated body.
    for (int I=-8;I<=8;++I)
    {
        const double X=6.25*I;
        auto* Slat=Make(FString::Printf(TEXT("BenchSlat%d"),I+8),FVector(X,2.+.0015*X*X,3.75),
            FVector(6.19,25.,3.5),FLinearColor(FColor(109+(I&1)*8,66+(I&1)*4,39)));
        BenchBoards.Add(Slat);
    }
    for (int Run=0;Run<3;++Run)
        for (int Part=0;Part<3;++Part)
            BracketParts.Add(Make(FString::Printf(TEXT("PartyBracket%d_%d"),Run,Part),FVector::ZeroVector,
                FVector(1,1,1),FLinearColor::White));
}

void ACoastCrewDock::RefreshFerryBench()
{
    const bool Bench = !Crew.IsWelcomed() && !IsQuayWorkshopOpen();
    for (const auto& Board : BenchBoards) Board->SetVisibility(Bench);
    for (const auto& Piece : BracketParts) Piece->SetVisibility(false);
    if (IsQuayWorkshopOpen()) return;
    const auto Ids=Crew.SeatIds();
    const auto Groups=Crew.SeatGroups();
    int Place=0;
    for (int Run=0;Run<3 && Groups[Run];++Run)
    {
        const unsigned Group=Groups[Run];
        const bool Occupied = (Group & Crew.Boarded()) != 0;
        const int Count=FCoastCrewPuzzle::Count(Group);
        const auto First=CoastFerryBench::ForId(Crew,Ids[Place]);
        const auto Last=CoastFerryBench::ForId(Crew,Ids[Place+Count-1]);
        if (Bench && BracketParts.Num()==9)
        {
            const FLinearColor Color = Count==2 ? FLinearColor(FColor(229,120,47)) :
                Count==3 ? FLinearColor(FColor(244,192,62)) : FLinearColor(FColor(99,190,174));
            const FVector A(First.X+7.7, First.Y-13.7, 2.0), B(Last.X-7.7, Last.Y-13.7, 2.0);
            for (int Piece=0;Piece<3;++Piece)
            {
                auto* Line=BracketParts[Run*3+Piece].Get();
                Line->SetRelativeLocation(Piece==0 ? (A+B)*.5 : (Piece==1 ? A : B)+FVector(0,0,1.0));
                Line->SetRelativeRotation(Piece==0 ? (A-B).Rotation() : FRotator::ZeroRotator);
                Line->SetRelativeScale3D((Piece==0 ? FVector((A-B).Size(),.9,.85) : FVector(.9,.9,2.7))/100.);
                CoastDockFinish(Line,Occupied ? Color : FLinearColor(FColor(112,115,103)),.48f,.30f,Occupied ? .12f : .01f);
                Line->SetVisibility(true);
            }
        }
        for (int Rank=0;Rank<Count;++Rank,++Place)
        {
            const auto Seat=CoastFerryBench::ForId(Crew,Ids[Place]);
            auto* Tick=Lamps[Place].Get();
            Tick->SetRelativeLocation(Bench ? FVector(Seat.X,Seat.Y-11.15,5.66) : FVector((2-Place)*32.,2,1.25));
            Tick->SetRelativeScale3D(Bench ? FVector(.021,.058,.006) : FVector(.28,.28,.025));
            CoastDockFinish(Tick,!Bench ? FLinearColor(.90f,.56f,.17f) : Occupied ? FLinearColor(.22f,.92f,.68f) : FLinearColor(.10f,.29f,.25f),
                .34f,.16f,Occupied ? .42f : .08f);
        }
    }
}
