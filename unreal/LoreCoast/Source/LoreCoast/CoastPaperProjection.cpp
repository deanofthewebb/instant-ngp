#include "CoastPaperProjection.h"

#include "Components/DynamicMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

using UE::Geometry::FDynamicMesh3;
using UE::Geometry::FIndex3i;
namespace
{
constexpr int CornersPerTriangle=7;

double Cross(const FVector2D A,const FVector2D B)
{
    return A.X*B.Y-A.Y*B.X;
}
}

void FCoastPaperProjection::Initialize(UPointLightComponent* Light,UStaticMeshComponent* Screen,
    UDynamicMeshComponent* Surface,UDynamicMeshComponent* Hull,const TArray<TObjectPtr<UDynamicMeshComponent>>& Folds)
{
    Emitter=Light; ScreenPart=Screen; Output=Surface;
    if (!Screen || !Screen->GetStaticMesh() || !Surface || !Hull || !Light) return;
    LocalBounds=Screen->GetStaticMesh()->GetBoundingBox();
    Parts.Add(Hull);
    for (const auto& Fold : Folds) Parts.Add(Fold.Get());
    FDynamicMesh3 Ink;
    Ink.EnableVertexNormals(FVector3f(0,-1,0));
    Ink.EnableAttributes();
    auto* Normals=Ink.Attributes()->PrimaryNormals();
    for (int Part=0;Part<Parts.Num();++Part)
    {
        const auto* Source=Parts[Part].IsValid() ? Parts[Part]->GetMesh() : nullptr;
        if (!Source) continue;
        for (int TriId : Source->TriangleIndicesItr())
        {
            const auto Face=Source->GetTriangle(TriId);
            Triangles.Add({Part,{Source->GetVertex(Face.A),Source->GetVertex(Face.B),Source->GetVertex(Face.C)}});
            const int Start=Ink.VertexCount();
            for (int I=0;I<CornersPerTriangle;++I)
            {
                Ink.AppendVertex(FVector::ZeroVector);
                Normals->AppendElement(FVector3f(0,-1,0));
            }
            for (int I=1;I<CornersPerTriangle-1;++I)
            {
                const FIndex3i Fan(Start,Start+I,Start+I+1);
                const int T=Ink.AppendTriangle(Fan);
                Normals->SetTriangle(T,Fan);
            }
        }
    }
    LastProjection.SetNum(Triangles.Num());
    Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Surface->SetCanEverAffectNavigation(false);
    Surface->SetCastShadow(false);
    Surface->SetMesh(MoveTemp(Ink));
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Coast/Materials/M_CoastFinish.M_CoastFinish"));
    if (Base)
    {
        auto* Shade=UMaterialInstanceDynamic::Create(Base,Surface);
        // Daylight still reaches the shaded linen; it keeps a warm brown midtone.
        Shade->SetVectorParameterValue(TEXT("Color"),FLinearColor(FColor(107,89,77)));
        Shade->SetScalarParameterValue(TEXT("Roughness"),.97f);
        Shade->SetScalarParameterValue(TEXT("Metallic"),0.f);
        Surface->SetMaterial(0,Shade);
    }
}

bool FCoastPaperProjection::Project(FVector P,FVector2D& Result) const
{
    // Surface geometry and ray tests use the actual screen component basis,
    // including its nonuniform scale. Only paper between lamp and cloth casts.
    const double RayY=P.Y-LampOnScreen.Y, SurfaceY=LocalBounds.Min.Y-LampOnScreen.Y;
    if (RayY<=UE_SMALL_NUMBER || RayY>=SurfaceY) return false;
    const FVector Hit=LampOnScreen+(P-LampOnScreen)*(SurfaceY/RayY);
    Result={Hit.X,Hit.Z};
    return true;
}

void FCoastPaperProjection::Clip(FPolygon& Polygon,int Axis,double Edge,bool KeepGreater)
{
    FPolygon Out;
    if (!Polygon.Count) return;
    auto Append=[&](FVector2D V)
    {
        if (Out.Count==0 || !Out.Corners[Out.Count-1].Equals(V,1.e-7))
            Out.Corners[Out.Count++]=V;
    };
    auto Into=[&](FVector2D P){return KeepGreater ? P[Axis]>=Edge : P[Axis]<=Edge;};
    FVector2D A=Polygon.Corners[Polygon.Count-1];
    for (int I=0;I<Polygon.Count;++I)
    {
        const FVector2D B=Polygon.Corners[I];
        if (Into(A)!=Into(B))
        {
            const double T=(Edge-A[Axis])/(B[Axis]-A[Axis]);
            Append(A+(B-A)*T);
        }
        if (Into(B)) Append(B);
        A=B;
    }
    if (Out.Count>1 && Out.Corners[0].Equals(Out.Corners[Out.Count-1],1.e-7)) --Out.Count;
    Polygon=Out;
}

void FCoastPaperProjection::Update()
{
    if (!Emitter.IsValid() || !ScreenPart.IsValid() || !Output.IsValid() || Triangles.IsEmpty()) return;
    const bool FirstUpdate=LastParts.IsEmpty();
    const FTransform CurrentScreen=ScreenPart->GetComponentTransform();
    bool Changed=LastParts.Num()!=Parts.Num() || !ScreenPose.Equals(CurrentScreen,.0001);
    ScreenPose=CurrentScreen;
    const FVector NewLamp=ScreenPose.InverseTransformPosition(Emitter->GetComponentLocation());
    TArray<FTransform,TInlineAllocator<3>> Current;
    Changed|=!LampOnScreen.Equals(NewLamp,.0001);
    for (int I=0;I<Parts.Num();++I)
    {
        if (!Parts[I].IsValid()) return;
        Current.Add(Parts[I]->GetComponentTransform());
        if (!Changed && !Current[I].Equals(LastParts[I],.0001)) Changed=true;
    }
    if (!Changed) return;
    LampOnScreen=NewLamp;
    LastParts.Reset(Current.Num());
    LastParts.Append(Current.GetData(),Current.Num());
    auto* Mesh=Output->GetMesh();
    if (!Mesh) return;
    InkBounds.Init();
    bIntersects=false;
    // Lift a tenth of a centimetre toward the lamp to avoid depth fighting with the linen.
    const double Layer=LocalBounds.Min.Y-.10/FMath::Abs(ScreenPose.GetScale3D().Y);
    for (int I=0;I<Triangles.Num();++I)
    {
        const auto& Source=Triangles[I];
        auto& P=LastProjection[I];
        P.Count=3;
        for (int V=0;V<3;++V)
        {
            const FVector World=Current[Source.Part].TransformPosition(Source.Corner[V]);
            if (!Project(ScreenPose.InverseTransformPosition(World),P.Corners[V])) {P.Count=0;break;}
        }
        Clip(P,0,LocalBounds.Min.X,true); Clip(P,0,LocalBounds.Max.X,false);
        Clip(P,1,LocalBounds.Min.Z,true); Clip(P,1,LocalBounds.Max.Z,false);
        // The caster includes both faces of each sheet; preserve winding. Any
        // unused fan triangles collapse into the final vertex in the same buffer.
        const int Start=I*CornersPerTriangle;
        for (int K=0;K<CornersPerTriangle;++K)
        {
            const FVector2D V=P.Count ? P.Corners[FMath::Min(K,P.Count-1)] : FVector2D::ZeroVector;
            Mesh->SetVertex(Start+K,FVector(V.X,Layer,V.Y));
            if (P.Count>=3 && K<P.Count) InkBounds+=V;
        }
        bIntersects|=P.Count>=3;
    }
    if (FirstUpdate) Output->NotifyMeshUpdated();
    else Output->FastNotifyPositionsUpdated();
    Output->SetVisibility(bIntersects);
}

FVector FCoastPaperProjection::CenterOnScreen() const
{
    if (!bIntersects) return FVector::ZeroVector;
    const auto P=InkBounds.GetCenter();
    return ScreenPose.TransformPosition(FVector(P.X,LocalBounds.Min.Y,P.Y));
}

bool FCoastPaperProjection::Covered(const FVector2D& Point) const
{
    for (const auto& P : LastProjection)
    {
        if (P.Count<3) continue;
        bool Positive=false,Negative=false;
        double Area=0.;
        for (int I=0;I<P.Count;++I)
        {
            const FVector2D A=P.Corners[I],B=P.Corners[(I+1)%P.Count];
            const double Edge=Cross(B-A,Point-A);
            Positive|=Edge>.0001; Negative|=Edge<-.0001;
            Area+=Cross(A,B);
        }
        if (FMath::Abs(Area)>.001 && !(Positive && Negative)) return true;
    }
    return false;
}

bool FCoastPaperProjection::HasTwoLitWindows() const
{
    if (!bIntersects || LastParts.IsEmpty()) return false;
    // Probe the interiors of the two authored broadside apertures. A sample is
    // lit only when neither the opposite hull nor either folded sheet obscures it.
    for (double Side : {-1.,1.})
    {
        int Lit=0;
        for (double DX : {-1.3,-.65,0.,.65,1.3})
            for (double Z : {3.6,4.25,4.95,5.65,6.35})
            {
                const FVector Port(Side*5.+DX,-(.65+.65*Z),Z);
                FVector2D Hit;
                if (Project(ScreenPose.InverseTransformPosition(LastParts[0].TransformPosition(Port)),Hit) &&
                    Hit.X>LocalBounds.Min.X && Hit.X<LocalBounds.Max.X && Hit.Y>LocalBounds.Min.Z && Hit.Y<LocalBounds.Max.Z &&
                    !Covered(Hit)) ++Lit;
            }
        if (Lit<2) return false;
    }
    return true;
}
