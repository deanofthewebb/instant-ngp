#include "CoastPhraseTray.h"
#include "CoastDockFinish.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace CoastBench
{
namespace
{
const FColor Brass(188,143,80),Timber(184,134,90),Rope(171,137,92),Sea(64,152,196),Foam(206,232,240),Gold(232,182,74);
}

UStaticMesh* BasicShape(const TCHAR* Name)
{
    return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Name,Name));
}

UStaticMesh* Model(const TCHAR* Role,const FString& Suffix)
{
    const FString Name=FString::Printf(TEXT("SM_Coast%s_%s"),Role,*Suffix);
    return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Coast/Characters/%s/%s.%s"),Role,*Name,*Name));
}

UStaticMeshComponent* Shape(AActor& Owner,USceneComponent* Parent,UStaticMesh* Mesh,FVector Position)
{
    auto* C=Part<UStaticMeshComponent>(Owner,Parent);C->SetStaticMesh(Mesh);C->SetRelativeLocation(Position);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCanEverAffectNavigation(false);return C;
}

UStaticMeshComponent* Solid(AActor& Owner,USceneComponent* Parent,UStaticMesh* Mesh,FVector At,FVector Size,
    FColor Color,float Metal,float Rough)
{
    auto* C=Shape(Owner,Parent,Mesh,At);C->SetRelativeScale3D(Size/100.);
    CoastDockFinish(C,FLinearColor(Color),Rough,Metal);return C;
}

UStaticMeshComponent* Rod(AActor& Owner,USceneComponent* Parent,FVector A,FVector B,double Radius,FColor Color)
{
    auto* C=Solid(Owner,Parent,BasicShape(TEXT("Cylinder")),(A+B)*.5,{2.*Radius,2.*Radius,(B-A).Size()},Color,.5f,.42f);
    C->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::UpVector,(B-A).GetSafeNormal()));return C;
}

FLinearColor SoundColor(FCoastNinePuzzle::ESound Sound)
{
    using S=FCoastNinePuzzle::ESound;
    switch (Sound)
    {
    case S::Knock: return FLinearColor(FColor(236,150,62));
    case S::Slap: return FLinearColor(FColor(76,170,232));
    case S::Reply: return FLinearColor(FColor(244,204,88));
    default: return FLinearColor(FColor(40,46,50));
    }
}

void FTray::Build(AActor& Owner,USceneComponent* Root,FVector FirstSlot,FVector Step)
{
    auto* Cube=BasicShape(TEXT("Cube"));auto* Tube=BasicShape(TEXT("Cylinder"));
    auto* Ball=BasicShape(TEXT("Sphere"));auto* Horn=BasicShape(TEXT("Cone"));
    for (int K=0;K<5;++K)
    {
        const FVector At=FirstSlot+Step*K;
        Cup[K]=Solid(Owner,Root,Tube,At+FVector(0,0,2.5),{15,15,3},Brass,.55f,.38f);
        auto* Holder=Part<USceneComponent>(Owner,Root);Holder->SetRelativeLocation(At+FVector(0,0,4));
        // Rope knock: a timber block in a coil of rope.
        auto* Knock=Solid(Owner,Holder,Cube,{0,0,4.5},{10,8,9},Timber);
        Solid(Owner,Knock,Tube,{0,0,-35},{130,150,18},Rope);
        // Water slap: a drop over a splash.
        auto* Slap=Solid(Owner,Holder,Ball,{0,0,5.5},{9,9,11},Sea,.05f,.2f);
        Solid(Owner,Slap,Tube,{0,0,-45},{150,150,10},Foam);
        // Ferry reply: a small brass horn, its bell up.
        auto* Reply=Solid(Owner,Holder,Horn,{0,0,6},{8,8,12},Gold,.6f,.32f);
        Reply->SetRelativeRotation(FRotator(180,0,0));
        Solid(Owner,Reply,Ball,{0,0,52},{40,40,40},Gold,.6f,.32f);
        Token[K][0]=Knock;Token[K][1]=Slap;Token[K][2]=Reply;
    }
}

void FTray::Show(const FCoastNinePuzzle::FPhrase& Phrase,int Sounding,bool Open)
{
    for (int K=0;K<5;++K)
    {
        const int Kind=int(Phrase[K])-1;
        const bool Up=Sounding==K;
        for (int I=0;I<3;++I)
        {
            if (!Token[K][I].IsValid()) continue;
            Token[K][I]->SetVisibility(Kind==I,true);
            if (Kind==I) Token[K][I]->SetRelativeLocation(FVector(0,0,(I==0?4.5:I==1?5.5:6.)+(Up?3.5:0.)));
        }
        if (Cup[K].IsValid()) CoastDockFinish(Cup[K].Get(),FLinearColor(Brass),.38f,.55f,Up ? 1.6f : Open ? .18f : 0.f);
    }
}
}
