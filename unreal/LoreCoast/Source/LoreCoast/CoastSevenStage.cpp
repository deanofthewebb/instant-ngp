#include "CoastSevenStage.h"
#include "CoastDockFinish.h"
#include "CoastPaperProjection.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
using Rules = FCoastSevenPuzzle;
constexpr double Scale = .145, Table = 83., RailX = -51., CellWidth = 80.*Scale;

template<class T>
T* Attach(AActor& Owner, USceneComponent* Parent)
{
    T* Part=NewObject<T>(&Owner);
    Owner.AddInstanceComponent(Part);
    Part->SetupAttachment(Parent);
    Part->RegisterComponent();
    return Part;
}

UStaticMesh* Character(const TCHAR* Role,const FString& Suffix)
{
    const FString Name=FString::Printf(TEXT("SM_Coast%s_%s"),Role,*Suffix);
    return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Coast/Characters/%s/%s.%s"),Role,*Name,*Name));
}

UStaticMeshComponent* Shape(AActor& Owner,USceneComponent* Parent,UStaticMesh* Mesh,FVector At)
{
    auto* Part=Attach<UStaticMeshComponent>(Owner,Parent);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCanEverAffectNavigation(false);
    Part->SetStaticMesh(Mesh);
    Part->SetRelativeLocation(At);
    return Part;
}

FVector CellPosition(const Rules& S,int Id,FVector FiveAtRail)
{
    if (!S.Split) return {-78,5,Table+(76.+80.*Id)*Scale};
    if (Id<5) return (S.FiveHolding ? FiveAtRail : FVector(-84.,-2.,Table))+FVector(0,0,78.*Scale+CellWidth*Id);
    return {S.TwoBracing ? 51. : 15., S.TwoBracing ? 59. : -2.,
            Table+82.*Scale+CellWidth*(Id-5)};
}

void Glow(UStaticMeshComponent* Part,float Strength)
{
    if (Part)
        if (auto* Material=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0)))
            Material->SetScalarParameterValue(TEXT("Glow"),Strength);
}

double WidthOnCloth(const UDynamicMeshComponent* Surface)
{
    const auto* Mesh=Surface ? Surface->GetMesh() : nullptr;
    if (!Mesh || !Mesh->VertexCount()) return 0.;
    double Low=TNumericLimits<double>::Max(), High=-Low;
    // The clipping mesh is in the cloth's local frame, including its non-uniform scale.
    for (int Id:Mesh->VertexIndicesItr())
    {
        const double X=Mesh->GetVertex(Id).X;
        Low=FMath::Min(Low,X); High=FMath::Max(High,X);
    }
    return (High-Low)*FMath::Abs(Surface->GetComponentTransform().GetScale3D().X);
}
}

void FCoastSevenStage::Build(AActor& Owner,UDynamicMeshComponent* ProjectedShadow)
{
    if (Root.IsValid()) return;
    Shadow=ProjectedShadow;
    if (auto* Cloth=ProjectedShadow ? Cast<UStaticMeshComponent>(ProjectedShadow->GetAttachParent()) : nullptr)
        ChartPrint=Cast<UMaterialInstanceDynamic>(Cloth->GetMaterial(0));
    Root=Attach<USceneComponent>(Owner,Owner.GetRootComponent());
    auto* Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Tube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    const FColor Brass(188,145,82), Teal(38,93,97), Enamel(124,157,151), Ivory(238,211,159);
    auto Solid=[&](USceneComponent* Parent,UStaticMesh* Mesh,FVector Pos,FVector Size,FColor Color,float Metal)
    {
        auto* Part=Shape(Owner,Parent,Mesh,Pos);
        Part->SetRelativeScale3D(Size/100.);
        CoastDockFinish(Part,FLinearColor(Color),.43f,Metal);
        return Part;
    };
    const double First=Rules::FerryY(0), Last=Rules::FerryY(4);
    const double NearZ=Rules::FerryZ(0)-2.8,FarZ=Rules::FerryZ(4)-2.8;
    for (double X : {RailX-2.1,RailX+2.1})
    {
        const FVector A(X,First-5,NearZ-1.55),B(X,Last+5,FarZ+1.55);
        auto* Bar=Solid(Root.Get(),Tube,(A+B)*.5,{1.5,1.5,(B-A).Size()},Brass,.64f);
        Bar->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::UpVector,(B-A).GetSafeNormal()));
    }
    for (int I=0;I<Rules::Stops;++I)
    {
        const double Y=Rules::FerryY(I),Z=Rules::FerryZ(I)-3.5;
        Stops[I]=Solid(Root.Get(),Box,{RailX,Y,Z},{10.,2.4,1.8},Ivory,.24f);
        if (I==0 || I==4)
            Solid(Root.Get(),Box,{RailX,Y,(Table+Z)*.5},{3.2,3.2,Z-Table},Teal,.24f);
        // A raised tally is readable by touch or from the side of the rail.
        for (int Mark=0;Mark<=I;++Mark)
            Solid(Root.Get(),Box,{RailX-6.-Mark*1.45,Y,Z-.55},{.85,2.5,.85},Brass,.45f);
    }
    // Two distinct feet on a single bolted cross-member support the screen rail.
    Solid(Root.Get(),Box,{0,65,Table+.5},{116.,3.4,1.1},Teal,.18f);
    for (int I=0;I<2;++I)
        Feet[I]=Solid(Root.Get(),Tube,{47.+I*8.,59,Table+1.},{6.2,9.2,2.},Enamel,.22f);

    Carriage=Attach<USceneComponent>(Owner,Root.Get());
    Solid(Carriage.Get(),Box,{RailX,0,-1.6},{9.5,5.4,2.6},Teal,.32f);
    Solid(Carriage.Get(),Box,{RailX*.5,0,-2.4},{-RailX,1.2,1.35},Brass,.57f);
    Solid(Carriage.Get(),Tube,{0,0,-1.2},{2.,2.,2.4},Enamel,.25f);

    // Derive the facing axis from the same imported face Interchange used in this build.
    float Yaw=180.f;
    if (const auto* Face=Character(TEXT("Two"),TEXT("Dock_SignalFace")))
    {
        const FVector P=Face->GetBoundingBox().GetCenter();
        Yaw=FMath::GridSnap(-90.-P.Rotation().Yaw,90.);
    }
    const FRotator Facing(0,Yaw,0);
    bCompleteCast=true;
    UStaticMesh* FiveCell=Character(TEXT("Five"),TEXT("Study01_Cell"));
    UStaticMesh* TwoCell=Character(TEXT("Two"),TEXT("Dock_Cell"));
    for (int Id=0;Id<7;++Id)
    {
        auto* Carrier=Attach<USceneComponent>(Owner,Root.Get());
        Carrier->SetRelativeScale3D(FVector(Scale));
        Carrier->SetRelativeRotation(Facing);
        Cells[Id]=Carrier;
        auto Skin=[&](UStaticMesh* Mesh)
        {
            bCompleteCast &= Mesh != nullptr;
            // Do not assume that a mesh importer baked its character-floor pivot.
            return Shape(Owner,Carrier,Mesh,Mesh ? -Mesh->GetBoundingBox().GetCenter() : FVector::ZeroVector);
        };
        Joined[Id]=Skin(Character(TEXT("Seven"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        Apart[Id]=Skin(Id<5 ? FiveCell : TwoCell);
    }
    auto Features=[&](const TCHAR* Who,const TCHAR* Suffix)
    {
        auto* Origin=Attach<USceneComponent>(Owner,Root.Get());
        Origin->SetRelativeScale3D(FVector(Scale));
        Origin->SetRelativeRotation(Facing);
        auto* Mesh=Character(Who,Suffix); bCompleteCast &= Mesh != nullptr;
        Shape(Owner,Origin,Mesh,FVector::ZeroVector);
        return Origin;
    };
    SevenFeatures=Features(TEXT("Seven"),TEXT("Features"));
    FiveFeatures=Features(TEXT("Five"),TEXT("Study01_StationaryFeatures"));
    auto* Glove=Character(TEXT("Five"),TEXT("Study01_RaisedGlove"));
    bCompleteCast &= Glove!=nullptr;
    Shape(Owner,FiveFeatures.Get(),Glove,FVector::ZeroVector);
    // The upright belongs to the rail. Place Five using the actual imported
    // glove bounds so the palm contacts its high grip in either import basis.
    const FVector Hand=Glove ? Facing.RotateVector(Glove->GetBoundingBox().GetCenter()*Scale) : FVector(13,0,53);
    FiveAtRail=FVector(RailX-Hand.X,30.-Hand.Y,Table);
    const double GripZ=Table+Hand.Z;
    const double LowerZ=Rules::FerryZ(0)+(30.-First)*(FarZ-NearZ)/(Last-First)-2.8;
    Solid(Root.Get(),Tube,{RailX,31.,(LowerZ+GripZ)*.5},{1.6,1.6,GripZ-LowerZ},Brass,.62f);
    auto* Grip=Solid(Root.Get(),Tube,{RailX,31.,GripZ},{2.1,2.1,7.6},Enamel,.17f);
    Grip->SetRelativeRotation(FRotator(90,0,0));
    TwoFeatures=Features(TEXT("Two"),TEXT("Study01_Features"));
    Root->SetVisibility(false,true);
}

void FCoastSevenStage::Show(bool bShow)
{
    if (!Root.IsValid() || bVisible==bShow) return;
    bVisible=bShow;
    if (ChartPrint.IsValid()) ChartPrint->SetScalarParameterValue(TEXT("TheatreFill"),bShow ? .19f : 0.f);
    Root->SetVisibility(bShow,true);
    LastPose=-1; PreviousStop=-1; GlowSignature=-1; Dwell=0.f; WidthCm=0.;
}

void FCoastSevenStage::PositionCast(const Rules& S,float Dt)
{
    const int Pose=int(S.Split) | (int(S.FiveHolding)<<1) | (int(S.TwoBracing)<<2);
    if (Pose!=LastPose)
    {
        const bool First=LastPose<0;
        bReforming=!First && ((LastPose&1)!=int(S.Split));
        MoveAge=First ? .62f : 0.f;
        for (int I=0;I<7;++I) From[I]=First ? CellPosition(S,I,FiveAtRail) : Cells[I]->GetRelativeLocation();
        LastPose=Pose;
    }
    MoveAge=FMath::Min(MoveAge+Dt,.62f);
    const float Alpha=FMath::SmoothStep(0.f,.62f,MoveAge);
    if (Alpha>=.5f) bJoinedSkin=!S.Split;
    for (int I=0;I<7;++I)
    {
        const FVector End=CellPosition(S,I,FiveAtRail);
        FVector At=FMath::Lerp(From[I],End,Alpha);
        if (!From[I].Equals(End)) At.Z+=FMath::Sin(UE_PI*Alpha)*(bReforming ? 2.6+.48*I : 2.6);
        Cells[I]->SetRelativeLocation(At);
        Joined[I]->SetVisibility(bJoinedSkin);
        Apart[I]->SetVisibility(!bJoinedSkin);
    }
    SevenFeatures->SetRelativeLocation(Cells[0]->GetRelativeLocation()-FVector(0,0,76.*Scale));
    FiveFeatures->SetRelativeLocation(Cells[0]->GetRelativeLocation()-FVector(0,0,78.*Scale));
    TwoFeatures->SetRelativeLocation(Cells[5]->GetRelativeLocation()-FVector(0,0,82.*Scale));
    // Keep each face with its reunited blocks during the change of formation.
    const bool Readable=!bReforming || Alpha<.035f || Alpha>.94f;
    SevenFeatures->SetVisibility(Readable && bJoinedSkin,true);
    FiveFeatures->SetVisibility(Readable && !bJoinedSkin,true);
    TwoFeatures->SetVisibility(Readable && !bJoinedSkin,true);
}

bool FCoastSevenStage::Update(Rules& S,USceneComponent& Fold,UPointLightComponent& Lamp,
                              FCoastPaperProjection& Projection,float Dt)
{
    Show(S.Active);
    if (!bVisible || !Root.IsValid()) return false;
    PositionCast(S,Dt);
    if (PreviousStop!=S.Stop)
    {
        if (PreviousStop<0) CurrentY=Rules::FerryY(S.Stop);
        PreviousStop=S.Stop;
        Dwell=0.f;
    }
    const double Goal=Rules::FerryY(S.Stop);
    CurrentY=FMath::FInterpConstantTo(CurrentY,Goal,double(Dt),49.);
    const double Z=Rules::LampZ+(154.-Rules::LampZ)*(CurrentY-Rules::LampY)/(Rules::ClothFrontY-Rules::LampY)
        - Rules::BowHeight*Rules::FerryScale;
    const FVector At(0,CurrentY,Z);
    Carriage->SetRelativeLocation(At);
    Fold.SetRelativeLocationAndRotation(At,FRotator::ZeroRotator);
    Fold.SetRelativeScale3D(FVector(Rules::FerryScale));
    Lamp.SetRelativeLocation({0,Rules::LampY,Rules::LampZ});
    Projection.Update();

    const int Indicators=int(S.Seen) | (S.Stop<<5) | (int(S.Ready())<<8) | (int(S.TwoBracing)<<9);
    if (Indicators!=GlowSignature)
    {
        for (int I=0;I<Rules::Stops;++I)
            Glow(Stops[I].Get(),I==S.Stop && S.Ready() ? .75f : (S.Seen&(1u<<I)) ? .25f : 0.f);
        for (auto& Foot:Feet) Glow(Foot.Get(),S.TwoBracing ? .5f : 0.f);
        GlowSignature=Indicators;
    }
    if (!S.Ready() || MoveAge<.61f || !FMath::IsNearlyEqual(CurrentY,Goal,.02))
    {
        Dwell=0.f; return false;
    }
    Dwell+=Dt;
    if (S.AtStop() || Dwell<.12f || !Projection.HasIntersection()) return false;
    WidthCm=WidthOnCloth(Shadow.Get());
    const bool New=S.Observe(WidthCm);
    if (New) UE_LOG(LogTemp,Display,TEXT("Seven theatre stop=%d projected bow width=%.2f cm, observed mask=%u"),S.Stop+1,WidthCm,S.Seen);
    return New;
}
