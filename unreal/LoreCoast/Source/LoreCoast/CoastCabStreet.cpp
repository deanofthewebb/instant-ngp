#include "CoastCabJourney.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
using Road=FCoastCabRoute::ERoad;
enum class EFinish : uint8 { Asphalt, Stripe, Limestone, Terra, Lagoon, Apricot, Glass, Brass, Timber, Salt, Lawn, Sand, Ochre, Citrus, Melon, Olive, Palm, Count };
class FStreet
{
public:
    explicit FStreet(ACoastCabJourney& Owner):Actor(Owner)
    {
        const FColor Colours[]={FColor(69,77,80),FColor(249,219,143),FColor(207,196,166),FColor(162,81,57),
            FColor(52,133,128),FColor(221,160,125),FColor(38,75,84),FColor(182,137,77),
            FColor(126,91,69),FColor(241,229,201),FColor(129,149,112),FColor(201,179,145),FColor(154,109,67),FColor(225,142,47),FColor(141,106,63),FColor(82,124,85),FColor::White};
        auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        auto* Palm=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Coast/Materials/Props/SM_CoastPalm.SM_CoastPalm"));
        auto* Flat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Coast/Materials/M_CoastFinish.M_CoastFinish"));
        auto* Stone=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Coast/Materials/M_CoastSandstone.M_CoastSandstone"));
        auto* Timber=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Coast/Materials/M_CoastTimber.M_CoastTimber"));
        auto* Round=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        auto* Leaf=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Coast/Materials/M_CoastPalm.M_CoastPalm"));
        for (int32 I=0;I<int32(EFinish::Count);++I)
        {
            const auto Finish=EFinish(I);
            const bool Produce=Finish==EFinish::Citrus || Finish==EFinish::Melon || Finish==EFinish::Olive;
            auto* Mesh=Finish==EFinish::Palm ? Palm : Produce ? Round : Cube;
            if (!Mesh) continue;
            auto* Batch=NewObject<UInstancedStaticMeshComponent>(&Actor);
            Batch->SetupAttachment(Actor.GetRootComponent());
            Batch->SetStaticMesh(Mesh);
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Batch->SetCanEverAffectNavigation(false);
            if (Produce) Batch->SetCullDistances(1400,2300);
            if (Finish==EFinish::Palm)
            {
                if (Leaf) for (int Slot=0;Slot<Mesh->GetStaticMaterials().Num();++Slot) Batch->SetMaterial(Slot,Leaf);
            }
            else
            {
                auto* Base=Finish==EFinish::Limestone ? Stone : Finish==EFinish::Timber ? Timber : Flat;
                if (auto* M=Base ? UMaterialInstanceDynamic::Create(Base,Batch) : nullptr)
                {
                    M->SetVectorParameterValue(TEXT("Color"),FLinearColor(Colours[I]));
                    M->SetScalarParameterValue(TEXT("Roughness"),Finish==EFinish::Glass ? .26f : .72f);
                    M->SetScalarParameterValue(TEXT("Metallic"),Finish==EFinish::Brass ? .54f : .02f);
                    Batch->SetMaterial(0,M);
                }
            }
            Batches[I]=Batch;
        }
    }
    ~FStreet()
    {
        // Create each scene proxy once, after its full instance array exists.
        for (auto* Batch : Batches) if (Batch) Batch->RegisterComponent();
    }
    FTransform Plot=FTransform::Identity;
    void Piece(EFinish F,FVector P,FVector Size,FRotator Rot=FRotator::ZeroRotator)
    {
        if (auto* B=Batches[int32(F)]) B->AddInstance(FTransform(Plot.GetRotation()*Rot.Quaternion(),Plot.TransformPosition(P),Size*.01));
    }
    void Span(EFinish F,FVector A,FVector B,double Width,double Depth)
    {
        FVector V=B-A;
        Piece(F,(A+B)*.5,FVector(V.Length()+1.5,Width,Depth),V.Rotation());
    }
    void Tree(FVector Spot,double Scale,double Yaw)
    {
        if (auto* P=Batches[int32(EFinish::Palm)]) P->AddInstance(FTransform(FRotator(0,Yaw,0),Spot,FVector(Scale)));
    }
    void Sign(FVector P,const FText& Label,float Size,float Yaw=180.f)
    {
        auto* T=NewObject<UTextRenderComponent>(&Actor);
        T->SetupAttachment(Actor.GetRootComponent());
        T->SetRelativeLocationAndRotation(Plot.TransformPosition(P),Plot.GetRotation()*FRotator(0,Yaw,0).Quaternion());
        T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(Size); T->SetTextRenderColor(FColor(255,245,210)); T->SetText(Label);
        T->SetCollisionEnabled(ECollisionEnabled::NoCollision); T->RegisterComponent();
    }
    // A shared edge across adjacent triangles keeps promenades and the beach continuous.
    void Ribbon(EFinish Finish,const TArray<TPair<FVector,FVector>>& Sections)
    {
        if (Sections.Num()<2 || !Batches[int32(Finish)]) return;
        UE::Geometry::FDynamicMesh3 Mesh;
        Mesh.EnableAttributes();
        auto* Normals=Mesh.Attributes()->PrimaryNormals();
        auto* UV=Mesh.Attributes()->PrimaryUV();
        auto Tri=[&](FVector A,FVector B,FVector C)
        {
            const auto Cross=FVector::CrossProduct(B-A,C-A);
            if (Cross.SquaredLength()<.000001) return;
            if (Cross.Z<0.) Swap(B,C);
            const auto N=FVector3f(FVector::CrossProduct(B-A,C-A).GetSafeNormal());
            // Unreal renders the clockwise side facing the camera.
            const int I=Mesh.AppendVertex(A),J=Mesh.AppendVertex(C),K=Mesh.AppendVertex(B);
            const int T=Mesh.AppendTriangle(I,J,K);
            Normals->SetTriangle(T,UE::Geometry::FIndex3i(Normals->AppendElement(N),Normals->AppendElement(N),Normals->AppendElement(N)));
            auto Tex=[&](FVector P){return UV->AppendElement(FVector2f(P.X/225.,P.Y/225.));};
            UV->SetTriangle(T,UE::Geometry::FIndex3i(Tex(A),Tex(C),Tex(B)));
        };
        for (int32 I=1;I<Sections.Num();++I)
        {
            const auto& P=Sections[I-1];const auto& Q=Sections[I];
            Tri(P.Key,Q.Key,Q.Value);Tri(P.Key,Q.Value,P.Value);
        }
        auto* Comp=NewObject<UDynamicMeshComponent>(&Actor);
        Comp->SetupAttachment(Actor.GetRootComponent());Comp->SetCanEverAffectNavigation(false);
        Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);Comp->SetCastShadow(false);
        Comp->SetMaterial(0,Batches[int32(Finish)]->GetMaterial(0));
        Comp->SetMesh(MoveTemp(Mesh));Comp->RegisterComponent();
    }
private:
    ACoastCabJourney& Actor;
    UInstancedStaticMeshComponent* Batches[int32(EFinish::Count)]{};
};
using F=EFinish;
FVector RoadPoint(double X,Road R,double Across,double Lift=0.)
{
    const auto S=FCoastCabRoute::Slope(X,R);
    return FVector(X,FCoastCabRoute::Center(X,R),FCoastCabRoute::Height(X,R)+Lift)+FVector(-S,1.,0.).GetSafeNormal()*Across;
}
void LayRoad(FStreet& Set,double From,double To,Road R)
{
    const int Segments=FMath::CeilToInt((To-From)/215.);
    for (int I=0;I<Segments;++I)
    {
        const double X=FMath::Lerp(From,To,double(I)/Segments), N=FMath::Lerp(From,To,double(I+1)/Segments);
        const double Separation=std::abs(FCoastCabRoute::Center(X,Road::Market)-FCoastCabRoute::Center(X,Road::Harbor));
        // A shallow overlap makes both curved road beds continuous at the junction.
        auto A=RoadPoint(X,R,0,-9.), B=RoadPoint(N,R,0,-9.);
        Set.Span(F::Asphalt,A-(B-A).GetSafeNormal()*4.,B+(B-A).GetSafeNormal()*4.,832.,18.);
        if (I%3!=2 && (R!=Road::Market || Separation>110.))
            Set.Span(F::Stripe,RoadPoint(X+17,R,0,1.4),RoadPoint(N-17,R,0,1.4),9.,1.);
        for (const int Side : {-1,1})
        {
            if (R!=Road::Unchosen && Separation<855. && (R==Road::Harbor ? Side==1 : Side==-1)) continue;
            Set.Span(F::Limestone,RoadPoint(X,R,Side*428.,4.),RoadPoint(N,R,Side*428.,4.),23.,12.);
            if (R==Road::Harbor && Side==-1)
            {
                Set.Span(F::Salt,RoadPoint(X,R,-450.,84.),RoadPoint(N,R,-450.,84.),12.,9.);
                Set.Span(F::Lagoon,RoadPoint(X,R,-450.,46.),RoadPoint(N,R,-450.,46.),8.,7.);
                Set.Piece(F::Limestone,RoadPoint(X,R,-450.,39.),FVector(17,19,80));
                if (I%4==0) Set.Piece(F::Limestone,RoadPoint(X,R,0,-254.),FVector(63,550,470),FRotator(0,(B-A).Rotation().Yaw,0));
            }
        }
    }
}

void Arcade(FStreet& Set,FVector P,int Bays,EFinish Walls,EFinish Awning)
{
    const double W=Bays*225.+75.;
    Set.Piece(Walls,P+FVector(0,42,251),FVector(W,450,502));
    Set.Piece(F::Limestone,P+FVector(0,-200,21),FVector(W+85,208,42));
    Set.Piece(Awning,P+FVector(0,35,511),FVector(W+52,505,24));
    Set.Piece(F::Salt,P+FVector(0,-193,415),FVector(W+32,52,25));
    for (int K=0;K<Bays;++K)
    {
        const double U=(K-(Bays-1)*.5)*225.;
        Set.Piece(F::Glass,P+FVector(U,-188,162),FVector(175,12,245));
        Set.Piece(F::Brass,P+FVector(U,-197,167),FVector(7,9,248));
        Set.Piece(F::Limestone,P+FVector(U,-204,85),FVector(183,26,11));
        for (int J=0;J<6;++J)
            Set.Piece(J%2 ? F::Salt : Awning,P+FVector(U+(J-2.5)*32.,-239,302),FVector(33,113,12),FRotator(0,0,11));
        Set.Piece(F::Timber,P+FVector(U-98,-284,152),FVector(10,10,285));
        Set.Piece(F::Glass,P+FVector(U,-188,377),FVector(105,12,52));
    }
}
void BuildQuayside(FStreet& S)
{
    using Strip=TArray<TPair<FVector,FVector>>;
    Strip Grass, UpperBeach, Foreshore, LandWalk, LeftWalk, MarketWalk;
    // A protected cove cuts inland beneath the causeway. Two broad sand bands taper
    // into the existing photographed harbor water. The far bank curves past the map room.
    for (int X=-12000;X<=56000;X+=180)
    {
        const double Cove=1550.*std::exp(-FMath::Square((X-7650.)/3900.));
        const double Bank=-1550.+Cove+195.*std::sin(X*.00039)+118.*std::sin(X*.00088);
        const double Dune=75.+32.*std::sin(X*.00081);
        const FVector A(X,Bank-Dune-112.,-64.),B(X,Bank-Dune,-30.),C(X,Bank,-10.);
        Foreshore.Emplace(A,B); UpperBeach.Emplace(B,C); Grass.Emplace(C,FVector(X,44000.,-10.));
    }
    S.Ribbon(F::Lawn,Grass);S.Ribbon(F::Sand,UpperBeach);S.Ribbon(F::Ochre,Foreshore);
    for (int X=-1250;X<=18850;X+=90)
    {
        const Road R=X>FCoastCabRoute::Fork && X<FCoastCabRoute::Merge ? Road::Market : Road::Unchosen;
        // Market-side pavements continue right through each plot to the shop arcade.
        LandWalk.Emplace(RoadPoint(X,R,439.,8.),RoadPoint(X,R,1150.,8.));
        if (X<FCoastCabRoute::Fork-100. || X>FCoastCabRoute::Merge+100.)
        {
            LeftWalk.Emplace(RoadPoint(X,R,-438.,8.),RoadPoint(X,R,-776.,8.));
        }
        else if (!LeftWalk.IsEmpty()) { S.Ribbon(F::Limestone,LeftWalk); LeftWalk.Reset(); }
        if (X>4780 && X<10200)
            MarketWalk.Emplace(RoadPoint(X,R,-439.,8.),RoadPoint(X,R,-955.,8.));
    }
    S.Ribbon(F::Limestone,LandWalk);S.Ribbon(F::Limestone,MarketWalk);S.Ribbon(F::Limestone,LeftWalk);
    // Low offshore islands break the open horizon. The water remains the original
    // shared harbor water mesh, with wave detail and the same sky reflections.
    for (int Isle=0;Isle<3;++Isle)
    {
        Strip Back,Shore;
        const double Start=-9100.+Isle*18600.,Spread=10800.+Isle*2400.;
        for (int I=0;I<=52;++I)
        {
            const double T=I/52.,A=T*UE_DOUBLE_PI,H=std::sin(A);
            const double X=Start+Spread*T,Y=-4300.-Isle*1520.+H*(155.+95.*std::sin(A*3.));
            const double Ridge=H*(69.+48.*std::sin(A*2.8+Isle)+26.*std::sin(A*7.));
            const FVector Edge(X,Y,-56.),Crest(X,Y-252.*H,-51.+Ridge),Far(X,Y-1030.*H,-56.);
            Shore.Emplace(Edge,Crest);Back.Emplace(Crest,Far);
        }
        S.Ribbon(F::Ochre,Shore);S.Ribbon(F::Lawn,Back);
    }
}
void ProduceCrate(FStreet& S,FVector P,EFinish Fruit,double Width)
{
    S.Piece(F::Timber,P+FVector(0,0,7),{Width,43,14});
    for (int Side:{-1,1}) S.Piece(F::Ochre,P+FVector(0,Side*22,17),{Width+3,4,19});
    for (int C=0;C<6;++C) for (int R=0;R<3;++R)
    {
        const double X=(C-2.5)*Width/6.,Y=(R-1)*12.+2.*std::sin(C+.5*R);
        const double D=10.+2.*std::sin(C*3.+R);
        S.Piece(Fruit,P+FVector(X,Y,22.+3.*std::cos(R+C)),{D,D,D});
    }
}
// Five rooflines keep neighbouring shops from reading as one repeated box.
void ShopRoof(FStreet& S,int32 I,int Bays,double W,double Height,double Depth,EFinish Wall,EFinish Trim)
{
    const double L=-W/2.+16., R=W/2.-16., Top=Height+27.;
    switch ((I*7+3)%5)
    {
    case 0: // A stepped gable parapet faces the street, with a round window.
        for (int K=0;K<3;++K)
            S.Piece(K%2?Trim:Wall,{0,6,Top+20.+K*40.},{W*(.80-.25*K),28,40});
        S.Piece(Trim,{0,-9,Top+104.},{W*.26+18,32,10});
        S.Piece(F::Glass,{0,-9,Top+44.},{38,4,38});
        break;
    case 1: // A pitched tile roof, ridge along the street, closed at both ends.
    {
        const double Rise=FMath::Min(150.,.42*Depth);
        for (double Eave:{-14.,Depth+14.})
            S.Span(F::Terra,{0,Eave,Top-4.},{0,Depth*.5,Top+Rise},W+40,10);
        for (double Side:{L,R})
            for (int K=0;K<4;++K)
                S.Piece(Wall,{Side,Depth*.5,Top+Rise*(K+.5)/4.-6.},{30,Depth*(1.-(K+.5)/4.),Rise/4.});
        break;
    }
    case 2: // A corner clock tower rises above the parapet.
    {
        const double X=(I%2?R:L)-(I%2?38.:-38.);
        S.Piece(Wall,{X,28,Top+90.},{92,92,180});
        S.Piece(Trim,{X,28,Top+186.},{112,112,14});
        S.Piece(F::Salt,{X,28,Top+218.},{70,70,50});
        S.Piece(F::Brass,{X,-19,Top+120.},{46,3,46});
        S.Piece(F::Timber,{X,-21,Top+120.},{4,2,30});
        break;
    }
    case 3: // A deep balcony with turned posts on the upper floor.
        if (Height>420.)
        {
            S.Piece(F::Timber,{0,-58,Height-150.},{W-30,96,10});
            S.Span(Trim,{L+4,-102,Height-110.},{R-4,-102,Height-110.},5.,6.);
            for (int K=0;K<=Bays*4;++K)
                S.Piece(Trim,{FMath::Lerp(L+4.,R-4.,double(K)/(Bays*4)),-102,Height-128.},{4,4,36});
        }
        S.Piece(Trim,{0,-4,Top+8.},{W+60,40,14});
        break;
    default: // A cornice with dentils and a timber water tank on the roof.
        for (int K=0;K<int(W/26.);++K)
            S.Piece(Trim,{-W/2.+13.+K*26.,-16,Top-14.},{12,14,12});
        S.Piece(F::Timber,{(I%2?-1.:1.)*W*.22,Depth*.6,Top+86.},{86,86,96});
        S.Piece(Trim,{(I%2?-1.:1.)*W*.22,Depth*.6,Top+140.},{96,96,12});
        for (double U:{-34.,34.}) for (double V:{-34.,34.})
            S.Piece(F::Timber,{(I%2?-1.:1.)*W*.22+U,Depth*.6+V,Top+20.},{8,8,40});
        break;
    }
}

void Shop(FStreet& S,int32 I,int Bays,double Height,double Depth,EFinish Wall,EFinish Trim,const TCHAR* Name)
{
    const double W=Bays*175.+80., L=-W/2.+16., R=W/2.-16.;
    // Depth and recessed doors are physical. Sunlight falls between the footway,
    // awning, front piers and rear counter instead of sitting on a single plane.
    S.Piece(F::Limestone,{0,Depth*.45,3},{W+28,Depth+112.,12});
    S.Piece(Wall,{0,Depth-16,Height*.5},{W,32,Height});
    for (double Side:{L,R})
    {
        S.Piece(Wall,{Side,Depth*.5,Height*.5},{32,Depth,Height});
        S.Piece(F::Limestone,{Side,-8,129},{42,62,254});
    }
    S.Piece(F::Timber,{0,Depth*.58,133},{W-57,35,250});
    for (int K=0;K<Bays;++K)
    {
        const double X=(K-(Bays-1)*.5)*175.;
        S.Piece(F::Glass,{X,Depth*.58-20,138},{123,7,175});
        S.Piece(F::Brass,{X+21,Depth*.58-24,140},{4,3,172});
        if (K!=Bays-1) S.Piece(Wall,{X+85,13,121},{22,55,225});
    }
    S.Piece(Wall,{0,22,(Height+245.)*.5},{W,50,Height-245.});
    S.Piece(Trim,{0,-9,268},{W+18,25,46});
    S.Sign({0,-24,270},FText::FromString(Name),24.,-90.f);
    S.Piece(F::Salt,{0,Depth*.50,Height+10.},{W+30,Depth+44,20});
    S.Piece(Trim,{0,Depth*.50,Height+23.},{W+42,Depth+54,8});
    ShopRoof(S,I,Bays,W,Height,Depth,Wall,Trim);
    const int Panels=FMath::CeilToInt(W/44.);
    if (I%3!=1)
    {
        for(int J=0;J<Panels;++J)
            S.Piece(J%2?F::Salt:Trim,{(J-(Panels-1)*.5)*W/Panels,-56,230},{W/Panels+1.,112,9},FRotator(0,0,-12));
        S.Piece(Trim,{0,-108,212},{W+4,8,16});
        for(double Side:{L,R}) S.Piece(F::Timber,{Side,-103,115},{9,9,213});
    }
    else
    {
        S.Piece(Trim,{0,-66,236},{W+42,158,20});
        for(double Side:{L,R}) S.Span(F::Timber,{Side,-14,174},{Side,-126,228},8.,11.);
    }
    if (Height>430.)
    {
        for (int K=0;K<Bays;++K)
        {
            const double X=(K-(Bays-1)*.5)*175.;
            S.Piece(F::Glass,{X,-5,Height-85},{94,12,98});
            S.Piece(F::Salt,{X,-18,Height-140},{106,30,8});
            S.Piece(F::Timber,{X,-14,Height-85},{5,6,98});
        }
        if (I%2==0)
        {
            S.Piece(F::Limestone,{0,-33,Height-146},{W-52,92,12});
            S.Span(Trim,{L+22,-74,Height-92},{R-22,-74,Height-92},7.,6.);
            for(int K=0;K<Bays*3;++K)
                S.Piece(Trim,{FMath::Lerp(L+25,R-25,double(K)/(Bays*3-1)),-74,Height-118},{4,4,51});
        }
    }
    if (I%3==0)
    {
        S.Piece(F::Timber,{0,-45,47},{W*.62,60,12});
        for(double U:{-.24,.24}) S.Piece(Trim,{U*W,-45,27},{13,48,40});
        ProduceCrate(S,{-W*.16,-45,54},F::Citrus,W*.27); ProduceCrate(S,{W*.15,-45,54},F::Olive,W*.27);
    }
    if (I%3==1)
    {
        for(int J=0;J<3;++J) S.Piece(F::Timber,{R-76.+J*7.,-61.,22.+38.*J},{95,62,35},FRotator(0,J*4,0));
        S.Piece(F::Salt,{L+64,82,97},{80,40,168});S.Piece(Trim,{L+64,59,139},{64,6,35});
    }
    if (I%3==2)
    {
        S.Piece(Trim,{0,-50,63},{112,55,12});
        for(double U:{-43.,43.}) S.Piece(F::Brass,{U,-50,34},{7,9,55});
        S.Piece(F::Ochre,{L+85,-51,31},{64,67,52});S.Piece(F::Melon,{L+85,-55,62},{40,34,25});
    }
}
void MarketDistrict(FStreet& S)
{
    const TCHAR* Names[]={TEXT("NET LOFT"),TEXT("MORNING POST"),TEXT("BAY GROCER"),TEXT("CITRUS"),TEXT("FERRY PRINTS"),TEXT("TIDE BOOKS"),TEXT("MARKET"),TEXT("NORTH QUAY"),TEXT("DOCK PAPER"),TEXT("SAIL LOFT"),TEXT("COAST SUPPLY"),TEXT("CHART SHOP")};
    for(int I=0;I<12;++I)
    {
        const double X=3060.+I*744.,At=I%4==2 ? 895. : I%4==3 ? 958. : 850.;
        S.Plot=FTransform(FRotator(0,FMath::RadiansToDegrees(std::atan(FCoastCabRoute::Slope(X,Road::Market))),0),RoadPoint(X,Road::Market,At,9.));
        const double Heights[]={385,506,355,570,429,490};
        // Box finishes only: Citrus, Melon and Olive render as round produce.
        const EFinish Walls[]={F::Apricot,F::Limestone,F::Salt,F::Ochre,F::Sand,F::Terra,F::Lagoon};
        const EFinish Trim[]={F::Lagoon,F::Terra,F::Lagoon,F::Timber,F::Terra,F::Salt,F::Apricot};
        const int Look=(I*3+1)%7;
        Shop(S,I,I%4==0?4:3,Heights[(I*5)%6],340.+57.*(I%4),Walls[Look],Trim[Look],Names[I]);
        S.Plot=FTransform::Identity;
    }
    for(int I=0;I<4;++I)
    {
        const double X=5560.+I*1010.;
        const double Yaw=FMath::RadiansToDegrees(std::atan(FCoastCabRoute::Slope(X,Road::Market)))+180.;
        S.Plot=FTransform(FRotator(0,Yaw,0),RoadPoint(X,Road::Market,-790.,9.));
        const TCHAR* Stalls[]={TEXT("TIDE TEA"),TEXT("ROPE WORKS"),TEXT("PIER FRUIT"),TEXT("SHELL STUDIO")};
        Shop(S,I+2,2+(I%2),330.+50.*I,255.+29.*I,I%2?F::Terra:F::Lagoon,I%2?F::Timber:F::Apricot,Stalls[I]);
        S.Plot=FTransform::Identity;
    }
    for(int I=0;I<3;++I)
    {
        const double X=12480.+I*1490.;
        S.Plot=FTransform(FRotator(0,FMath::RadiansToDegrees(std::atan(FCoastCabRoute::Slope(X,Road::Unchosen))),0),RoadPoint(X,Road::Unchosen,895.,9.));
        const TCHAR* NamesAtQuay[]={TEXT("FERRY EXCHANGE"),TEXT("BAY CAFE"),TEXT("HARBOUR RECORDS")};
        Shop(S,I+1,3-I%2,340.+I*62.,410.,I==0?F::Apricot:F::Salt,I==1?F::Terra:F::Lagoon,NamesAtQuay[I]);
        S.Plot=FTransform::Identity;
    }
    for(double X:{4200.,8040.,11325.,15450.})
    {
        const auto R=X<FCoastCabRoute::Merge ? Road::Market : Road::Unchosen;
        const double Yaw=FMath::RadiansToDegrees(std::atan(FCoastCabRoute::Slope(X,R)));
        for(int J=-4;J<=4;++J)
            S.Piece(F::Salt,RoadPoint(X,R,J*85.,1.2),{114,41,1.},FRotator(0,Yaw,0));
    }
}

}
void ACoastCabJourney::BuildStreet()
{
    FStreet S(*this);
    // The land drops at the harbor branch. The elevated deck remains on piers
    // above the water. Palm shadows, roof stripes and balcony openings mark distance.
    BuildQuayside(S);
    LayRoad(S,-1000.,FCoastCabRoute::Fork,Road::Unchosen);
    LayRoad(S,FCoastCabRoute::Fork,FCoastCabRoute::Merge,Road::Harbor);
    LayRoad(S,FCoastCabRoute::Fork,FCoastCabRoute::Merge,Road::Market);
    LayRoad(S,FCoastCabRoute::Merge,FCoastCabRoute::End+700.,Road::Unchosen);
    for (int I=0;I<18;++I)
    {
        const double X=250.+I*994.;
        const auto R=X>FCoastCabRoute::Fork && X<FCoastCabRoute::Merge ? Road::Market : Road::Unchosen;
        S.Tree(RoadPoint(X,R,665.+90.*std::sin(I*2.)),.82+.16*std::sin(I*.76),I*67.);
        if (I%3==0) S.Tree(RoadPoint(X+235.,R,824.),.70,I*43.);
    }
    MarketDistrict(S);
    // Enamel transit lamps and bronze caps give the bypass a local rhythm.
    for (int I=0;I<8;++I)
    {
        const double X=600.+I*2110.;
        const auto R=X>FCoastCabRoute::Fork && X<FCoastCabRoute::Merge ? Road::Market : Road::Unchosen;
        auto P=RoadPoint(X,R,495.);
        S.Piece(F::Limestone,P+FVector(0,0,17),FVector(43,43,34));
        S.Piece(F::Lagoon,P+FVector(0,0,178),FVector(12,12,330));
        S.Span(F::Brass,P+FVector(0,0,331),P+FVector(0,-76,359),9.,10.);
        S.Piece(F::Salt,P+FVector(0,-84,350),FVector(24,44,17));
    }
    // The dock stand and its canvas shade remain visible when A pulls away.
    Arcade(S,FVector(185,1180,-9.),2,F::Limestone,F::Lagoon);
    S.Tree(FVector(-245,-647,-12),.79,28.);
    // Berths give the causeway and the lookout a legible waterline. Each boat has
    // a narrowing bow and transom, an inset wheelhouse and a canvas wheelhouse roof.
    for(int I=0;I<8;++I)
    {
        const double X=2900.+I*1620.,Y=-2250.-470.*std::sin(I*.83)-265.*(I%2);
        const FVector P(X,Y,-54.);const double L=342.+I%3*38., W=128.+(I%2)*18.;
        const double Off[]={-.50,-.43,-.12,.22,.40,.50},Breadth[]={.30,.46,.50,.47,.31,.035};
        TArray<TPair<FVector,FVector>> Deck,Port,Starboard;
        for(int J=0;J<6;++J)
        {
            FVector Side=P+FVector(Off[J]*L,Breadth[J]*W,32.+7.*(J==5));
            FVector Other=Side-FVector(0,Breadth[J]*W*2.,0);
            Deck.Emplace(Other,Side);
            Port.Emplace(Side,Side+FVector(0,-12,-38));Starboard.Emplace(Other+FVector(0,12,-38),Other);
        }
        S.Ribbon(F::Timber,Deck);S.Ribbon(I%2?F::Salt:F::Lagoon,Port);S.Ribbon(I%2?F::Salt:F::Lagoon,Starboard);
        S.Piece(F::Salt,P+FVector(-14,0,57),{L*.41,W*.66,45});
        S.Piece(F::Glass,P+FVector(-15,0,92),{L*.36,W*.58,31});
        S.Piece(I%2?F::Terra:F::Lagoon,P+FVector(-15,0,112),{L*.46,W*.76,9});
        S.Piece(F::Brass,P+FVector(-79,0,159),{5,5,98});
        S.Piece(F::Timber,P+FVector(-18,W*.58+37,25),{L+110,46,15});
        for(int End:{-1,1}) S.Piece(F::Timber,P+FVector(End*L*.48,W*.58+33,28),{14,14,120});
    }
    auto RoadSign=[&](FVector P,FText Label)
    {
        S.Piece(F::Timber,P+FVector(0,0,109),FVector(18,18,218));
        S.Piece(F::Lagoon,P+FVector(0,0,215),FVector(14,353,78));
        S.Sign(P+FVector(-8,0,215),Label,31.);
    };
    RoadSign(RoadPoint(2240,Road::Unchosen,-487.),NSLOCTEXT("CoastCab","ForkSign","HARBOR   /   MARKET"));
    RoadSign(RoadPoint(13440,Road::Unchosen,-486.),NSLOCTEXT("CoastCab","LookSign","TIDE LOOKOUT"));
    S.Piece(F::Timber,RoadPoint(14060,Road::Unchosen,-659.,5.),FVector(900,435,20));
    for (int I=0;I<5;++I)
        S.Piece(F::Salt,RoadPoint(13670.+I*190.,Road::Unchosen,-880.,60.),FVector(14,16,115));
    S.Span(F::Lagoon,RoadPoint(13670,Road::Unchosen,-880.,110.),RoadPoint(14430,Road::Unchosen,-880.,110.),13.,11.);
    for (int I=0;I<2;++I)
    {
        auto P=RoadPoint(13900.+I*310.,Road::Unchosen,-720.,55.);
        S.Piece(F::Timber,P,FVector(170,48,12)); S.Piece(F::Timber,P+FVector(0,24,25),FVector(170,8,46));
        for (int A:{-1,1}) S.Piece(F::Brass,P+FVector(A*59,0,-23),FVector(10,24,46));
    }
    // Limestone map room opens toward the pull-up. The doorway corresponds
    // to the interior hand-off (22580,-5480 world).
    const FVector Door(17580,-680,0);
    S.Piece(F::Limestone,Door+FVector(0,-245,255),FVector(1510,490,510));
    S.Piece(F::Lagoon,Door+FVector(0,-232,523),FVector(1580,550,39));
    S.Piece(F::Glass,Door+FVector(0,6,135),FVector(170,12,270));
    S.Piece(F::Brass,Door+FVector(0,15,133),FVector(8,10,263));
    S.Piece(F::Lagoon,Door+FVector(0,62,330),FVector(620,165,36));
    for (int Side:{-1,1})
    {
        S.Piece(F::Limestone,Door+FVector(245*Side,115,150),FVector(42,42,300));
        for (int K=0;K<3;++K)
            S.Piece(F::Glass,Door+FVector((340+K*134)*Side,6,244),FVector(86,12,180));
    }
    S.Sign(Door+FVector(0,20,399),NSLOCTEXT("CoastCab","MapSign","COASTAL MAP ROOM"),49.,90.f);
}
