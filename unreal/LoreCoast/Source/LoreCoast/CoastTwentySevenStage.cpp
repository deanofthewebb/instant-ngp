#include "CoastTwentySevenModel.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "CoastPhraseTray.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace CoastBench;
using TwentySeven=FCoastTwentySevenPuzzle;
using Action=FCoastTwentySevenPuzzle::EAction;

namespace
{
// This mission's friends stand at seven tenths of the crew's toy scale, so that Twenty-Seven,
// nine cells tall, fits the frame. Cells and faces use the same factor.
constexpr double Mini=Scale*.7;
// One cell of the model, the table top, the stands' tops, the height a Nine lifts its layer by
// and the wall chart's tile pitch, in toy-scale centimetres.
constexpr double Block=22., TableTop=30., StandTop=10., LiftBy=94., ChartStep=30.;
constexpr float LiftTilt=70.f;
const FVector ModelBase(0,-30,TableTop+1.), ChartCentre(0,112,150), HomeFloor(130,75,0);
const FColor Oak(176,128,86),DarkOak(112,78,52),Plaster(226,214,190),Wainscot(92,116,112),Sky(168,208,226),Slate(54,63,72),
    Paper(236,226,200),Brass(188,143,80),Sea(52,120,168),Meadow(104,158,84),Trail(236,186,78),Rug(150,70,58);

// Cells count along the rows from the bottom; column 0 stands on the left (+X, screen left).
FVector Local(int Id) { return FVector((1-Id%3)*80.*Mini,0,(76.+80.*(Id/3))*Mini); }
// Twenty-Seven and Eighteen stand on the left. Eighteen's two Nines stay there side by side,
// and the Nine that left first stands on the right. Each Nine has a stand for its layer, well in
// front of it beside the table: from the camera, a layer on a stand just in front of a friend
// would hide the friend's bottom row of cells.
FVector NineFloor(int Nine) { return FVector(Nine==0 ? 172. : Nine==1 ? 98. : -130.,75,0); }
FVector StandSpot(int Layer) { return FVector(NineFloor(Layer).X,-30,StandTop); }
// Lifted, a layer is held up nearer its Nine and just above the Nine's head.
FVector LookSpot(int Layer) { return FVector(NineFloor(Layer).X,20,StandTop+LiftBy); }
// A plate's cells count along the rows from the front edge, column 0 on the left.
FVector OnPlate(int K,double Step,double Z) { return FVector((1-K%3)*Step,(K/3-1)*Step,Z); }
FColor CellColor(TwentySeven::ECell Kind)
{
    return Kind==TwentySeven::ECell::Water ? Sea : Kind==TwentySeven::ECell::Land ? Meadow : Trail;
}
// Each layer's tray has its own colour: deep blue for the seabed, sand for the shore, earth for the hilltops.
FColor RimColor(int Layer) { return Layer==TwentySeven::Bed ? FColor(40,72,112) : Layer==TwentySeven::Shore ? FColor(214,190,140) : FColor(124,98,64); }
}

void ACoastTwentySevenModel::Build()
{
    auto* Root=GetRootComponent();
    auto* Cube=BasicShape(TEXT("Cube"));auto* Ball=BasicShape(TEXT("Sphere"));
    auto Box=[&](USceneComponent* P,FVector At,FVector Size,FColor Color,float Metal=0.f,float Rough=.62f)
    {
        return CoastBench::Solid(*this,P,Cube,At,Size,Color,Metal,Rough);
    };
    auto Scene=[&](USceneComponent* P,FVector At)
    {
        auto* C=Part<USceneComponent>(*this,P);C->SetRelativeLocation(At);return C;
    };
    // The chart room: a boarded floor with a rug, and a plaster wall with a wainscot and two windows on the inlet.
    Box(Root,{0,40,-2},{1100,640,4},Oak,0.f,.7f);
    for (double Y=-200.;Y<230.;Y+=54.) Box(Root,{0,Y,.05},{1100,1,.3},DarkOak);
    Box(Root,{0,-24,.3},{196,150,.6},Rug,0.f,.9f);
    Box(Root,{0,236,170},{1100,12,340},Plaster,0.f,.9f);
    Box(Root,{0,229,45},{1100,2,90},Wainscot,0.f,.8f);
    Box(Root,{0,227.5,92},{1100,5,4},DarkOak);
    for (double S:{-1.,1.})
    {
        Box(Root,{S*300,228.5,180},{130,3,130},DarkOak);
        Box(Root,{S*300,226.6,198},{116,1,80},Sky,0.f,.35f);
        Box(Root,{S*300,226.6,138},{116,1,40},Sea,0.f,.3f);
        Box(Root,{S*300,225.8,178},{4,1,118},DarkOak);
        Box(Root,{S*300,225.8,158},{116,1,4},DarkOak);
    }
    // The chart table, with the slate base the model is built on.
    Box(Root,{0,-30,TableTop-2.},{108,96,4},Oak,0.f,.5f);
    for (double X:{-47.,47.}) for (double Y:{-71.,11.}) Box(Root,{X,Y,(TableTop-4.)*.5},{5,5,TableTop-4.},DarkOak);
    Box(Root,ModelBase-FVector(0,0,.5),{3*Block+8.,3*Block+8.,1},Slate,.1f,.5f);

    int Found=0;
    for (int L=0;L<3;++L)
    {
        // A low stand beside the table, in line with its Nine, holds each layer until the layer goes onto the model.
        Box(Root,{StandSpot(L).X,StandSpot(L).Y,StandTop*.5},{3*Block+2.,3*Block+2.,StandTop},DarkOak);
        // A layer: nine cells on a tray, three by three, each one land, water or path.
        Plate[L]=Scene(Root,StandSpot(L));
        auto* Tray=Plate[L].Get();
        Box(Tray,{0,0,1},{3*Block,3*Block,2},RimColor(L),0.f,.5f);
        for (int K=0;K<9;++K)
        {
            const auto Kind=TwentySeven::CellAt(L,K);
            auto* Piece=Box(Tray,OnPlate(K,Block,11),{Block-2.,Block-2.,18},CellColor(Kind),0.f,Kind==TwentySeven::ECell::Water ? .3f : .7f);
            if (Kind==TwentySeven::ECell::Path && Found<3) PathBlock[Found++]=Piece;
        }
        // Brass studs on the front edge count the layer: one for the seabed, two for the shore, three for the hilltops.
        for (int N=0;N<=L;++N) CoastBench::Solid(*this,Tray,Ball,{(L*.5-N)*10.,-1.5*Block-.2,11},{5,2,5},Brass,.6f,.35f);
    }

    // The wall chart stands behind the table and shows the model from above: nine tiles, and never more.
    // Three lamps beside it count the layers on the model, each in its tray's colour.
    auto* Chart=Scene(Root,ChartCentre);
    Chart->SetRelativeRotation(FQuat(FVector::XAxisVector,FMath::DegreesToRadians(80.f)));
    Box(Chart,{-8,0,-1},{128,106,2},DarkOak);
    Box(Chart,{0,0,.3},{98,98,1},Paper,0.f,.8f);
    Box(Chart,{-62,0,.3},{14,98,1},Slate);
    for (int K=0;K<9;++K) Tile[K]=Box(Chart,OnPlate(K,ChartStep,1.2),{ChartStep-3.,ChartStep-3.,1.4},Slate,0.f,.5f);
    for (int I=0;I<3;++I) Lamp[I]=CoastBench::Solid(*this,Chart,Ball,{-62,(I-1)*ChartStep,1.6},{9,9,4},Slate,0.f,.4f);
    for (double S:{-1.,1.}) Box(Root,{S*44-8,ChartCentre.Y+8,74},{5,5,148},DarkOak);

    auto Light=[&](FVector At,float Lumens,FColor Tint,float Radius)
    {
        auto* L=Part<UPointLightComponent>(*this,Root);L->SetRelativeLocation(At);
        L->IntensityUnits=ELightUnits::Lumens;L->SetIntensity(Lumens);L->SetAttenuationRadius(1000.f);
        L->SetLightColor(Tint);L->SetSourceRadius(Radius);L->SetCastShadows(false);
    };
    Light({0,-150,340},240.f,FColor(255,232,200),70.f);
    Light({-240,80,260},80.f,FColor(196,222,240),80.f);
    Light({240,80,260},80.f,FColor(196,222,240),80.f);
    Light({0,200,250},95.f,FColor(255,226,190),60.f);
}

void ACoastTwentySevenModel::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=CoastBench::Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    for (int Id=0;Id<27;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Mini));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,FVector::ZeroVector);
        };
        // Every cell has a skin for each friend it can be part of: Twenty-Seven, Eighteen (the lower eighteen) and a Nine.
        WholeSkin[Id]=Body(CoastBench::Model(TEXT("TwentySeven"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        if (Id<18) EighteenSkin[Id]=Body(CoastBench::Model(TEXT("Eighteen"),FString::Printf(TEXT("Cell%02d"),TwentySeven::IndexInGroup(Id,2)+1)));
        NineSkin[Id]=Body(CoastBench::Model(TEXT("Nine"),FString::Printf(TEXT("Cell%02d"),TwentySeven::IndexInGroup(Id,3)+1)));
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* F=Shape(*this,Root,Mesh,FVector::ZeroVector);
        F->SetRelativeScale3D(FVector(Mini));F->SetRelativeRotation(Facing);return F;
    };
    WholeFace=Face(CoastBench::Model(TEXT("TwentySeven"),TEXT("Features")));
    EighteenFace=Face(CoastBench::Model(TEXT("Eighteen"),TEXT("Features")));
    for (int G=0;G<3;++G) NineFace[G]=Face(CoastBench::Model(TEXT("Nine"),TEXT("Features")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Twenty-Seven's model needs the prepared Twenty-Seven, Eighteen and Nine packages."));
}

void ACoastTwentySevenModel::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const int Next=P.Parts;
    auto End=[&](int Id)
    {
        // Twenty-Seven, and Eighteen after it, stand on the left; a Nine stands behind its own stand.
        if (Next==1 || (Next==2 && Id<18)) return HomeFloor+Local(Id);
        return NineFloor(TwentySeven::NineForCell(Id))+Local(TwentySeven::IndexInGroup(Id,3));
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First;
        Before=First ? Next : Pose;
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<27;++Id) From[Id]=First ? End(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.85f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    // The friends from before show for the first half of a change, the new ones after it.
    const int Stage=bTransition && T<.49f ? Before : Pose;
    for (int Id=0;Id<27;++Id)
    {
        const FVector To=End(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // Splitting, the cells that leave fly apart and hop to their place; rejoining, they hop back.
        if (!From[Id].Equals(To,.5) && T<1.f) At.Z+=FMath::Sin(PI*U)*(30.+2.*(Id%9));
        Units[Id]->SetRelativeLocation(At);
        WholeSkin[Id]->SetVisibility(Stage==1);
        if (Id<18) EighteenSkin[Id]->SetVisibility(Stage==2);
        NineSkin[Id]->SetVisibility(Stage==3 || (Stage==2 && Id>=18));
    }
    const bool Swapping=bTransition && T>.025f && T<.96f;
    const FVector Feet=Units[0]->GetRelativeLocation()-Local(0);
    WholeFace->SetRelativeLocation(Feet);WholeFace->SetVisibility(Stage==1 && !Swapping);
    EighteenFace->SetRelativeLocation(Feet);EighteenFace->SetVisibility(Stage==2 && !Swapping);
    for (int G=0;G<3;++G)
    {
        NineFace[G]->SetRelativeLocation(Units[G*9]->GetRelativeLocation()-Local(0));
        NineFace[G]->SetVisibility((Stage==3 || (Stage==2 && G==2)) && !Swapping);
    }
}

void ACoastTwentySevenModel::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    PoseCast(Dt);
    bool Resting=true;
    for (int L=0;L<3;++L)
    {
        // A layer lies on the model at its level, is held up by its Nine, or waits on its stand.
        const int Level=P.LevelOf(L);
        const bool Up=Level<0 && P.Lifted==L;
        const FVector Goal=Level>=0 ? ModelBase+FVector(0,0,Block*Level) : Up ? LookSpot(L) : StandSpot(L);
        if (First) {PlateFrom[L]=PlateGoal[L]=Goal;PlateClock[L]=1.f;Tilt[L]=Up ? LiftTilt : 0.f;}
        else if (!PlateGoal[L].Equals(Goal,.1))
        {
            PlateFrom[L]=Plate[L]->GetRelativeLocation();PlateGoal[L]=Goal;PlateClock[L]=0.f;
        }
        const FVector A=PlateFrom[L],B=PlateGoal[L];
        // Between a stand and the model a layer slides in an arc; on the model, two layers change places.
        const bool Slide=FMath::Abs(A.X-B.X)>1.,Trade=!Slide && FMath::Abs(A.X)<1. && FMath::Abs(A.Z-B.Z)>1.;
        PlateClock[L]=FMath::Min(1.f,PlateClock[L]+Dt/(Slide ? .9f : Trade ? 1.5f : .5f));
        Resting &= PlateClock[L]>=1.f;
        const float U=FMath::SmoothStep(0.f,1.f,PlateClock[L]);
        FVector At=FMath::Lerp(A,B,U);
        if (Slide) At.Z+=60.*FMath::Sin(PI*U);
        else if (Trade)
        {
            // Reversing: the bottom layer draws out to the left, climbs and goes in on top, while the
            // top layer draws out to the right, comes down and goes in beneath. The middle layer stays.
            At.Z=FMath::Lerp(A.Z,B.Z,double(FMath::SmoothStep(.25f,.75f,U)));
            At.X+=(B.Z>A.Z ? 84. : -84.)*FMath::Min(1.f,2.2f*FMath::Sin(PI*U));
        }
        Tilt[L]=FMath::FInterpConstantTo(Tilt[L],Up ? LiftTilt : 0.f,Dt,170.f);
        // A lifted layer tips its nine cells toward the camera to be looked at.
        Plate[L]->SetRelativeLocationAndRotation(At,FQuat(FVector::XAxisVector,FMath::DegreesToRadians(Tilt[L])));
    }
    // The chart shows the model from above once the layers have come to rest: the top layer's
    // nine cells, and nothing of the layers beneath.
    if (Resting) for (int K=0;K<9;++K) ChartShows[K]=P.TopView(K);
    const bool Glow=Resting && P.RouteShows();
    for (int K=0;K<9;++K)
    {
        const bool Path=ChartShows[K]==int(TwentySeven::ECell::Path);
        CoastDockFinish(Tile[K].Get(),FLinearColor(ChartShows[K]<0 ? Slate : CellColor(TwentySeven::ECell(ChartShows[K]))),.5f,0.f,
            Path ? (Glow ? 1.6f : .5f) : 0.f);
    }
    for (const auto& Marker:PathBlock) CoastDockFinish(Marker.Get(),FLinearColor(Trail),.5f,.2f,Glow ? 1.4f : .15f);
    for (int I=0;I<3;++I)
    {
        // The lamp of the top layer, the one seen from above, burns brightest.
        const int Layer=I<P.Height ? P.Stack[I] : -1;
        CoastDockFinish(Lamp[I].Get(),FLinearColor(Layer<0 ? Slate : RimColor(Layer)),.4f,0.f,Layer<0 ? 0.f : I==P.Height-1 ? 1.2f : .25f);
    }
}

void ACoastTwentySevenModel::Sound(Action A,bool Milestone)
{
    const auto& P=Puzzle;
    FCoastBenchSynth Synth(A==Action::Reverse ? 3.2f : 2.4f);
    switch (A)
    {
    case Action::Regroup: Synth.Clasp(0.f,330.f); break;
    case Action::Divide: Synth.Clasp(0.f,294.f);Synth.Clasp(.12f,392.f); break;
    case Action::LiftBed: case Action::LiftShore: case Action::LiftHill:
        // A layer leaves its stand with a small click, and a note that is higher for a higher layer.
        Synth.Tick(0.f,.6f);Synth.Clasp(.05f,262.f+65.f*TwentySeven::LayerFor(A));
        break;
    case Action::SlideBed: case Action::SlideShore: case Action::SlideHill:
        // Wood slides over wood, then the layer settles. The third layer closes the cube.
        Synth.Add(.05f,.7f,[&](float T,int At) { return 1.1f*Synth.Low[At]*FMath::Sin(PI*T/.7f); });
        Synth.Clasp(.82f,P.OnModel(TwentySeven::LayerFor(A)) ? 131.f+33.f*P.Height : 196.f);
        if (Milestone) Synth.Chime(1.f);
        break;
    case Action::Reverse:
        // Two layers change places around the middle one.
        for (int K=0;K<4;++K) Synth.Tick(.1f+K*.3f,.7f);
        Synth.Clasp(1.45f,110.f);
        if (Milestone) Synth.Chime(1.7f);
        break;
    default: return;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
