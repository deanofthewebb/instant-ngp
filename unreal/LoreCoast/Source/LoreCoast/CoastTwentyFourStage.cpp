#include "CoastTwentyFourTrolley.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "CoastPhraseTray.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace CoastBench;
using TwentyFour=FCoastTwentyFourPuzzle;
using Action=FCoastTwentyFourPuzzle::EAction;
using EShape=FCoastTwentyFourPuzzle::EShape;

namespace
{
// This set's cells are a little smaller than the map room's, so that the 8-tall and the 8-wide outline stay in frame.
constexpr double Unit=Scale*.85, Pitch=80.*Unit;
// The workshop's back wall, the delivery lane behind it and the trolley's deck, in toy-scale centimetres.
constexpr double WallY=150., WallDeep=14., WallFront=WallY-WallDeep*.5, WallBack=WallY+WallDeep*.5, WallHigh=320., LaneY=198., DeckTop=12., Slack=2.;
constexpr double DoorX[2]={106.,-90.}, PassageX=0., PassageClear=TwentyFour::PassageWide*Pitch+2.*Slack, PassageTop=(36.+80.*7.)*Unit;
// A trip reaches its far end at TurnAt and leaves it at LeaveAt.
constexpr float TurnAt=.42f, LeaveAt=.58f;
const FColor Plaster(232,222,200),Dado(170,156,134),Planks(196,158,112),PlankGap(150,116,80),Timber(184,134,90),DarkTimber(122,84,56),
    Steel(86,92,98),Brass(188,143,80),Gold(232,182,74),Slate(54,63,72),Teal(34,94,89),Ochre(214,160,84),Cream(240,232,212),
    Rubber(66,76,82),MatLine(226,208,150),Paving(204,146,108),Kerb(232,222,198),Sky(162,208,236),Sea(64,152,196),Hill(98,140,104),
    Signal(206,72,62),Ready(96,184,104),Apricot(240,138,30),Paper(244,241,234),Awning(206,72,62);

// A door's clear width and the height of its head: its cells and a little slack, above the trolley's deck.
double DoorClear(int Door) { return TwentyFour::DoorWide(Door)*Pitch+2.*Slack; }
double DoorTop(int Door) { return DeckTop+TwentyFour::DoorTall(Door)*Pitch+Slack; }
// The turning mat is the middle of the set. The Twelves wait at its sides, clear of both doors.
const FVector MatSpot(0,0,0);
FVector TwelveWait(int G) { return FVector(G ? -152. : 152.,30,0); }
// In front of a door, in its mouth with the cells just short of the frame, and through it on the lane.
FVector DoorFront(int Door) { return FVector(DoorX[Door],92,0); }
FVector DoorMouth(int Door) { return FVector(DoorX[Door],WallFront-Pitch*.5-1.,0); }
FVector LaneSpot(int Door) { return FVector(DoorX[Door],LaneY,0); }
// Cells count along the rows from the bottom; column 0 stands on the left (+X, screen left).
FVector InWhole(int Id) { return FVector((1.5-Id%4)*Pitch,0,(76.+80.*(Id/4))*Unit); }
FVector InTwelve(int K) { return FVector((K%2 ? -40. : 40.)*Unit,0,(76.+80.*(K/2))*Unit); }
// A cell's place over the middle of the trolley. Standing, Twenty-Four keeps its feet under it on the deck;
// the other outlines rest flat on the deck, so that a door's marks count their cells.
FVector OnDeck(EShape S,int Id)
{
    if (S==EShape::Stand) return FVector(0,0,DeckTop)+InWhole(Id);
    const int W=TwentyFour::Wide(S);
    return FVector(((W-1)*.5-Id%W)*Pitch,0,DeckTop+(40.+80.*(Id/W))*Unit);
}
// The point a share T (0 to 1) of the way along a path of straight legs.
FVector AlongLegs(const FVector* Stops,int Count,double T)
{
    double Whole=0.;
    for (int I=0;I+1<Count;++I) Whole+=(Stops[I+1]-Stops[I]).Size();
    double Way=FMath::Clamp(T,0.,1.)*Whole;
    for (int I=0;I+1<Count;++I)
    {
        const double Leg=(Stops[I+1]-Stops[I]).Size();
        if (Way<=Leg || I+2==Count) return FMath::Lerp(Stops[I],Stops[I+1],Leg>0. ? FMath::Clamp(Way/Leg,0.,1.) : 1.);
        Way-=Leg;
    }
    return Stops[Count-1];
}
// A trip goes out, waits at its far end and comes back: 0 at home, 1 at the far end.
double Reach(float T)
{
    if (T<TurnAt) return FMath::SmoothStep(0.f,1.f,T/TurnAt);
    if (T<LeaveAt) return 1.;
    return 1.-FMath::SmoothStep(0.f,1.f,(T-LeaveAt)/(1.f-LeaveAt));
}
// Twelve G leaves the workshop by the side passage and walks the lane to the back of its own door.
FVector TwelveOnTrip(int G,float T)
{
    const FVector Stops[4]={TwelveWait(G),FVector(PassageX,96,0),FVector(PassageX,LaneY,0),LaneSpot(G)};
    return AlongLegs(Stops,4,Reach(T));
}
// The trolley rolls from the mat to a door: through to the lane if its outline fits, otherwise up to the frame.
FVector TrolleyOnTrip(int Door,bool Through,float T)
{
    const FVector Stops[3]={MatSpot,DoorFront(Door),Through ? LaneSpot(Door) : DoorMouth(Door)};
    return AlongLegs(Stops,3,Reach(T));
}
}

void ACoastTwentyFourTrolley::Build()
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
    // The workshop's floor of long boards, the paved delivery lane behind the wall, and the inlet beyond the lane's kerb.
    Box(Root,{0,-66,-2},{1000,446,4},Planks,0.f,.8f);
    for (double X=-475.;X<500.;X+=50.) Box(Root,{X,-66,.05},{.8,446,.2},PlankGap,0.f,.9f);
    Box(Root,{0,208,-2},{760,102,4},Paving,0.f,.8f);
    Box(Root,{0,250,5},{760,6,10},Kerb);
    CoastDockFinish(Box(Root,{0,262,34},{760,4,72},Sea),FLinearColor(Sea),.3f,.05f,.25f);
    CoastDockFinish(Box(Root,{0,264,170},{760,4,208},Sky),FLinearColor(Sky),.9f,0.f,.45f);
    Box(Root,{-150,261,74},{200,3,12},Hill,0.f,.9f);
    CoastBench::Solid(*this,Root,Peak,{96,260,86},{20,3,30},Paper);
    Box(Root,{96,260,69},{30,3,5},DarkTimber);

    // The back wall, wide and high enough to close the view, with its three openings:
    // the wide hatch on the left, the side passage, and the tall door on the right.
    const double Edge[6]={DoorX[0]+DoorClear(0)*.5,DoorX[0]-DoorClear(0)*.5,PassageX+PassageClear*.5,PassageX-PassageClear*.5,
        DoorX[1]+DoorClear(1)*.5,DoorX[1]-DoorClear(1)*.5};
    const double Head[3]={DoorTop(0),PassageTop,DoorTop(1)};
    auto Wall=[&](double Left,double Right,double Bottom)
    {
        Box(Root,{(Left+Right)*.5,WallY,(Bottom+WallHigh)*.5},{Left-Right,WallDeep,WallHigh-Bottom},Plaster,0.f,.85f);
        // A darker dado along the foot of every solid stretch.
        if (Bottom<=0.) Box(Root,{(Left+Right)*.5,WallFront-.3,13},{Left-Right,.6,26},Dado,0.f,.8f);
    };
    Wall(500,Edge[0],0);Wall(Edge[1],Edge[2],0);Wall(Edge[3],Edge[4],0);Wall(Edge[5],-500,0);
    for (int K=0;K<3;++K) Wall(Edge[2*K],Edge[2*K+1],Head[K]);
    // Each opening's frame carries one pale mark for every cell it lets through: across its head and up one side.
    auto Frame=[&](double X,double Clear,double Top,int Across,int Up,FColor Paint)
    {
        for (double S:{-1.,1.}) Box(Root,{X+S*(Clear*.5+2.5),WallFront-1.5,(Top+5.)*.5},{5,3,Top+5.},Paint,.1f,.5f);
        Box(Root,{X,WallFront-1.5,Top+2.5},{Clear+10.,3,5},Paint,.1f,.5f);
        for (int K=0;K<Across;++K) Box(Root,{X+((Across-1)*.5-K)*Pitch,WallFront-3.3,Top+2.5},{Pitch-1.4,.8,3.4},Cream);
        for (int K=0;K<Up;++K) Box(Root,{X+Clear*.5+2.5,WallFront-3.3,DeckTop+(K+.5)*Pitch},{3.4,.8,Pitch-1.4},Cream);
    };
    Frame(DoorX[0],DoorClear(0),DoorTop(0),TwentyFour::DoorWide(0),TwentyFour::DoorTall(0),Teal);
    Frame(DoorX[1],DoorClear(1),DoorTop(1),TwentyFour::DoorWide(1),TwentyFour::DoorTall(1),Ochre);
    Frame(PassageX,PassageClear,PassageTop,TwentyFour::PassageWide,0,DarkTimber);

    // The clear turning mat, and a bay painted on the boards in front of each door, as wide as the door.
    Box(Root,MatSpot+FVector(0,0,.25),{176,50,.5},Rubber,0.f,.9f);
    for (double S:{-1.,1.})
    {
        Box(Root,MatSpot+FVector(0,S*23.,.6),{172,1.2,.3},MatLine);
        Box(Root,MatSpot+FVector(S*86.,0,.6),{1.2,47.2,.3},MatLine);
    }
    for (int D=0;D<2;++D)
    {
        const double Bay=DoorClear(D)-4.;
        for (double S:{-1.,1.}) Box(Root,{DoorX[D]+S*Bay*.5,WallFront-24.,.3},{1.6,46,.3},D ? Ochre : Teal);
        Box(Root,{DoorX[D],WallFront-47.,.3},{Bay,1.6,.3},D ? Ochre : Teal);

        // The bar on the lane side: striped beams across the opening. Lifted, they stand clear above the door's head.
        Gate[D]=Scene(Root,{DoorX[D],WallBack+3.,0});
        const double Beam=DoorClear(D)+16.;
        for (double Z:{46.,106.})
        {
            if (Z>DoorTop(D)) continue;
            Box(Gate[D].Get(),{0,0,Z},{Beam,4,8},Cream);
            for (double X=-Beam*.5+9.;X<Beam*.5-4.;X+=24.) Box(Gate[D].Get(),{X,-.4,Z},{12,4.2,8.2},Signal);
        }
        Lamp[D]=CoastBench::Solid(*this,Root,Ball,{DoorX[D],WallFront-3.,DoorTop(D)+11.},{9,6,9},Signal,0.f,.3f);

        // The door's template board: 24 small cells in the outline that fits, shown once the trolley has been through.
        // The wide one hangs over the hatch; the tall one hangs beside the tall door.
        const int W=TwentyFour::DoorWide(D),H=TwentyFour::DoorTall(D);
        const FVector Middle=D ? FVector(Edge[5]-22.,WallFront-1.,100) : FVector(DoorX[0],WallFront-1.,DoorTop(0)+34.);
        Box(Root,Middle,{W*6.+8.,2,H*6.+8.},Brass,.55f,.35f);
        Box(Root,Middle+FVector(0,-.8,0),{W*6.+4.,1.2,H*6.+4.},Slate);
        for (int K=0;K<24;++K)
            Card[D][K]=Box(Root,Middle+FVector(((W-1)*.5-K%W)*6.,-1.7,(K/W-(H-1)*.5)*6.),{5.2,1,5.2},K<20 ? Paper : Ready,0.f,.4f);
    }

    // The display trolley: a low deck on four casters. Its width follows the outline it carries.
    Cart=Scene(Root,MatSpot);
    Board=Box(Cart.Get(),{0,0,DeckTop-1.5},{100,26,3},Timber,0.f,.5f);
    Skirt=Box(Cart.Get(),{0,-13.3,DeckTop-1.6},{100,.8,3.4},Apricot,0.f,.45f);
    for (int K=0;K<4;++K)
    {
        Wheel[K]=CoastBench::Solid(*this,Cart.Get(),Tube,FVector::ZeroVector,{9,9,3},Slate,.2f,.5f);
        Wheel[K]->SetRelativeRotation(FRotator(90,0,0));
    }

    // Left of the hatch: shelves of paper props for the portable exhibit. Right of the tall door: a bench under a tool board.
    for (double Z:{62.,104.}) Box(Root,{262,WallFront-8.,Z},{120,16,3},DarkTimber);
    for (double X:{203.,321.}) Box(Root,{X,WallFront-8.,56},{3,16,112},DarkTimber);
    Box(Root,{226,WallFront-8.,72},{16,12,17},Apricot);
    CoastBench::Solid(*this,Root,Peak,{250,WallFront-8.,74.5},{16,16,22},Teal,.1f,.45f);
    CoastBench::Solid(*this,Root,Ball,{274,WallFront-8.,71},{15,15,15},Gold,.3f,.3f);
    Box(Root,{298,WallFront-8.,70},{14,12,13},Awning);
    for (int K=0;K<4;++K)
        CoastBench::Solid(*this,Root,Tube,{223.+26.*K,WallFront-8.,109},{7,7,22},K%2 ? Cream : Paper)->SetRelativeRotation(FRotator(90,0,0));
    Box(Root,{-262,WallFront-17.,52},{116,34,4},Timber);
    for (double X:{-312.,-212.}) for (double Y:{WallFront-30.,WallFront-5.}) Box(Root,{X,Y,25},{4,4,50},DarkTimber);
    Box(Root,{-262,WallFront-1.,106},{104,2,62},DarkTimber,0.f,.8f);
    for (int K=0;K<5;++K) Box(Root,{-302.+20.*K,WallFront-2.6,106.+5.*(K%2)},{3.+2.*(K%3),1.2,30.-4.*(K%3)},K%2 ? Steel : Brass,.5f,.4f);
    // A small paper theatre waits on the bench.
    Box(Root,{-284,WallFront-17.,63},{28,18,18},Teal,.1f,.45f);
    Box(Root,{-284,WallFront-26.3,63},{21,.6,12},Cream);
    Box(Root,{-284,WallFront-17.,73.5},{32,20,3},Awning);

    auto Light=[&](FVector At,float Lumens,FColor Tint,float Radius)
    {
        auto* L=Part<UPointLightComponent>(*this,Root);L->SetRelativeLocation(At);
        L->IntensityUnits=ELightUnits::Lumens;L->SetIntensity(Lumens);L->SetAttenuationRadius(1000.f);
        L->SetLightColor(Tint);L->SetSourceRadius(Radius);L->SetCastShadows(false);
    };
    Light({0,-150,340},240.f,FColor(255,232,200),70.f);
    Light({-240,80,260},80.f,FColor(196,222,240),80.f);
    Light({240,80,260},80.f,FColor(196,222,240),80.f);
    Light({0,215,230},110.f,FColor(236,244,255),90.f);
}

void ACoastTwentyFourTrolley::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    for (int Id=0;Id<24;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Unit));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,FVector::ZeroVector);
        };
        WholeSkin[Id]=Body(Model(TEXT("TwentyFour"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        TwelveSkin[Id]=Body(Model(TEXT("Twelve"),FString::Printf(TEXT("Cell%02d"),TwentyFour::IndexInGroup(Id)+1)));
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* F=Shape(*this,Root,Mesh,FVector::ZeroVector);
        F->SetRelativeScale3D(FVector(Unit));F->SetRelativeRotation(Facing);return F;
    };
    WholeFace=Face(Model(TEXT("TwentyFour"),TEXT("Features")));
    for (int G=0;G<2;++G) TwelveFace[G]=Face(Model(TEXT("Twelve"),TEXT("Features")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Twenty-Four's trolley needs the prepared TwentyFour and Twelve packages."));
}

bool ACoastTwentyFourTrolley::Outbound() const
{
    return Trip<TurnAt;
}

void ACoastTwentyFourTrolley::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const int Next=int(P.Split)|(int(P.Shape)<<1);
    const FVector Floor=Cart->GetRelativeLocation();
    auto End=[&](int Id)
    {
        if (!P.Split) return Floor+OnDeck(P.Shape,Id);
        const int G=TwentyFour::GroupForCell(Id,true);
        const FVector Spot=Route==1+G && Trip<1.f ? TwelveOnTrip(G,Trip) : TwelveWait(G);
        return Spot+InTwelve(TwentyFour::IndexInGroup(Id));
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(P.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<24;++Id) From[Id]=First ? End(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.85f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!P.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for (int Id=0;Id<24;++Id)
    {
        const FVector To=End(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // Splitting or changing outline, every cell hops to its new place; afterwards a block moves as one.
        if (!From[Id].Equals(To,.5) && T<1.f) At.Z+=FMath::Sin(PI*U)*(bTransition ? 26.+2.*(Id%6) : 10.+3.*(Id%4));
        Units[Id]->SetRelativeLocation(At);
        WholeSkin[Id]->SetVisibility(bJoined);TwelveSkin[Id]->SetVisibility(!bJoined);
    }
    // A face shows only on a block at rest: Twenty-Four's in the standing 4 by 6 outline, a Twelve's while it is not in the passage.
    const bool Settled=T>=.96f;
    WholeFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-InWhole(0));
    WholeFace->SetVisibility(bJoined && P.Shape==EShape::Stand && Settled);
    for (int G=0;G<2;++G)
    {
        TwelveFace[G]->SetRelativeLocation(Units[2*G]->GetRelativeLocation()-InTwelve(0));
        TwelveFace[G]->SetVisibility(!bJoined && Settled && !(Route==1+G && Trip<1.f));
    }
}

void ACoastTwentyFourTrolley::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    // A Twelve's walk takes five seconds; the trolley's run to a door is shorter when it only meets the frame.
    if (Trip<1.f) Trip=FMath::Min(1.f,Trip+Dt/(Route<3 ? 5.f : bFitted ? 3.8f : 2.4f));
    FVector Floor=MatSpot;
    if (Route>=3 && Trip<1.f)
    {
        Floor=TrolleyOnTrip(Route-3,bFitted,Trip);
        // A misfit knocks twice on the frame before it rolls back.
        if (!bFitted && Trip>=TurnAt && Trip<LeaveAt) Floor.Y-=3.*FMath::Abs(FMath::Sin(2.f*PI*(Trip-TurnAt)/(LeaveAt-TurnAt)));
    }
    Cart->SetRelativeLocation(Floor);
    PoseCast(Dt);
    // The deck is as wide as the outline it carries; split, it waits as wide as standing Twenty-Four.
    const float Span=float(TwentyFour::Wide(P.Split ? EShape::Stand : P.Shape)*Pitch+2.);
    BoardWide=First ? Span : FMath::FInterpConstantTo(BoardWide,Span,Dt,170.f);
    Board->SetRelativeScale3D({BoardWide/100.,.26,.03});
    Skirt->SetRelativeScale3D({BoardWide/100.,.008,.034});
    for (int K=0;K<4;++K) Wheel[K]->SetRelativeLocation({(K%2 ? -1. : 1.)*(BoardWide*.5-6.),K<2 ? -9. : 9.,4.5});
    for (int D=0;D<2;++D)
    {
        // A bar stays down until its Twelve has reached it, and a template shows once the trolley is through.
        const float Up=P.Unbarred[D] && !(Route==1+D && Outbound()) ? 1.f : 0.f;
        Lift[D]=First ? Up : FMath::FInterpConstantTo(Lift[D],Up,Dt,2.2f);
        Gate[D]->SetRelativeLocation({DoorX[D],WallBack+3.,Lift[D]*DoorTop(D)});
        const bool Clear=Lift[D]>.98f;
        CoastDockFinish(Lamp[D].Get(),FLinearColor(Clear ? Ready : Signal),.3f,0.f,Clear ? 1.6f : .6f);
        const bool Kept=P.Passed[D] && !(bFresh && Route==3+D && Outbound());
        for (int K=0;K<24;++K) Card[D][K]->SetVisibility(Kept);
    }
}

void ACoastTwentyFourTrolley::Sound(Action A,bool Milestone)
{
    const bool Trolley=A==Action::TryWide || A==Action::TryTall;
    FCoastBenchSynth Synth(A==Action::UnbarWide || A==Action::UnbarTall ? 5.2f : Trolley ? 4.f : 1.6f);
    switch (A)
    {
    case Action::Regroup: Synth.Clasp(0.f,330.f); break;
    case Action::UnbarWide: case Action::UnbarTall:
        // Footsteps through the side passage, the bar's pawl and its thump, and the footsteps back.
        for (int K=0;K<7;++K) Synth.Clasp(.15f+K*.27f,K%2 ? 196.f : 174.f);
        for (int K=0;K<4;++K) Synth.Tick(2.15f+K*.11f,.8f);
        Synth.Clasp(2.62f,110.f);
        for (int K=0;K<7;++K) Synth.Clasp(3.f+K*.27f,K%2 ? 174.f : 196.f);
        break;
    case Action::Stand: case Action::Low: case Action::Tower: case Action::Long:
        // The cells click into their new rows.
        for (int K=0;K<6;++K) Synth.Tick(K*.11f,.6f);
        Synth.Clasp(.72f,262.f);
        break;
    case Action::TryWide: case Action::TryTall:
        // Casters over the boards to the door.
        for (int K=0;K<(bFitted ? 12 : 8);++K) Synth.Tick(.08f+K*.12f,.4f);
        if (!bFitted)
        {
            // Two knocks on the frame, and the casters back to the mat.
            Synth.Clasp(1.02f,98.f);Synth.Clasp(1.2f,110.f);
            for (int K=0;K<7;++K) Synth.Tick(1.45f+K*.12f,.3f);
            break;
        }
        // Through: a new template rings, and the casters come back.
        if (Milestone) Synth.Chime(1.65f);
        else Synth.Clasp(1.65f,262.f);
        for (int K=0;K<12;++K) Synth.Tick(2.3f+K*.12f,.4f);
        break;
    default: return;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
