#include "CoastEighteenLock.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "CoastPhraseTray.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace CoastBench;
using Eighteen=FCoastEighteenPuzzle;
using Action=FCoastEighteenPuzzle::EAction;

namespace
{
// The chamber's half width, the bridge line, the leaf length and the raised angle, in toy-scale centimetres.
constexpr double Half=60., BridgeY=60., LeafLen=60., DeckWide=56., HeadY=208., PathX=88., Raised=66.;
const FColor Stone(198,186,160),Granite(146,140,128),Slab(104,110,108),Wet(78,92,86),Paving(204,146,108),Kerb(232,222,198),Timber(184,134,90),
    DarkTimber(122,84,56),Steel(86,92,98),Brass(188,143,80),Gold(232,182,74),Slate(54,63,72),Teal(34,94,89),Ochre(214,160,84),
    Brick(176,104,78),Cream(240,232,212),Hedge(58,104,66),Leaf(96,150,82),Soil(98,72,54),Awning(206,72,62);

double Bank(int B) { return B ? -1. : 1.; }
// Cells count along the rows from the bottom; column 0 stands on the left (+X, screen left).
FVector Local(int Id) { return FVector((1-Id%3)*80.*Scale,0,(76.+80.*(Id/3))*Scale); }
// Eighteen and the waiting Nines stand back from the camera, beside the stall and the planters, so tall Eighteen stays in frame.
const FVector EighteenFloor(170,112,0);
FVector WaitSpot(int B) { return FVector(Bank(B)*170.,112,0); }
FVector WinchSpot(int B) { return FVector(Bank(B)*166.,42,0); }
FVector WalkerSpot(int B) { return FVector(Bank(B)*PathX,BridgeY,0); }
FVector Hinge(int B) { return FVector(Bank(B)*Half,BridgeY,2); }
FQuat Swing(int B,float Degrees) { return FQuat(FVector::YAxisVector,FMath::DegreesToRadians(Bank(B)*Degrees)); }
// The bank path: up the bank, around the lock head and down the other bank.
FVector AlongPath(int ToBank,float T)
{
    const FVector Stops[4]={WalkerSpot(1-ToBank),FVector(Bank(1-ToBank)*PathX,HeadY,0),FVector(Bank(ToBank)*PathX,HeadY,0),WalkerSpot(ToBank)};
    const double Legs[3]={(Stops[1]-Stops[0]).Size(),(Stops[2]-Stops[1]).Size(),(Stops[3]-Stops[2]).Size()};
    double Way=T*(Legs[0]+Legs[1]+Legs[2]);
    for (int I=0;I<3;++I)
    {
        if (Way<=Legs[I] || I==2) return FMath::Lerp(Stops[I],Stops[I+1],FMath::Clamp(Way/Legs[I],0.,1.));
        Way-=Legs[I];
    }
    return Stops[3];
}
}

void ACoastEighteenLock::Build()
{
    auto* Root=GetRootComponent();
    auto* Cube=BasicShape(TEXT("Cube"));auto* Tube=BasicShape(TEXT("Cylinder"));
    auto* Ball=BasicShape(TEXT("Sphere"));auto* Peak=BasicShape(TEXT("Cone"));
    auto Box=[&](USceneComponent* P,FVector At,FVector Size,FColor Color,float Metal=0.f,float Rough=.62f)
    {
        return CoastBench::Solid(*this,P,Cube,At,Size,Color,Metal,Rough);
    };
    auto Scene=[&](USceneComponent* P,FVector At)
    {
        auto* C=Part<USceneComponent>(*this,P);C->SetRelativeLocation(At);return C;
    };
    // The dry chamber between two stone banks, closed by the lock head that carries the bank path.
    Box(Root,{0,-30,-57},{2*Half,480,4},Slab,0.f,.85f);
    Box(Root,{0,-30,-54.6},{12,480,1},Wet,0.f,.9f);
    for (double Y=-170.;Y<150.;Y+=62.) Box(Root,{0,Y,-54.4},{2*Half-12,2,1},Granite);
    Box(Root,{0,HeadY+40,-27.5},{2*Half,170,55},Stone);
    for (double S:{-1.,1.})
    {
        Box(Root,{S*(Half+180),20,-27.5},{360,560,55},Stone);
        Box(Root,{S*(Half+1),-30,-27.5},{2,480,53},Granite,0.f,.8f);
        Box(Root,{S*(Half+4),-30,.4},{10,480,1},Granite);
        // Iron rungs climb the chamber wall, from the days the lock held water.
        for (double Z=-48.;Z<0.;Z+=9.) Box(Root,{S*(Half-1.5),-60,Z},{2,14,1.2},Steel,.6f,.4f);
        // Timber mitre gates stand shut at the lock head.
        auto* Gate=Box(Root,{S*Half*.5,HeadY-52,-24},{Half+3,6,60},DarkTimber);
        Gate->SetRelativeRotation(FRotator(0,S*-9,0));
        // The bank path: brick paving with pale kerbs, from the bridge end up to the lock head.
        Box(Root,{S*PathX,(BridgeY+HeadY)*.5-4,.5},{26,HeadY-BridgeY+34,1},Paving,0.f,.75f);
        for (double E:{-14.,14.}) Box(Root,{S*PathX+E,(BridgeY+HeadY)*.5-4,.7},{2,HeadY-BridgeY+34,1.2},Kerb);
    }
    Box(Root,{0,HeadY,.5},{2*PathX+26,26,1},Paving,0.f,.75f);
    for (double E:{-14.,14.}) Box(Root,{0,HeadY+E,.7},{2*PathX+30,2,1.2},Kerb);
    // The far wall: the market's front on the left and the garden's hedge on the right.
    Box(Root,{240,300,125},{480,14,250},Brick,0.f,.8f);
    Box(Root,{240,292,22},{480,6,44},Stone);
    for (double X:{100.,215.,330.})
    {
        Box(Root,{X,291,140},{60,3,70},Teal,.1f,.45f);
        Box(Root,{X,289,140},{50,2,60},Slate,.3f,.15f);
        for (int K=0;K<5;++K) Box(Root,{X-24.+12.*K,284,182},{12,16,3},K%2 ? Cream : Awning);
    }
    Box(Root,{-240,300,125},{480,14,250},Hedge,0.f,.9f);
    for (double X=-440.;X<0.;X+=56.) CoastBench::Solid(*this,Root,Ball,{X+28,290,130+18*FMath::Sin(X*.05)},{70,26,70},Leaf,0.f,.9f);
    // Market side: a stall under a striped awning. Garden side: planters, bushes and a small tree.
    Box(Root,{225,200,13},{76,34,26},Ochre);
    for (double X:{190.,260.}) for (double Y:{185.,215.}) Box(Root,{X,Y,34},{3,3,68},DarkTimber);
    for (int K=0;K<6;++K) Box(Root,{193.+13.*K,200,70},{13,44,3},K%2 ? Cream : Awning);
    for (double X:{208.,225.,242.}) CoastBench::Solid(*this,Root,Ball,{X,196,32},{12,12,11},FColor(236,150,62));
    Box(Root,{-225,200,8},{86,36,16},DarkTimber);
    Box(Root,{-225,200,16.5},{80,30,1},Soil);
    for (double X:{-252.,-225.,-198.}) CoastBench::Solid(*this,Root,Ball,{X,200,28},{28,26,26},Leaf,0.f,.9f);
    CoastBench::Solid(*this,Root,Tube,{-285,95,26},{9,9,52},DarkTimber);
    CoastBench::Solid(*this,Root,Ball,{-285,95,72},{64,64,56},Hedge,0.f,.9f);

    for (int B=0;B<2;++B)
    {
        const double S=Bank(B);
        // A bridge leaf hinged at its bank, with a low rail on each side.
        Deck[B]=Scene(Root,Hinge(B));
        auto* D=Deck[B].Get();
        Box(D,{-S*LeafLen*.5,0,0},{LeafLen,DeckWide,3.5},Timber,0.f,.5f);
        for (double X=5.;X<LeafLen;X+=10.) Box(D,{-S*X,0,1.9},{1.4,DeckWide,.4},DarkTimber);
        for (double Y:{-DeckWide*.5+1.,DeckWide*.5-1.})
        {
            Box(D,{-S*LeafLen*.5,Y,11},{LeafLen,1.8,1.8},DarkTimber);
            for (double X:{3.,LeafLen*.5,LeafLen-3.}) Box(D,{-S*X,Y,6},{1.8,1.8,10},DarkTimber);
        }
        CoastBench::Solid(*this,Root,Tube,Hinge(B),{7,7,DeckWide+6},Steel,.6f,.4f)->SetRelativeRotation(FRotator(0,0,90));
        // The lifting frame and its rope to the leaf's free end.
        for (double Y:{-DeckWide*.5-4.,DeckWide*.5+4.}) Box(Root,{S*(Half+9),BridgeY+Y,52},{5,5,104},DarkTimber);
        Box(Root,{S*(Half+9),BridgeY,106},{6,DeckWide+16,6},DarkTimber);
        Rope[B]=CoastBench::Solid(*this,Root,Tube,FVector::ZeroVector,{1.6,1.6,100},FColor(171,137,92));
        // The winch: a drum on a stand with a crank, and nine marks on a board, three rows of three.
        Box(Root,{S*(Half+56),16,13},{28,22,26},DarkTimber);
        Drum[B]=Scene(Root,{S*(Half+56),16,34});
        auto* Dr=Drum[B].Get();
        CoastBench::Solid(*this,Dr,Tube,FVector::ZeroVector,{18,18,28},Timber)->SetRelativeRotation(FRotator(90,0,0));
        CoastBench::Rod(*this,Dr,{S*16,0,0},{S*16,0,16},1.6,Steel);
        CoastBench::Rod(*this,Dr,{S*16,0,16},{S*25,0,16},2.,Brass);
        auto* Board=Scene(Root,{S*(Half+30),-6,6});
        Board->SetRelativeRotation(FQuat(FVector::XAxisVector,FMath::DegreesToRadians(34.f)));
        Box(Board,FVector::ZeroVector,{42,42,2.4},Brass,.55f,.35f);
        Box(Board,{0,0,1.},{37,37,1.2},Slate);
        for (int K=0;K<9;++K)
            Mark[B][K]=CoastBench::Solid(*this,Board,Ball,{(1-K%3)*11.5,(K/3-1)*11.5,2.8},{8.5,8.5,4},Slate,0.f,.3f);
    }
    // The walker: a little paper traveller with a lantern, large enough to follow along the path.
    Walker=Scene(Root,WalkerSpot(0));
    auto* W=Walker.Get();
    CoastBench::Solid(*this,W,Peak,{0,0,20},{26,26,40},Teal,.1f,.45f);
    CoastBench::Solid(*this,W,Ball,{0,0,45},{18,18,18},Cream);
    CoastBench::Solid(*this,W,Ball,{0,-12,26},{8,8,8},Gold,.3f,.3f);
    CoastBench::Solid(*this,W,Tube,{0,0,.8},{30,30,1.6},Slate);

    auto Light=[&](FVector At,float Lumens,FColor Tint,float Radius)
    {
        auto* L=Part<UPointLightComponent>(*this,Root);L->SetRelativeLocation(At);
        L->IntensityUnits=ELightUnits::Lumens;L->SetIntensity(Lumens);L->SetAttenuationRadius(1000.f);
        L->SetLightColor(Tint);L->SetSourceRadius(Radius);L->SetCastShadows(false);
    };
    Light({0,-150,340},240.f,FColor(255,232,200),70.f);
    Light({-240,80,260},80.f,FColor(196,222,240),80.f);
    Light({240,80,260},80.f,FColor(196,222,240),80.f);
    Light({0,220,240},95.f,FColor(255,226,190),60.f);
}

void ACoastEighteenLock::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    for (int Id=0;Id<18;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Scale));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,FVector::ZeroVector);
        };
        EighteenSkin[Id]=Body(Model(TEXT("Eighteen"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        NineSkin[Id]=Body(Model(TEXT("Nine"),FString::Printf(TEXT("Cell%02d"),Eighteen::IndexInGroup(Id)+1)));
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* F=Shape(*this,Root,Mesh,FVector::ZeroVector);
        F->SetRelativeScale3D(FVector(Scale));F->SetRelativeRotation(Facing);return F;
    };
    EighteenFace=Face(Model(TEXT("Eighteen"),TEXT("Features")));
    for (int G=0;G<2;++G) NineFace[G]=Face(Model(TEXT("Nine"),TEXT("Features")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Eighteen's lock needs the prepared Eighteen and Nine packages."));
}

void ACoastEighteenLock::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const int Next=int(P.Split)|(int(P.Hold[0])<<1)|(int(P.Hold[1])<<2);
    auto End=[&](int Id)
    {
        if (!P.Split) return EighteenFloor+Local(Id);
        const int G=Eighteen::GroupForCell(Id,true);
        return (P.Hold[G] ? WinchSpot(G) : WaitSpot(G))+Local(Eighteen::IndexInGroup(Id));
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(P.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<18;++Id) From[Id]=First ? End(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.85f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!P.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for (int Id=0;Id<18;++Id)
    {
        const FVector To=End(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // Splitting, the cells fly apart and one Nine hops the dry chamber; afterwards each Nine moves as one block.
        if (!From[Id].Equals(To,.5) && T<1.f) At.Z+=FMath::Sin(PI*U)*(bTransition ? 30.+2.*(Id%9) : 18.);
        Units[Id]->SetRelativeLocation(At);
        EighteenSkin[Id]->SetVisibility(bJoined);NineSkin[Id]->SetVisibility(!bJoined);
    }
    const bool Swapping=bTransition && T>.025f && T<.96f;
    EighteenFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-Local(0));
    EighteenFace->SetVisibility(bJoined && !Swapping);
    for (int G=0;G<2;++G)
    {
        NineFace[G]->SetRelativeLocation(Units[G*9]->GetRelativeLocation()-Local(0));
        NineFace[G]->SetVisibility(!bJoined && !Swapping);
    }
}

void ACoastEighteenLock::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    PoseCast(Dt);
    for (int B=0;B<2;++B)
    {
        // Each turn of three marks lowers the leaf by a third of its raised angle.
        const float Goal=Raised*(1.f-float(P.Leaf[B])/Eighteen::Turns);
        const float Was=Angle[B];
        Angle[B]=First ? Goal : FMath::FInterpConstantTo(Angle[B],Goal,Dt,38.f);
        Crank[B]+=(Angle[B]-Was)*9.f;
        const FQuat Turn=Swing(B,Angle[B]);
        Deck[B]->SetRelativeRotation(Turn);
        Drum[B]->SetRelativeRotation(FQuat(FVector::XAxisVector,FMath::DegreesToRadians(Crank[B])));
        const FVector Top(Bank(B)*(Half+9),BridgeY,104),Tip=Hinge(B)+Turn.RotateVector(FVector(-Bank(B)*(LeafLen-2),0,3));
        const FVector Line=Tip-Top;
        Rope[B]->SetRelativeLocationAndRotation((Top+Tip)*.5,FQuat::FindBetweenNormals(FVector::UpVector,Line.GetSafeNormal()));
        Rope[B]->SetRelativeScale3D({.014,.014,Line.Size()/100.});
        for (int K=0;K<9;++K)
        {
            const bool Out=K/3<P.Leaf[B];
            const bool Held=P.Split && P.Hold[B];
            CoastDockFinish(Mark[B][K].Get(),FLinearColor(Out ? Gold : Slate),.3f,Out ? .3f : 0.f,Out ? 1.5f : Held ? .12f : 0.f);
        }
    }
    // The walker stands on a bank, or is on the way: around the lock head, or across the level bridge.
    if (Trip<1.f) Trip=FMath::Min(1.f,Trip+Dt/(Route==1 ? 2.5f : 1.6f));
    FVector At=WalkerSpot(P.Side);
    if (Trip<1.f)
    {
        const float T=FMath::SmoothStep(0.f,1.f,Trip);
        At=Route==1 ? AlongPath(P.Side,T) : FMath::Lerp(WalkerSpot(1-P.Side),WalkerSpot(P.Side),double(T));
        if (Route==2 && FMath::Abs(At.X)<Half) At.Z+=4.;
        At.Z+=1.6*FMath::Abs(FMath::Sin(Trip*PI*(Route==1 ? 10.f : 6.f)));
    }
    Walker->SetRelativeLocation(At);
}

void ACoastEighteenLock::Sound(Action A,bool Milestone)
{
    const auto& P=Puzzle;
    FCoastBenchSynth Synth(A==Action::Walk || A==Action::LowerAll || A==Action::RaiseAll ? 3.3f : 2.2f);
    switch (A)
    {
    case Action::Regroup: Synth.Clasp(0.f,330.f); break;
    case Action::MarketWinch: case Action::GardenWinch: Synth.Clasp(0.f,262.f); break;
    case Action::Lower: case Action::Raise:
        // Three marks click over the pawl; a leaf that lands level thumps onto its rest.
        for (int K=0;K<3;++K) Synth.Tick(K*.17f,.8f);
        if (A==Action::Lower && P.Leaf[P.Side]==Eighteen::Turns) Synth.Clasp(.6f,110.f);
        if (Milestone) Synth.Chime(.8f);
        break;
    case Action::Walk:
        for (int K=0;K<9;++K) Synth.Clasp(.1f+K*.27f,K%2 ? 196.f : 174.f);
        break;
    case Action::Cross:
        // Footsteps on timber.
        for (int K=0;K<6;++K) {Synth.Clasp(.1f+K*.25f,K%2 ? 147.f : 131.f);Synth.Tick(.1f+K*.25f,.35f);}
        break;
    case Action::LowerAll: case Action::RaiseAll:
        // Eighteen marks in one run, both winches together.
        for (int K=0;K<18;++K) Synth.Tick(K*.092f,.7f);
        if (A==Action::LowerAll) Synth.Clasp(1.72f,110.f);
        if (Milestone) Synth.Chime(1.9f);
        break;
    default: return;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
