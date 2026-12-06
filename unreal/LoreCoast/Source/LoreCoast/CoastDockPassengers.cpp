#include "CoastDockPassengers.h"
#include "CoastCrewDock.h"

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
        Skin.Ready = Skin.Body && Skin.Feet;
        for (int32 Rank = 0; Rank < Count; ++Rank)
        {
            // Three's bottom cell carries her legs only; both arms and all three buttons belong on the middle tier.
            const bool HasDetail = Count != 3 || Rank != 0;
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
        const float Move = OnSeat ? FMath::SmoothStep(0.f, .5f, Progress) : FMath::SmoothStep(.5f, 1.f, Progress);
        Seated[Id] = FMath::Lerp(FromSeat[Id], OnSeat ? 1.f : 0.f, Move);
        auto* Foot = PassengerFeet[Id].Get();
        Foot->SetRelativeLocationAndRotation(FVector(0, 0, -40.f + 13.2f * Seated[Id]) + Front * (18.f * Seated[Id]),
            FQuat(Axis, FMath::DegreesToRadians(-90.f * Seated[Id])));
        Foot->SetRelativeScale3D(FVector(Weight));
        PassengerDetails[Id]->SetRelativeScale3D(FVector(Weight));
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
            const bool Detail = Draw && (Count != 3 || Rank != 0);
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
