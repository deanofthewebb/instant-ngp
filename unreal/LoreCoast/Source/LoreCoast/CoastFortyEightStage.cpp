#include "CoastFortyEightLift.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "CoastPhraseTray.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace CoastBench;
using FortyEight=FCoastFortyEightPuzzle;
using Action=FCoastFortyEightPuzzle::EAction;

namespace
{
// Forty-Eight stands eight cells wide, so this set's cells are seven tenths of the map room's.
constexpr double Unit=Scale*.7, Pitch=80.*Unit;
// The lifts, in toy-scale centimetres. A platform's floor waits CarLow above the quay and rises MarkHigh for
// each of its 24 marks, which brings it level with Moon Deck.
constexpr double MarkHigh=4.5, CarLow=8., DeckTop=CarLow+FortyEight::Marks*MarkHigh;
constexpr double LiftX[2]={162.,-162.}, LiftY=110., CarWide=64., CarDeep=46., HeadTop=182., PulleyHigh=HeadTop-14., RailHigh=13.;
constexpr double DeckHalf=128., DeckFront=72., DeckBack=204., TerraceBack=232., StationX[2]={66.,-66.};
// A wheel makes one turn in a little under a second, and a project rolls to its station in a second and a half.
constexpr float TurnRate=1.15f, SlideRate=1.f/1.5f;
const FColor Quay(150,140,128),QuayGap(112,104,96),Stone(118,116,124),StoneDark(92,90,100),Planks(176,138,98),PlankEdge(132,98,66),
    Timber(168,122,82),DarkTimber(104,74,52),Steel(86,92,98),Brass(188,143,80),Gold(238,190,78),Slate(46,54,64),Chalk(150,156,160),
    Cream(240,232,212),Night(26,36,72),NightSea(22,52,88),MoonCream(250,242,206),Star(244,240,220),CaseTeal(34,112,108),
    Curtain(196,64,58),KitBlue(72,66,150),RopeTan(196,170,120),Dim(70,74,84),MatLine(226,208,150),Rubber(60,68,76);

// Forty-Eight stands in the middle of the quay. Split, each Twenty-Four waits beside the middle, and then stands
// at its own lift's wheel, clear of the platform behind it.
const FVector HomeSpot(0,0,0);
FVector WaitSpot(int G) { return FVector(G ? -36. : 36.,0,0); }
FVector WheelSpot(int G) { return FVector(G ? -78. : 78.,26,0); }
// Cells count along the rows from the bottom; column 0 stands on the left (+X, screen left).
FVector InWhole(int Id) { return FVector((3.5-Id%8)*Pitch,0,(76.+80.*(Id/8))*Unit); }
FVector InHalf(int K) { return FVector((1.5-K%4)*Pitch,0,(76.+80.*(K/4))*Unit); }
// The height of a platform's floor when it has risen so many marks.
double CarTop(double Up) { return CarLow+Up*MarkHigh; }
// A lift's outer side: the case lift stands on the left (+X) and the kit lift on the right.
double Outer(int L) { return L ? -1. : 1.; }
}

void ACoastFortyEightLift::Build()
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
    // A disc that faces the camera.
    auto Disc=[&](USceneComponent* P,FVector At,double Across,double Thick,FColor Color,float Metal=0.f,float Rough=.5f)
    {
        auto* D=CoastBench::Solid(*this,P,Tube,At,{Across,Across,Thick},Color,Metal,Rough);
        D->SetRelativeRotation(FRotator(0,0,90));return D;
    };
    // The quay below Moon Deck, and the night behind it: the sky, the moon over the water and a few stars.
    Box(Root,{0,-29,-2},{1000,522,4},Quay,0.f,.85f);
    for (double X=-450.;X<500.;X+=100.) Box(Root,{X,-29,.05},{.8,522,.2},QuayGap,0.f,.9f);
    CoastDockFinish(Box(Root,{0,238,165},{1000,4,330},Night),FLinearColor(Night),.9f,0.f,.5f);
    CoastDockFinish(Box(Root,{0,235.5,134},{1000,1,36},NightSea),FLinearColor(NightSea),.3f,.05f,.35f);
    MoonDisc=Disc(Root,{0,235,200},56,2,MoonCream,0.f,.4f);
    CoastDockFinish(Box(Root,{0,234.6,128},{20,1,2.4},MoonCream),FLinearColor(MoonCream),.4f,0.f,.8f);
    CoastDockFinish(Box(Root,{0,234.6,122},{34,1,2.4},MoonCream),FLinearColor(MoonCream),.4f,0.f,.6f);
    for (int K=0;K<14;++K)
        CoastDockFinish(Box(Root,{-455.+70.*K,235.4,178.+(K*37)%64},{2.2,1,2.2},Star),FLinearColor(Star),.4f,0.f,1.4f);

    // The terrace that Moon Deck is built on: a stone wall across the back of the quay, with the deck standing
    // out from it between the two lifts.
    Box(Root,{0,(DeckBack+TerraceBack)*.5,(DeckTop-8.)*.5},{1000,TerraceBack-DeckBack,DeckTop-8.},Stone,0.f,.9f);
    for (int K=0;K<9;++K) Box(Root,{-440.+110.*K,DeckBack-.4,(DeckTop-8.)*.5},{1.2,.8,DeckTop-8.},StoneDark,0.f,.9f);
    Box(Root,{0,(DeckBack+TerraceBack)*.5,DeckTop-4.},{1000,TerraceBack-DeckBack,8},Planks,0.f,.7f);
    Box(Root,{0,(DeckFront+DeckBack)*.5,DeckTop-4.},{DeckHalf*2.,DeckBack-DeckFront,8},Planks,0.f,.7f);
    Box(Root,{0,DeckFront-.5,DeckTop-4.},{DeckHalf*2.,1,8.6},PlankEdge,0.f,.7f);
    for (double X=-96.;X<100.;X+=32.) Box(Root,{X,(DeckFront+DeckBack)*.5,DeckTop+.05},{.7,DeckBack-DeckFront,.2},PlankEdge,0.f,.8f);
    for (double S:{-1.,1.}) Box(Root,{S*(DeckHalf-4.),DeckFront+4.,(DeckTop-8.)*.5},{6,6,DeckTop-8.},DarkTimber);
    // A rail along the back of the terrace, with a string of lamps that come on when both projects have arrived.
    for (int K=0;K<11;++K) Box(Root,{-250.+50.*K,TerraceBack-3.,DeckTop+12.},{2.4,2.4,24},DarkTimber);
    Box(Root,{0,TerraceBack-3.,DeckTop+24.},{520,3,2.4},DarkTimber);
    for (int K=0;K<9;++K)
        Bulb[K]=CoastBench::Solid(*this,Root,Ball,{-112.+28.*K,TerraceBack-5.,DeckTop+38.-2.5*((K%2)+(K==4 ? 2 : 0))},{5,5,5},Dim,0.f,.3f);

    // The mat where Forty-Eight stands, and a bay for a Twenty-Four at each wheel.
    Box(Root,HomeSpot+FVector(0,0,.25),{134,34,.5},Rubber,0.f,.9f);
    for (double S:{-1.,1.}) Box(Root,HomeSpot+FVector(0,S*16.,.6),{130,1.2,.3},MatLine);

    for (int L=0;L<2;++L)
    {
        const double Out=Outer(L);
        const FColor Livery=L ? KitBlue : CaseTeal;
        const FVector Bay=WheelSpot(L);
        Box(Root,Bay+FVector(0,0,.25),{68,30,.5},Rubber,0.f,.9f);
        for (double S:{-1.,1.}) Box(Root,Bay+FVector(0,S*14.,.6),{64,1.2,.3},Livery);
        // Cart rails on the quay lead onto the platform.
        for (double S:{-1.,1.}) Box(Root,{LiftX[L]+S*13.,24,.3},{1.6,124,.3},MatLine);

        // The lift's frame behind the platform: two posts, a head beam and the pulley that the rope runs over.
        for (double S:{-1.,1.}) Box(Root,{LiftX[L]+S*(CarWide*.5+3.),LiftY+CarDeep*.5+3.,HeadTop*.5},{5,5,HeadTop},DarkTimber);
        Box(Root,{LiftX[L],LiftY+CarDeep*.5+3.,HeadTop-3.},{CarWide+16.,6,6},DarkTimber);
        Pulley[L]=Scene(Root,{LiftX[L],LiftY+CarDeep*.5-1.,PulleyHigh});
        Disc(Pulley[L].Get(),FVector::ZeroVector,15,2.4,Steel,.5f,.4f);
        Box(Pulley[L].Get(),{0,-1.4,0},{13,.6,1.6},Brass,.5f,.4f);
        Rope[L]=Box(Root,{LiftX[L],LiftY+CarDeep*.5-2.,HeadTop*.5},{1.2,1.2,10},RopeTan,0.f,.8f);

        // The platform: a plank floor with a brass edge, a rail at the back and a pointer that runs up the board.
        Car[L]=Scene(Root,{LiftX[L],LiftY,CarLow});
        Box(Car[L].Get(),{0,0,-2},{CarWide,CarDeep,4},Timber,0.f,.6f);
        Box(Car[L].Get(),{0,-CarDeep*.5+.8,-2},{CarWide,1.6,4.4},Brass,.5f,.4f);
        for (double S:{-1.,1.}) Box(Car[L].Get(),{S*(CarWide*.5-2.),CarDeep*.5-2.,RailHigh*.5},{2,2,RailHigh},DarkTimber);
        Box(Car[L].Get(),{0,CarDeep*.5-2.,RailHigh-1.},{CarWide,2,2},DarkTimber);
        Box(Car[L].Get(),{Out*(CarWide*.5+4.5),-CarDeep*.5+1.5,-1},{9,3,2},Gold,.4f,.35f);

        // The board of 24 marks on the lift's outer side. Every mark that ends a turn of this wheel is a long one:
        // each sixth mark on the case lift, each eighth on the kit lift.
        const double BoardX=LiftX[L]+Out*(CarWide*.5+10.5), BoardY=LiftY-CarDeep*.5;
        Box(Root,{BoardX,BoardY,(CarLow+DeckTop)*.5+1.},{12,2,DeckTop-CarLow+10.},Slate,0.f,.7f);
        Box(Root,{BoardX,BoardY,DeckTop+8.5},{16,3,5},Livery,0.f,.5f);
        for (int K=0;K<24;++K)
            Mark[L][K]=Box(Root,{BoardX,BoardY-1.3,CarTop(K+1)-1.},{(K+1)%FortyEight::Step(L) ? 5.5 : 10.,.8,1.8},Chalk,0.f,.4f);

        // The lift's wheel, on the corner post of the deck beside the platform.
        Crank[L]=Scene(Root,{Out*DeckHalf,DeckFront-4.,72});
        Disc(Crank[L].Get(),FVector::ZeroVector,22,2,Brass,.55f,.35f);
        Disc(Crank[L].Get(),{0,-1.,0},15,2.4,Livery,0.f,.5f);
        Box(Crank[L].Get(),{0,-2.4,0},{19,.8,2.2},Brass,.55f,.35f);
        Box(Crank[L].Get(),{0,-2.4,0},{2.2,.8,19},Brass,.55f,.35f);
        CoastBench::Solid(*this,Crank[L].Get(),Ball,{0,-4.,8.5},{4.6,4.6,4.6},Cream,0.f,.4f);

        // The project's station on the deck: a mat in its colour, rails from the lift, and a lantern.
        Box(Root,{StationX[L],LiftY,DeckTop+.3},{48,38,.6},Livery,0.f,.8f);
        for (double S:{-1.,1.}) Box(Root,{(StationX[L]+Out*DeckHalf)*.5,LiftY+S*9.,DeckTop+.6},{DeckHalf-FMath::Abs(StationX[L]),1.2,.3},MatLine);
        Box(Root,{StationX[L],LiftY+30.,DeckTop+22.},{2.4,2.4,44},DarkTimber);
        Lantern[L]=CoastBench::Solid(*this,Root,Ball,{StationX[L],LiftY+30.,DeckTop+47.},{10,10,10},Dim,0.f,.3f);

        // The project on its cart. The paper-theatre case has a small stage front under a red lid; the sound kit
        // is a speaker box with a brass horn.
        Cargo[L]=Scene(Root,{LiftX[L],LiftY,CarLow});
        auto* Cart=Cargo[L].Get();
        Box(Cart,{0,0,4.5},{40,24,3},Timber,0.f,.6f);
        for (double S:{-1.,1.}) for (double V:{-1.,1.}) Disc(Cart,{S*14.,V*11.5,3},6,2,Slate,.2f,.5f);
        if (L==0)
        {
            Box(Cart,{0,0,18},{34,20,24},CaseTeal,.1f,.45f);
            Box(Cart,{0,-10.3,18},{25,.8,15},Cream);
            for (double S:{-1.,1.}) Box(Cart,{S*9.5,-10.9,18},{6,.6,15},Curtain);
            Box(Cart,{0,0,31.2},{38,23,2.5},Curtain);
            Box(Cart,{0,0,34.},{12,2,2},Brass,.5f,.4f);
        }
        else
        {
            Box(Cart,{0,0,15},{30,20,18},KitBlue,.1f,.45f);
            Disc(Cart,{-6,-10.4,15},12,1,Slate,.2f,.5f);
            Disc(Cart,{-6,-11.,15},5,1,Cream,0.f,.5f);
            Disc(Cart,{8,-10.4,19},6,1,Slate,.2f,.5f);
            CoastBench::Solid(*this,Cart,Peak,{5,0,31},{15,15,14},Brass,.55f,.35f)->SetRelativeRotation(FRotator(0,0,180));
            Box(Cart,{-9,0,26},{6,6,4},Steel,.5f,.4f);
        }
    }

    auto Light=[&](FVector At,float Lumens,FColor Tint,float Radius)
    {
        auto* L=Part<UPointLightComponent>(*this,Root);L->SetRelativeLocation(At);
        L->IntensityUnits=ELightUnits::Lumens;L->SetIntensity(Lumens);L->SetAttenuationRadius(1000.f);
        L->SetLightColor(Tint);L->SetSourceRadius(Radius);L->SetCastShadows(false);
    };
    Light({0,-150,340},240.f,FColor(255,236,208),70.f);
    Light({-240,60,260},85.f,FColor(190,208,244),80.f);
    Light({240,60,260},85.f,FColor(190,208,244),80.f);
    Light({0,150,250},110.f,FColor(232,238,255),90.f);
}

void ACoastFortyEightLift::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    for (int Id=0;Id<48;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Unit));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,FVector::ZeroVector);
        };
        WholeSkin[Id]=Body(Model(TEXT("FortyEight"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        HalfSkin[Id]=Body(Model(TEXT("TwentyFour"),FString::Printf(TEXT("Cell%02d"),FortyEight::IndexInGroup(Id)+1)));
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* F=Shape(*this,Root,Mesh,FVector::ZeroVector);
        F->SetRelativeScale3D(FVector(Unit));F->SetRelativeRotation(Facing);return F;
    };
    WholeFace=Face(Model(TEXT("FortyEight"),TEXT("Features")));
    for (int G=0;G<2;++G) HalfFace[G]=Face(Model(TEXT("TwentyFour"),TEXT("Features")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Forty-Eight's lift needs the prepared FortyEight and TwentyFour packages."));
}

void ACoastFortyEightLift::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const int Next=int(P.Split)|(int(P.Hold[0])<<1)|(int(P.Hold[1])<<2);
    auto End=[&](int Id)
    {
        if (!P.Split) return HomeSpot+InWhole(Id);
        const int G=FortyEight::GroupForCell(Id,true);
        return (P.Hold[G] ? WheelSpot(G) : WaitSpot(G))+InHalf(FortyEight::IndexInGroup(Id));
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(P.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<48;++Id) From[Id]=First ? End(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.85f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!P.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for (int Id=0;Id<48;++Id)
    {
        const FVector To=End(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // Splitting or rejoining, every cell hops to its new place; a Twenty-Four walks to its wheel as one block.
        if (!From[Id].Equals(To,.5) && T<1.f) At.Z+=FMath::Sin(PI*U)*(bTransition ? 20.+1.5*(Id%8) : 6.);
        Units[Id]->SetRelativeLocation(At);
        WholeSkin[Id]->SetVisibility(bJoined);HalfSkin[Id]->SetVisibility(!bJoined);
    }
    // A face shows only on a block at rest.
    const bool Settled=T>=.96f;
    WholeFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-InWhole(0));
    WholeFace->SetVisibility(bJoined && Settled);
    for (int G=0;G<2;++G)
    {
        HalfFace[G]->SetRelativeLocation(Units[4*G]->GetRelativeLocation()-InHalf(0));
        HalfFace[G]->SetVisibility(!bJoined && Settled);
    }
}

void ACoastFortyEightLift::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    PoseCast(Dt);
    Rattle=FMath::Max(0.f,Rattle-Dt);
    for (int L=0;L<2;++L)
    {
        // A wheel winds its platform up or down, and the board lights every mark the platform has passed.
        const float Goal=float(P.Turned[L]);
        Wound[L]=First ? Goal : FMath::FInterpConstantTo(Wound[L],Goal,Dt,TurnRate);
        const double Up=Wound[L]*FortyEight::Step(L), Floor=CarTop(Up);
        Car[L]->SetRelativeLocation({LiftX[L],LiftY,Floor});
        Crank[L]->SetRelativeRotation(FRotator(Outer(L)*Wound[L]*360.,0,0));
        Pulley[L]->SetRelativeRotation(FRotator(Outer(L)*Wound[L]*-480.,0,0));
        const double Hang=PulleyHigh-(Floor+RailHigh);
        Rope[L]->SetRelativeLocation({LiftX[L],LiftY+CarDeep*.5-2.,Floor+RailHigh+Hang*.5});
        Rope[L]->SetRelativeScale3D({.012,.012,Hang/100.});
        const int Count=FMath::FloorToInt(float(Up)+.02f);
        if (Count!=Shown[L])
        {
            Shown[L]=Count;
            for (int K=0;K<24;++K) CoastDockFinish(Mark[L][K].Get(),FLinearColor(K<Count ? Gold : Chalk),.4f,0.f,K<Count ? 1.5f : 0.f);
        }
        // A project rides its platform until it is rolled onto the deck, and then stays at its station.
        const float There=P.Unloaded[L] ? 1.f : 0.f;
        Slide[L]=First ? There : FMath::FInterpConstantTo(Slide[L],There,Dt,SlideRate);
        FVector At=FMath::Lerp(FVector(LiftX[L],LiftY,Floor),FVector(StationX[L],LiftY,DeckTop),double(FMath::SmoothStep(0.f,1.f,Slide[L])));
        // Below the deck a platform does not unload: its project rocks and stays aboard.
        if (Rattle>0.f && P.RefusedLift()==L) At.X+=1.6*FMath::Sin(Rattle*30.f);
        Cargo[L]->SetRelativeLocation(At);
        const bool Arrived=P.Unloaded[L] && Slide[L]>.98f;
        CoastDockFinish(Lantern[L].Get(),FLinearColor(Arrived ? Gold : Dim),.3f,0.f,Arrived ? 1.6f : .1f);
    }
    // Moon Deck's string of lamps comes on when Forty-Eight has rejoined with both projects at their stations.
    if (First || bLit!=P.Complete())
    {
        bLit=P.Complete();
        for (const auto& Lamp:Bulb) CoastDockFinish(Lamp.Get(),FLinearColor(bLit ? Gold : Dim),.3f,0.f,bLit ? 1.5f : .1f);
        CoastDockFinish(MoonDisc.Get(),FLinearColor(MoonCream),.4f,0.f,bLit ? 1.5f : .9f);
    }
}

void ACoastFortyEightLift::Sound(Action A,bool Milestone)
{
    const auto& P=Puzzle;
    const int L=FortyEight::LiftFor(A);
    FCoastBenchSynth Synth(Milestone ? 2.9f : 1.4f);
    switch (A)
    {
    case Action::Regroup:
        Synth.Clasp(0.f,330.f);
        // Whole again with both projects on the deck.
        if (Milestone) {Synth.Clasp(.16f,392.f);Synth.Chime(.4f);}
        break;
    case Action::CaseWheel: case Action::KitWheel: Synth.Clasp(0.f,220.f);Synth.Clasp(.16f,262.f); break;
    case Action::RaiseCase: case Action::RaiseKit: case Action::LowerCase: case Action::LowerKit:
    {
        // The pawl clicks once for each mark, and a soft note answers the turn: higher for every turn up.
        const bool Up=A==Action::RaiseCase || A==Action::RaiseKit;
        const int Clicks=FortyEight::Step(L);
        for (int K=0;K<Clicks;++K) Synth.Tick(.04f+K*.8f/Clicks,Up ? .7f : .4f);
        Synth.Clasp(.9f,196.f*FMath::Pow(1.122f,float(P.Turned[L])));
        break;
    }
    case Action::UnloadCase: case Action::UnloadKit:
        if (P.RefusedLift()>=0)
        {
            // Two knocks of the cart against the platform's edge.
            Synth.Clasp(.05f,98.f);Synth.Clasp(.25f,110.f);
            break;
        }
        // The cart's wheels over the planks to its station, and the station's lantern.
        for (int K=0;K<11;++K) Synth.Tick(.08f+K*.12f,.35f);
        Synth.Clasp(1.42f,262.f);
        if (Milestone) Synth.Chime(1.5f);
        break;
    default: return;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
