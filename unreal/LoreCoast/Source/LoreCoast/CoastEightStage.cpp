#include "CoastEightCourtyard.h"
#include "CoastDockFinish.h"
#include "CoastQuayInstruments.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
constexpr double FloorZ=79., BackY=65., RollerZ=177., Scale=.215;
const FColor Bronze(177,128,69),Ivory(234,214,168),Teal(34,94,89),Canvas(190,109,70),Stone(198,179,153);

template<class T> T* Part(AActor& A,USceneComponent* Parent)
{
    T* C=NewObject<T>(&A);A.AddInstanceComponent(C);C->SetupAttachment(Parent);C->RegisterComponent();return C;
}
UStaticMeshComponent* Shape(AActor& A,USceneComponent* Parent,UStaticMesh* Mesh,FVector Position)
{
    auto* C=Part<UStaticMeshComponent>(A,Parent);C->SetStaticMesh(Mesh);C->SetRelativeLocation(Position);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCanEverAffectNavigation(false);return C;
}
UStaticMesh* Model(const TCHAR* Role,const FString& Suffix)
{
    const FString Name=FString::Printf(TEXT("SM_Coast%s_%s"),Role,*Suffix);
    return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Coast/Characters/%s/%s.%s"),Role,*Name,*Name));
}
void CanopyWeave(UDynamicMeshComponent& PartMesh,int Side,UMaterialInterface* Motif)
{
    using namespace UE::Geometry;
    FDynamicMesh3 M;M.EnableVertexNormals(FVector3f(0,0,1));M.EnableAttributes();
    auto* Normals=M.Attributes()->PrimaryNormals();
    constexpr int Columns=16,Rows=12;
    for (int Row=0;Row<=Rows;++Row)
    {
        const double V=double(Row)/Rows;
        for (int Col=0;Col<=Columns;++Col)
        {
            const double U=double(Col)/Columns;
            // The cloth bows between its stitched selvedges and the last stiffened seam.
            const double Dip=3.3*FMath::Sin(PI*U)*FMath::Sin(PI*V);
            M.AppendVertex({(U-.5)*92.,-V,-Dip+.48*FMath::Sin(8.*PI*U)*FMath::Sin(PI*V)});
            Normals->AppendElement(FVector3f(0,0,1));
        }
    }
    auto Triangle=[&](int A,int B,int C)
    {
        const FIndex3i Tri(A,B,C);const int Id=M.AppendTriangle(Tri);Normals->SetTriangle(Id,Tri);
    };
    for (int J=0;J<Rows;++J) for(int I=0;I<Columns;++I)
    {
        const int NW=J*(Columns+1)+I,SW=NW+Columns+1;
        Triangle(NW,SW,NW+1);Triangle(NW+1,SW,SW+1);
    }
    PartMesh.SetMesh(MoveTemp(M));PartMesh.SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PartMesh.SetCanEverAffectNavigation(false);
    if (Motif)
    {
        auto* MID=UMaterialInstanceDynamic::Create(Motif,&PartMesh);
        MID->SetScalarParameterValue(TEXT("Side"),Side);PartMesh.SetMaterial(0,MID);
    }
}
}

void ACoastEightCourtyard::Build()
{
    auto* Root=GetRootComponent();
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Tube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Motif=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Coast/Materials/Props/Courtyard/M_CoastRollerCanvas.M_CoastRollerCanvas"));
    auto* Print=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Coast/Materials/Props/Courtyard/M_CoastCourtyardLinen.M_CoastCourtyardLinen"));
    bArt &= Motif && Print;
    auto Solid=[&](USceneComponent* P,UStaticMesh* M,FVector At,FVector Size,FColor Color,float Metal=0.f)
    {
        auto* C=Shape(*this,P,M,At);C->SetRelativeScale3D(Size/100.);
        CoastDockFinish(C,FLinearColor(Color),.54f,Metal);return C;
    };
    auto Rod=[&](USceneComponent* P,FVector A,FVector B,double Radius,FColor Color)
    {
        auto* C=Solid(P,Tube,(A+B)*.5,{2.*Radius,2.*Radius,(B-A).Size()},Color,.54f);
        C->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::UpVector,(B-A).GetSafeNormal()));return C;
    };
    // The steps and low quay rail frame a real, open sightline across the harbor.
    Solid(Root,Cube,{0,13,-4},{450,320,9},Stone);
    Solid(Root,Cube,{0,22,FloorZ-4.5},{285,113,9},Ivory);
    for (double X:{-113.,113.}) for(double Y:{-18.,63.})
    {
        Solid(Root,Cube,{X,Y,(FloorZ-9.)*.5},{11,11,FloorZ-9.},Teal);
        Solid(Root,Cube,{X,Y,9},{17,17,5},Bronze,.32f);
    }
    for (double X:{-120.,120.})
    {
        Rod(Root,{X,BackY,FloorZ},{X,BackY,RollerZ+2},1.9,Teal);
        Rod(Root,{X,BackY,RollerZ-29},{X,BackY-27,RollerZ},1.1,Bronze);
    }
    Rod(Root,{-124,BackY,RollerZ},{124,BackY,RollerZ},1.2,Bronze);
    for(double X:{-84.,84.}) // Two actual open sight rings beyond the outer hanging edges.
    {
        for(int J=0;J<20;++J)
        {
            const double A=2*PI*J/20., B=2*PI*(J+1)/20.;
            Rod(Root,{X+5.6*FMath::Cos(A),BackY+8,147+5.6*FMath::Sin(A)},
                {X+5.6*FMath::Cos(B),BackY+8,147+5.6*FMath::Sin(B)},.44,Bronze);
        }
        Rod(Root,{X,BackY+8,FloorZ},{X,BackY+8,141.4},.75,Teal);
    }
    auto* Emitter=Part<UPointLightComponent>(*this,Root);Emitter->SetRelativeLocation({0,-63,100});
    Emitter->SetIntensity(2.f);Emitter->SetAttenuationRadius(195);Emitter->SetCastShadows(false);
    Solid(Root,Tube,{0,-63,FloorZ+4},{14,14,8},Teal,.3f);
    Rod(Root,{0,-63,FloorZ+6},{0,-63,97},1.6,Bronze);
    Solid(Root,Ball,{0,-63,100},{8,8,8},Ivory,.18f);
    auto* Fold=Part<USceneComponent>(*this,Root);Fold->SetRelativeLocation({0,4,102});
    Fold->SetRelativeScale3D(FVector(.62));
    auto* Hull=Part<UDynamicMeshComponent>(*this,Fold);TArray<TObjectPtr<UDynamicMeshComponent>> Flaps;
    for(int I=0;I<2;++I) Flaps.Add(Part<UDynamicMeshComponent>(*this,Fold));
    CoastBuildQuayInstruments(this,Hull,Flaps,nullptr);
    Flaps[0]->SetRelativeRotation(FRotator(0,0,24));Flaps[1]->SetRelativeRotation(FRotator(0,0,-24));
    for(int I=0;I<2;++I)
    {
        const double Sign=I ? -1. : 1.,X=Sign*46.,WheelX=Sign*96.;
        auto* Cloth=Solid(Root,Cube,{Sign*31,BackY+2,120},{62,1,56},Ivory);
        auto* Shadow=Part<UDynamicMeshComponent>(*this,Cloth);
        Projectors[I].Initialize(Emitter,Cloth,Shadow,Hull,Flaps);
        if (Print)
        {
            Linen[I]=Cloth->CreateDynamicMaterialInstance(0,Print);
            Ink[I]=Shadow->CreateDynamicMaterialInstance(0,Print);
            Ink[I]->SetScalarParameterValue(TEXT("Ink"),1.f);
        }
        Fabric[I]=Part<USceneComponent>(*this,Root);
        Fabric[I]->SetRelativeLocation({X,BackY,RollerZ});
        auto* Weave=Part<UDynamicMeshComponent>(*this,Fabric[I].Get());CanopyWeave(*Weave,I,Motif);
        Hem[I]=Part<USceneComponent>(*this,Root);
        // A narrow bright piping follows the outer side; a scalloped lower edge borders the vista.
        auto* Roller=Rod(Root,{X-46,BackY,RollerZ},{X+46,BackY,RollerZ},2.7,Canvas);
        Solid(Roller,Ball,{0,0,50},{70,70,4},Bronze,.48f);
        Rod(Hem[I].Get(),{-46,0,0},{46,0,0},.85,Bronze);
        auto* Valance=Solid(Hem[I].Get(),Cube,{0,0,2.7},{92,1.1,5.4},Canvas);
        if(Motif) Valance->SetMaterial(0,Motif);
        for(int Scallop=0;Scallop<12;++Scallop)
            Solid(Hem[I].Get(),Ball,{-42.2+Scallop*7.66,0,.8},{7.7,1.1,3.2},Canvas);
        Drum[I]=Part<USceneComponent>(*this,Root);Drum[I]->SetRelativeLocation({WheelX,25,FloorZ+Scale*124.});
        Rod(Root,{WheelX,30,FloorZ},{WheelX,30,FloorZ+Scale*124.},1.2,Teal);
        Rod(Root,{WheelX,25,FloorZ+Scale*124.},{WheelX,30,FloorZ+Scale*124.},1.9,Bronze);
        for(int J=0;J<16;++J)
        {
            const double A=J*2*PI/16.,B=(J+1)*2*PI/16.;
            FVector End(5.8*FMath::Cos(A),0,5.8*FMath::Sin(A));
            Rod(Drum[I].Get(),End,{5.8*FMath::Cos(B),0,5.8*FMath::Sin(B)},.6,Bronze);
            if (J%4==0) Rod(Drum[I].Get(),FVector::ZeroVector,End,.5,Teal);
        }
        Rod(Drum[I].Get(),{5.8,-.5,0},{5.8,-3.2,0},.8,Canvas);
        // Hand offset supplied by the floor-pivot Four sculpt, oriented toward this camera.
        FourFloor[I]={WheelX+Sign*111.*Scale,25.+18.*Scale,FloorZ};
    }
    Rod(Root,{-64,BackY+2,92},{64,BackY+2,92},1.4,Teal);
    Rod(Root,{-64,BackY+2,148},{64,BackY+2,148},1.4,Teal);
}

void ACoastEightCourtyard::Draw(float Dt)
{
    PoseCast(Dt);
    for(int I=0;I<2;++I)
    {
        const double Goal=FCoastEightPuzzle::DepthCm[Puzzle.Stop[I]];
        Depth[I]=FMath::FInterpConstantTo(Depth[I],float(Goal),Dt,48.f);
        const double HemZ=FCoastEightPuzzle::HemBottom(Depth[I]);
        Hem[I]->SetRelativeLocation({I ? -46. : 46.,BackY-Depth[I],HemZ});
        // Fabric reaches the hanging rail even on the sloping final detent.
        const FVector Draped(0.,-Depth[I],HemZ+5.4-RollerZ);
        Fabric[I]->SetRelativeScale3D({1.,Draped.Size(),1.});
        Fabric[I]->SetRelativeRotation(FQuat::FindBetweenNormals(FVector(0,-1,0),Draped.GetSafeNormal()));
        Drum[I]->SetRelativeRotation(FRotator(Depth[I]*4.3,0,0));
        const FVector HemPos=Hem[I]->GetRelativeLocation();
        const double ActualDepth=BackY-HemPos.Y;
        // A sun ray drops 1.65 cm for each cm from the front hem to the screen plane.
        const float Boundary=float(GetActorLocation().Z+HemPos.Z-1.65*ActualDepth);
        if (Linen[I].IsValid()) Linen[I]->SetScalarParameterValue(TEXT("ShadeBoundaryZ"),Boundary);
        if (Ink[I].IsValid()) Ink[I]->SetScalarParameterValue(TEXT("ShadeBoundaryZ"),Boundary);
        Projectors[I].Update();
        Puzzle.Observe(I,ActualDepth,HemPos.Z,Projectors[I].HasIntersection());
    }
}

void ACoastEightCourtyard::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FRotator Facing(0,Yaw,0);
    auto* FourCell=Model(TEXT("Four"),TEXT("CanopyCell"));
    for(int Id=0;Id<8;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Scale));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,Mesh ? -Mesh->GetBoundingBox().GetCenter() : FVector::ZeroVector);
        };
        HeroSkin[Id]=Body(Model(TEXT("Eight"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        FourSkin[Id]=Body(FourCell);
    }
    for(int I=0;I<3;++I)
    {
        Features[I]=Part<USceneComponent>(*this,Root);
        Features[I]->SetRelativeScale3D(FVector(Scale));Features[I]->SetRelativeRotation(Facing);
        auto* Mesh=I==0 ? Model(TEXT("Eight"),TEXT("Features")) : Model(TEXT("Four"),I==1 ? TEXT("CanopyFeatures") : TEXT("CanopyFeaturesLeft"));
        bArt &= Mesh!=nullptr;Shape(*this,Features[I].Get(),Mesh,FVector::ZeroVector);
    }
}
void ACoastEightCourtyard::PoseCast(float Dt)
{
    const int Next=int(Puzzle.Split)|(Puzzle.Crews<<1);
    const FVector Joined(-89,-2,FloorZ);
    FVector Roots[2]{FVector(62,2,FloorZ),FVector(-62,2,FloorZ)};
    for (int S=0;S<2;++S) if (Puzzle.Crews&(1u<<S)) Roots[S]=FourFloor[S];
    auto LocalCell=[](int Id){return FVector((Id%2 ? -40.:40.)*Scale,0,(76.+80.*(Id/2))*Scale);};
    auto End=[&](int Id){return Puzzle.Split ? Roots[Id/4]+LocalCell(Id%4) : Joined+LocalCell(Id);};
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(Puzzle.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<8;++Id) From[Id]=First ? End(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.76f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!Puzzle.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for(int Id=0;Id<8;++Id)
    {
        const int S=Id/4;
        const FVector To=End(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // The upper square clears the lower four as one rigid, countable group.
        if (bTransition) At.Z+=FMath::Sin(PI*U)*(S ? 15. : 2.);
        Units[Id]->SetRelativeLocation(At);
        HeroSkin[Id]->SetVisibility(bJoined);FourSkin[Id]->SetVisibility(!bJoined);
    }
    Features[0]->SetRelativeLocation(Units[0]->GetRelativeLocation()-LocalCell(0));
    for(int S=0;S<2;++S)
        Features[S+1]->SetRelativeLocation(Units[4*S]->GetRelativeLocation()-LocalCell(0));
    const bool Legible=!bTransition || T<.025f || T>.96f;
    for(int I=0;I<3;++I) Features[I]->SetVisibility(Legible && ((I==0)==bJoined),true);
}
