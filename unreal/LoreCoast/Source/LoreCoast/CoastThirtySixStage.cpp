#include "CoastThirtySixFloor.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "CoastPhraseTray.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

using namespace CoastBench;
using ThirtySix=FCoastThirtySixPuzzle;
using Action=FCoastThirtySixPuzzle::EAction;

namespace
{
// This mission's units stand at seven tenths of the crew's toy scale, so that Thirty-Six, six cells
// wide and six tall, fits the frame together with both Eighteens on their latches.
constexpr double Small=Scale*.7;
// The deck's height; one position of the plan; the planning table's slope in degrees; where a bolt
// rests against the plan and how far it draws back. All in toy-scale centimetres.
constexpr double DeckTop=42., Pace=15., Slope=38., BoltHome=50., BoltTravel=6.;
const FColor Lawn(92,138,84),Gravel(204,194,168),Timber(184,134,90),DarkTimber(122,84,56),Brass(188,143,80),Gold(232,182,74),
    Slate(54,63,72),Teal(34,94,89),Cream(240,232,212),Hedge(58,104,66),LeafGreen(96,150,82),Stone(206,198,178),Paper(232,222,196),
    Felt(46,84,74),Glass(196,226,232),Carpet(176,56,60),DoorRed(196,72,58),BenchBlue(86,150,206),Rose(222,128,138),
    Wall(74,98,118),Dusk(64,78,128),MoonGlow(244,236,204),ScreenGlow(250,226,150),Coat(236,150,62),
    LampRed(206,62,54),LampAmber(240,170,60),LampGreen(96,190,110),LampGold(248,206,110);

double Bank(int B) { return B ? -1. : 1.; }
// Cells count along the rows from the bottom; column 0 stands on the left (+X, screen left).
// Thirty-Six is six columns wide, and each Eighteen three.
FVector LocalWhole(int Id) { return FVector((2.5-Id%6)*80.*Small,0,(76.+80.*(Id/6))*Small); }
FVector LocalHalf(int K) { return FVector((1-K%3)*80.*Small,0,(76.+80.*(K/3))*Small); }
// Thirty-Six stands on the clear planning mat; the waiting Eighteens step apart on it; a latch lies at each end of the deck.
const FVector MatSpot(0,126,DeckTop+1.6);
FVector WaitSpot(int B) { return FVector(Bank(B)*52.,134,DeckTop+1.6); }
FVector LatchSpot(int B) { return FVector(Bank(B)*130.,116,DeckTop+2.4); }
// The planning table leans toward the camera. In its own frame +X is screen left, +Y runs up the slope
// and +Z is the normal toward the camera; the plan lies on a turntable at the origin.
const FVector TableAt(0,-58,48.6);
// A position of the plan in the table's frame: the door wall on the left, the audience steps nearest the camera.
FVector OnPlan(double X,double Y,double Up) { return FVector((2.5-X)*Pace,(Y-2.5)*Pace,Up); }
FVector OnPlan(ThirtySix::FSpot S,double Up) { return OnPlan(double(S.X),double(S.Y),Up); }
// The walker's way: from the ramp outside the door, along the turned aisle to its bench end.
FVector AlongAisle(int Quarter,float T,double Lift)
{
    FVector Stops[8];
    Stops[0]=OnPlan(-1.,1.,1.2);
    for (int K=0;K<7;++K) Stops[K+1]=OnPlan(ThirtySix::Turned(ThirtySix::Aisle[K],Quarter),Lift+2.2);
    const float Way=FMath::Clamp(T,0.f,1.f)*7.f;
    const int Leg=FMath::Min(6,int(Way));
    return FMath::Lerp(Stops[Leg],Stops[Leg+1],double(Way-Leg));
}
}

void ACoastThirtySixFloor::Build()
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
    // The festival lawn at dusk, with a gravel apron under the planning table.
    Box(Root,{0,40,-2},{1100,640,4},Lawn,0.f,.9f);
    Box(Root,{0,-64,.3},{190,120,.6},Gravel,0.f,.85f);
    // The pavilion's timber deck, one broad step up from the lawn.
    Box(Root,{0,152,DeckTop*.5},{470,170,DeckTop},Timber,0.f,.6f);
    for (double Y=82.;Y<236.;Y+=14.) Box(Root,{0,Y,DeckTop+.05},{470,.8,.3},DarkTimber);
    Box(Root,{0,56,DeckTop*.25},{470,24,DeckTop*.5},Timber,0.f,.6f);
    // The clear planning mat, ruled into six columns as wide as Thirty-Six's own.
    Box(Root,{0,126,DeckTop+.4},{120,62,.8},Teal,.1f,.4f);
    Box(Root,{0,126,DeckTop+1.},{114,56,1.2},Glass,.1f,.12f);
    for (int K=1;K<6;++K) Box(Root,{(K-3)*80.*Small,126,DeckTop+1.65},{.7,56,.2},Teal);

    // The planning table leans toward the camera so that the whole plan can be read.
    auto* Table=Scene(Root,TableAt);
    Table->SetRelativeRotation(FQuat(FVector::XAxisVector,FMath::DegreesToRadians(Slope)));
    Box(Table,{0,-7,-1.5},{126,118,3},DarkTimber,0.f,.5f);
    Box(Table,{0,-7,.1},{120,112,.3},Felt,0.f,.9f);
    for (double X:{-50.,50.}) Box(Root,{X,-24,35.5},{6,6,71},DarkTimber);
    Box(Root,{0,-104,4},{126,6,8},DarkTimber);
    CoastBench::Solid(*this,Table,Tube,{0,0,.6},{34,34,1.2},Brass,.55f,.35f);
    // The pavilion's own walls never turn: a low rail on three sides, the door in the left wall one row
    // back from the front, and the audience steps along the front.
    Box(Table,{0,47,1.5},{96,2,3},Teal,.1f,.45f);
    Box(Table,{47,26,1.5},{2,40,3},Teal,.1f,.45f);
    Box(Table,{-47,26,1.5},{2,40,3},Teal,.1f,.45f);
    Box(Table,{-47,-26,1.5},{2,40,3},Teal,.1f,.45f);
    Box(Table,{47,-9.5,1.5},{2,7,3},Teal,.1f,.45f);
    Box(Table,{47,-39,1.5},{2,14,3},Teal,.1f,.45f);
    // The door: two posts, its leaf standing open, and a ramp for everyone who comes in.
    for (double Y:{-31.,-14.}) Box(Table,{47.5,Y,3},{3,2,6},DoorRed);
    Box(Table,{53.5,-31,2.9},{10,1,5.4},DoorRed);
    Box(Table,{55.5,-22.5,.7},{14,13,1},Stone);
    // Two tiers of audience steps with cushions, and three of the audience already waiting.
    Box(Table,{0,-51.5,1.25},{96,7,2.5},Stone);
    Box(Table,{0,-58.5,2.5},{96,7,5},Stone);
    for (int K=0;K<6;++K)
    {
        CoastBench::Solid(*this,Table,Ball,{(2.5-K)*Pace,-51.5,3.},{9,5.5,2.4},K%2 ? Cream : Rose,0.f,.8f);
        CoastBench::Solid(*this,Table,Ball,{(2.5-K)*Pace,-58.5,5.5},{9,5.5,2.4},K%2 ? Rose : Cream,0.f,.8f);
    }
    for (double X:{22.5,-7.5,-37.5})
    {
        CoastBench::Solid(*this,Table,Peak,{X,-58.5,10.},{6,6,8},X>0. ? Teal : Coat,.1f,.5f);
        CoastBench::Solid(*this,Table,Ball,{X,-58.5,15.},{4.6,4.6,4.6},Cream);
    }

    // The floor plan itself: thirty-six positions on a square that turns, six rows of six.
    PlanTile=Scene(Table,FVector::ZeroVector);
    auto* Tile=PlanTile.Get();
    Box(Tile,{0,0,.8},{90,90,1.6},Paper,0.f,.7f);
    for (int K=1;K<6;++K)
    {
        Box(Tile,{(K-3)*Pace,0,1.65},{.5,90,.2},Slate);
        Box(Tile,{0,(K-3)*Pace,1.65},{90,.5,.2},Slate);
    }
    // The screen: a dark panel along the outer edge of its four positions, with its bright face and
    // the light it throws on the side it looks toward.
    Box(Tile,OnPlan(5.36,2.5,8.6),{2.4,56,14},Slate,.2f,.4f);
    ScreenLit=Box(Tile,OnPlan(5.26,2.5,8.6),{.8,52,11},Cream,0.f,.3f);
    Box(Tile,OnPlan(4.9,2.5,1.75),{11,52,.3},ScreenGlow,0.f,.4f);
    // The aisle: seven positions of carpet, with a brass threshold on the end that belongs at the door.
    for (int K=0;K<7;++K) Runner[K]=Box(Tile,OnPlan(ThirtySix::Aisle[K],1.9),{13.6,13.6,.6},Carpet,0.f,.85f);
    Box(Tile,OnPlan(1.,5.43,2.2),{13.6,1.6,1.2},Brass,.55f,.35f);
    // The listening bench: two positions long, with a cushion and a back rest.
    Box(Tile,OnPlan(3.5,0.,3.6),{27,9,4},Timber,0.f,.6f);
    Cushion=Box(Tile,OnPlan(3.5,0.,6.1),{25,7.5,1.2},BenchBlue,0.f,.8f);
    Box(Tile,OnPlan(3.5,-.34,6.6),{27,1.6,6.5},DarkTimber);

    for (int B=0;B<2;++B)
    {
        const double S=Bank(B);
        // A floor latch: a brass pad in a dark ring, with a lamp on a short post beside it.
        CoastBench::Solid(*this,Root,Tube,{S*130,116,DeckTop+.5},{60,60,1},Slate,.3f,.5f);
        LatchPad[B]=CoastBench::Solid(*this,Root,Tube,{S*130,116,DeckTop+1.2},{52,52,2.4},Brass,.55f,.35f);
        CoastBench::Solid(*this,Root,Tube,{S*172,96,DeckTop+8},{3,3,16},Slate,.5f,.4f);
        LatchLamp[B]=CoastBench::Solid(*this,Root,Ball,{S*172,96,DeckTop+19},{9,9,9},LampRed,0.f,.3f);
        // Its cable crosses the deck and runs out to a bolt at the side of the planning table.
        CoastBench::Rod(*this,Root,{S*130,88,DeckTop+.6},{S*130,68,DeckTop+.6},.7,Brass);
        CoastBench::Rod(*this,Root,{S*130,68,DeckTop+.6},TableAt+FVector(S*64,0,1),.7,Brass);
        Box(Table,{S*59.5,0,2.5},{5,8,5},Slate,.5f,.4f);
        Bolt[B]=CoastBench::Solid(*this,Table,Tube,{S*BoltHome,0,2.4},{3,3,12},Brass,.6f,.3f);
        Bolt[B]->SetRelativeRotation(FRotator(90,0,0));
    }
    // The walker: a small paper visitor with a lantern, who tries the way in from the door.
    Stroller=Scene(Table,OnPlan(-1.,1.,1.2));
    auto* W=Stroller.Get();
    CoastBench::Solid(*this,W,Tube,{0,0,.4},{10,10,.8},Slate);
    CoastBench::Solid(*this,W,Peak,{0,0,7.3},{8.5,8.5,13},Coat,.1f,.45f);
    CoastBench::Solid(*this,W,Ball,{0,0,15.5},{6,6,6},Cream);
    CoastBench::Solid(*this,W,Ball,{0,-4.2,8.5},{2.8,2.8,2.8},Gold,.3f,.3f);

    // Behind the deck: the pavilion's back wall and posts, with the show screen dark until the plan is locked.
    Box(Root,{0,236,DeckTop+99},{300,6,198},Wall,0.f,.8f);
    for (double X:{-228.,-150.,150.,228.}) Box(Root,{X,232,DeckTop+97},{7,7,194},DarkTimber);
    Box(Root,{0,232,DeckTop+197},{470,8,8},DarkTimber);
    Box(Root,{0,232,193},{196,3,76},DarkTimber);
    Box(Root,{0,230,193},{186,2,66},Slate,.2f,.35f);
    ShowPicture=Scene(Root,{0,228.5,193});
    auto* Show=ShowPicture.Get();
    CoastDockFinish(Box(Show,FVector::ZeroVector,{186,1,66},Dusk,0.f,.4f),FLinearColor(Dusk),.4f,0.f,1.2f);
    CoastDockFinish(CoastBench::Solid(*this,Show,Ball,{48,-.8,10},{30,2,30},MoonGlow,0.f,.4f),FLinearColor(MoonGlow),.4f,0.f,2.6f);
    CoastDockFinish(Box(Show,{0,-.8,-23},{186,1,20},Teal,0.f,.4f),FLinearColor(Teal),.4f,0.f,1.4f);
    for (double X:{-62.,-20.,26.}) CoastDockFinish(Box(Show,{X,-1.2,-16},{34,1,3},Cream,0.f,.4f),FLinearColor(Cream),.4f,0.f,1.6f);
    // Paper lanterns hang from the beam on both sides of the wall.
    for (int K=0;K<6;++K)
    {
        const double X=(K<3 ? 1. : -1.)*(168.+22.*(K%3));
        CoastBench::Rod(*this,Root,{X,232,DeckTop+193},{X,232,DeckTop+180},.4,Slate);
        Lantern[K]=CoastBench::Solid(*this,Root,Ball,{X,232,DeckTop+172},{13,13,16},LampGold,0.f,.4f);
    }
    // The hedge and the dusk sky close the view, with the moon coming up over the hedge.
    Box(Root,{0,268,175},{1100,8,350},Dusk,0.f,.95f);
    Box(Root,{0,260,60},{1100,6,120},Hedge,0.f,.9f);
    for (double X=-520.;X<520.;X+=64.) CoastBench::Solid(*this,Root,Ball,{X+32,256,118+12*FMath::Sin(X*.045)},{78,22,60},LeafGreen,0.f,.9f);
    CoastDockFinish(CoastBench::Solid(*this,Root,Ball,{-196,262,178},{40,5,40},MoonGlow,0.f,.6f),FLinearColor(MoonGlow),.6f,0.f,1.5f);

    auto Light=[&](FVector At,float Lumens,FColor Tint,float Radius)
    {
        auto* L=Part<UPointLightComponent>(*this,Root);L->SetRelativeLocation(At);
        L->IntensityUnits=ELightUnits::Lumens;L->SetIntensity(Lumens);L->SetAttenuationRadius(1000.f);
        L->SetLightColor(Tint);L->SetSourceRadius(Radius);L->SetCastShadows(false);
    };
    Light({0,-160,330},240.f,FColor(255,232,200),70.f);
    Light({-240,70,250},80.f,FColor(196,222,240),80.f);
    Light({240,70,250},80.f,FColor(196,222,240),80.f);
    Light({0,170,250},100.f,FColor(255,226,190),60.f);
}

void ACoastThirtySixFloor::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    for (int Id=0;Id<36;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Small));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,FVector::ZeroVector);
        };
        WholeSkin[Id]=Body(Model(TEXT("ThirtySix"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        HalfSkin[Id]=Body(Model(TEXT("Eighteen"),FString::Printf(TEXT("Cell%02d"),ThirtySix::IndexInGroup(Id)+1)));
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* F=Shape(*this,Root,Mesh,FVector::ZeroVector);
        F->SetRelativeScale3D(FVector(Small));F->SetRelativeRotation(Facing);return F;
    };
    WholeFace=Face(Model(TEXT("ThirtySix"),TEXT("Features")));
    for (int G=0;G<2;++G) HalfFace[G]=Face(Model(TEXT("Eighteen"),TEXT("Features")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Thirty-Six's floor needs the prepared ThirtySix and Eighteen packages."));
}

void ACoastThirtySixFloor::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const int Next=int(P.Split)|(int(P.Hold[0])<<1)|(int(P.Hold[1])<<2);
    auto End=[&](int Id)
    {
        if (!P.Split) return MatSpot+LocalWhole(Id);
        const int G=ThirtySix::GroupForCell(Id,true);
        return (P.Hold[G] ? LatchSpot(G) : WaitSpot(G))+LocalHalf(ThirtySix::IndexInGroup(Id));
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(P.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<36;++Id) From[Id]=First ? End(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.85f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!P.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for (int Id=0;Id<36;++Id)
    {
        const FVector To=End(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // Splitting, the cells lift apart column by column; afterwards each Eighteen moves as one block.
        if (!From[Id].Equals(To,.5) && T<1.f) At.Z+=FMath::Sin(PI*U)*(bTransition ? 16.+1.5*(Id%6) : 12.);
        Units[Id]->SetRelativeLocation(At);
        WholeSkin[Id]->SetVisibility(bJoined);HalfSkin[Id]->SetVisibility(!bJoined);
    }
    const bool Swapping=bTransition && T>.025f && T<.96f;
    WholeFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-LocalWhole(0));
    WholeFace->SetVisibility(bJoined && !Swapping);
    for (int G=0;G<2;++G)
    {
        // Each Eighteen's first cell is the bottom cell of its own left column.
        HalfFace[G]->SetRelativeLocation(Units[G*3]->GetRelativeLocation()-LocalHalf(0));
        HalfFace[G]->SetVisibility(!bJoined && !Swapping);
    }
}

void ACoastThirtySixFloor::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    PoseCast(Dt);
    // The plan turns a quarter turn at a time, lifted clear of the rails and the door posts while it turns.
    // Freed, it floats a little above the table; held or locked, it lies flat with both bolts home.
    if (First) {SpinGoal=90.f*P.Turn;Spin=SpinGoal;}
    Spin=FMath::FInterpConstantTo(Spin,SpinGoal,Dt,140.f);
    const float Rest=(P.Freed && !P.Locked) ? 2.5f : 0.f;
    Raise=First ? Rest : FMath::FInterpConstantTo(Raise,Rest,Dt,5.f);
    const float Off=FMath::Min(1.f,FMath::Abs(SpinGoal-Spin)/90.f);
    const float Lift=Raise+12.f*FMath::Sqrt(FMath::Max(0.f,FMath::Sin(PI*Off)));
    PlanTile->SetRelativeLocationAndRotation(FVector(0,0,Lift),FRotator(0,Spin,0));
    for (int B=0;B<2;++B)
    {
        const double S=Bank(B);
        // A held latch draws back its own bolt. Held together, both bolts stay back until the plan is locked.
        const float Drawn=(!P.Locked && (P.Freed || (P.Split && P.Hold[B]))) ? 1.f : 0.f;
        Pull[B]=First ? Drawn : FMath::FInterpConstantTo(Pull[B],Drawn,Dt,2.5f);
        Bolt[B]->SetRelativeLocation({S*(BoltHome+BoltTravel*Pull[B]),0,2.4});
        // The pad sinks under an Eighteen that has arrived on it, and the lamp tells the latch's state.
        const bool Stood=P.Split && P.Hold[B] && FVector::Dist2D(Units[B*3]->GetRelativeLocation(),LatchSpot(B)+LocalHalf(0))<3.;
        LatchPad[B]->SetRelativeLocation({S*130,116,DeckTop+(Stood ? .4 : 1.2)});
        const FColor Lamp=P.Locked ? LampGold : P.Freed ? LampGreen : Stood ? LampAmber : LampRed;
        CoastDockFinish(LatchLamp[B].Get(),FLinearColor(Lamp),.3f,0.f,(P.Locked || P.Freed) ? 2.f : Stood ? 1.6f : .7f);
    }
    // A plan that does not fit shows which piece to look at: that piece glows and fades, slowly.
    const float Beat=.5f+.5f*FMath::Sin(float(GetWorld()->GetTimeSeconds())*4.f);
    const bool Settled=FMath::IsNearlyEqual(Spin,SpinGoal,.5f);
    const ThirtySix::EPiece Odd=(P.Freed && !P.Locked && Settled) ? P.Wrong() : ThirtySix::EPiece::None;
    for (int K=0;K<7;++K)
    {
        // The carpet lights behind the walker, position by position, and stays lit on a walked route.
        const bool Lit=P.Walked && (Trip>=1.f || Trip*7.f>=K+.5f);
        CoastDockFinish(Runner[K].Get(),FLinearColor(Carpet),.85f,0.f,Lit ? .9f : Odd==ThirtySix::EPiece::Aisle ? .15f+.9f*Beat : 0.f);
    }
    CoastDockFinish(Cushion.Get(),FLinearColor(BenchBlue),.8f,0.f,Odd==ThirtySix::EPiece::Bench ? .15f+.9f*Beat : 0.f);
    CoastDockFinish(ScreenLit.Get(),FLinearColor(Cream),.3f,0.f,
        P.Locked ? 2.4f : Odd==ThirtySix::EPiece::Screen ? .15f+.9f*Beat : (P.Freed && P.Fits()) ? 1.1f : .25f);
    // Locked, the pavilion is ready: the show screen lights and the lanterns glow.
    ShowPicture->SetVisibility(P.Locked,true);
    for (int K=0;K<6;++K) CoastDockFinish(Lantern[K].Get(),FLinearColor(LampGold),.4f,0.f,P.Locked ? 2.2f : .05f);
    // The walker waits on the ramp outside the door, walks the aisle of a plan that fits, and rests
    // by the listening bench once the route has been walked.
    if (Trip<1.f) Trip=FMath::Min(1.f,Trip+Dt/2.6f);
    FVector At=AlongAisle(P.Turn,P.Walked ? Trip : 0.f,Lift);
    if (Trip<1.f) At.Z+=1.2*FMath::Abs(FMath::Sin(Trip*PI*8.f));
    Stroller->SetRelativeLocation(At);
}

void ACoastThirtySixFloor::Sound(Action A,bool Milestone)
{
    const auto& P=Puzzle;
    FCoastBenchSynth Synth(A==Action::Walk ? 3.3f : 2.4f);
    switch (A)
    {
    case Action::Regroup: Synth.Clasp(0.f,330.f); break;
    case Action::LeftLatch: case Action::RightLatch:
        // An Eighteen settles onto a latch and its bolt slides back; both held together, the plan comes free.
        Synth.Clasp(0.f,262.f);
        if (P.Hold[A==Action::RightLatch ? 1 : 0]) Synth.Tick(.5f,.8f);
        if (Milestone) {Synth.Tick(.62f,.8f);Synth.Chime(.9f);}
        break;
    case Action::Turn: case Action::TurnBack:
        // The turntable clicks through a quarter turn and the plan settles; a plan that fits rings.
        for (int K=0;K<4;++K) Synth.Tick(K*.14f,.7f);
        Synth.Clasp(.66f,P.Fits() ? 196.f : 110.f);
        if (P.Fits()) Synth.Chime(.8f);
        break;
    case Action::Walk:
        // Seven steps along the carpet.
        for (int K=0;K<7;++K) Synth.Clasp(.25f+K*.36f,K%2 ? 196.f : 174.f);
        break;
    case Action::Lock:
        // Both bolts go home.
        Synth.Tick(0.f);Synth.Tick(.16f);Synth.Clasp(.34f,131.f);Synth.Chime(.6f);
        break;
    default: return;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
