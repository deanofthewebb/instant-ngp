#include "CoastThirtyCanopy.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "CoastPhraseTray.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace CoastBench;
using Thirty=FCoastThirtyPuzzle;
using Action=FCoastThirtyPuzzle::EAction;
using ESpot=FCoastThirtyPuzzle::ESpot;
using ERefusal=FCoastThirtyPuzzle::ERefusal;

namespace
{
// Thirty is six cells wide, so this cast stands at three quarters of the map room's toy scale: one cell is 16.2 cm.
constexpr double Unit=Scale*.75;
// The stage in toy-scale centimetres: the deck, the eaves the two halves hinge on, the gap they leave at the ridge,
// the height of a slack half's inner edge and the rise of one mark, the ridge pole, the masts and the prop spots.
constexpr double DeckTop=6., DeckFront=28., DeckHalf=92., EaveX=88., EaveZ=110., GapX=7., Span=EaveX-GapX, RoofLow=50., MarkStep=6.,
    RoofY=88., RoofDeep=104., RoofFront=RoofY-RoofDeep*.5, RidgeZ=147., MastX=100., MastY=34., FrontY=56., SideX=70.;
const FColor Terrace(214,206,186),Kerb(232,222,198),Sea(70,140,190),Foam(206,232,240),Sky(196,222,236),Headland(96,140,104),
    Timber(184,134,90),DarkTimber(122,84,56),Steel(86,92,98),Brass(188,143,80),Gold(232,182,74),Slate(54,63,72),Cream(240,232,212),
    Scarlet(206,72,62),Canvas(244,236,214),Hedge(58,104,66),LeafGreen(104,170,84),Paper(244,238,220),Felt(52,104,96),Refuse(214,58,50),
    Pale(226,220,200),Cord(171,137,92),BuoyRed(212,70,56),Ember(236,150,62),Lantern(255,226,170);

double Bank(int B) { return B ? -1. : 1.; }
// Cells count along the rows from the bottom; column 0 stands on the left (+X, screen left).
FVector LocalThirty(int Id) { return FVector((2.5-Id%6)*80.*Unit,0,(76.+80.*(Id/6))*Unit); }
FVector LocalFifteen(int K) { return FVector((1-K%3)*80.*Unit,0,(76.+80.*(K/3))*Unit); }
// Whole and with the roofline still open, Thirty waits on the terrace; once it is joined, Thirty stands beneath the big top.
const FVector ThirtyHome(0,-45,0), StageMark(0,95,DeckTop);
// A Fifteen waits at the side of the terrace, clear of the stage, and steps back from there to its handwheel.
FVector WaitSpot(int G) { return FVector(Bank(G)*140.,-45,0); }
FVector WheelSpot(int G) { return FVector(Bank(G)*142.,30,0); }
FVector Eave(int B) { return FVector(Bank(B)*EaveX,RoofY,EaveZ); }
// A positive angle raises the half's inner edge.
FQuat Swing(int B,double Degrees) { return FQuat(FVector::YAxisVector,FMath::DegreesToRadians(Bank(B)*Degrees)); }
// The height of a half's inner edge with so many marks up; mark fifteen is the ridge.
double EdgeZ(double Marks) { return RoofLow+MarkStep*Marks; }
// Each prop keeps its own lane on the terrace in front of the stage, and waits on it beside the step.
double PropLane(int K) { return K ? -6. : 10.; }
FVector PropPlace(int K,ESpot Spot)
{
    switch (Spot)
    {
    case ESpot::Left: return FVector(SideX,FrontY,DeckTop);
    case ESpot::Centre: return FVector(0,FrontY,DeckTop);
    case ESpot::Right: return FVector(-SideX,FrontY,DeckTop);
    default: return FVector(K ? -46. : 46.,PropLane(K),0);
    }
}
// A prop travels down to its lane, along the terrace and up at its spot, so that nothing crosses in front of Thirty
// and two props that trade sides never meet.
FVector Along(int K,const FVector& A,const FVector& B,double T)
{
    const double LaneY=PropLane(K);
    const FVector Stops[4]={A,FVector(A.X,LaneY,0),FVector(B.X,LaneY,0),B};
    const double Legs[3]={(Stops[1]-Stops[0]).Size2D(),(Stops[2]-Stops[1]).Size2D(),(Stops[3]-Stops[2]).Size2D()};
    double Way=FMath::Clamp(T,0.,1.)*(Legs[0]+Legs[1]+Legs[2]);
    FVector At=B;
    for (int I=0;I<3;++I)
    {
        if (Way<=Legs[I] && Legs[I]>0.) {At=FMath::Lerp(Stops[I],Stops[I+1],Way/Legs[I]);break;}
        Way-=Legs[I];
    }
    // Up and down the deck's front edge in a small hop.
    At.Z=DeckTop*FMath::SmoothStep(DeckFront-9.,DeckFront+1.,At.Y)+7.*FMath::Max(0.,1.-FMath::Abs(At.Y-DeckFront+4.)/13.);
    return At;
}
}

void ACoastThirtyCanopy::Build()
{
    auto* Root=GetRootComponent();
    auto* Cube=BasicShape(TEXT("Cube"));auto* Tube=BasicShape(TEXT("Cylinder"));auto* Ball=BasicShape(TEXT("Sphere"));
    auto Box=[&](USceneComponent* P,FVector At,FVector Size,FColor Color,float Metal=0.f,float Rough=.7f)
    {
        return CoastBench::Solid(*this,P,Cube,At,Size,Color,Metal,Rough);
    };
    auto Round=[&](USceneComponent* P,FVector At,FVector Size,FColor Color,float Metal=0.f,float Rough=.7f)
    {
        return CoastBench::Solid(*this,P,Ball,At,Size,Color,Metal,Rough);
    };
    auto Disc=[&](USceneComponent* P,FVector At,FVector Size,FColor Color,float Metal=0.f,float Rough=.7f)
    {
        return CoastBench::Solid(*this,P,Tube,At,Size,Color,Metal,Rough);
    };
    auto Scene=[&](USceneComponent* P,FVector At)
    {
        auto* C=Part<USceneComponent>(*this,P);C->SetRelativeLocation(At);return C;
    };
    // The quay terrace beside the inlet. The camera looks in from the water, so whatever stands at the
    // front centre of the stage hides the show from the inlet.
    Box(Root,{0,85,-5},{1000,330,10},Terrace,0.f,.85f);
    Box(Root,{0,-77,1.2},{1000,6,2.4},Kerb);
    Box(Root,{0,-300,-9},{1000,440,2},Sea,.1f,.2f);
    for (double X:{-310.,-120.,90.,300.}) Box(Root,{X,-104.-.02*X,-7.8},{64,2.4,.4},Foam);
    // The inlet's signal buoy rides straight out from the stage, on the sight line the pale studs mark.
    Round(Root,{0,-108,-6},{17,17,12},BuoyRed,0.f,.4f);
    Disc(Root,{0,-108,3},{4,4,10},Cream);
    Round(Root,{0,-108,9.5},{5,5,5},Gold,.3f,.3f);
    for (double Y:{-64.,-50.,-36.,-22.,-8.,6.}) Disc(Root,{0,Y,.4},{5,5,.8},Pale);
    for (double Y:{35.,41.,74.,80.}) Disc(Root,{0,Y,DeckTop+.3},{4,4,.6},Pale);
    // Behind the stage: the evening sky, the hills across the little harbor and a hedge.
    Box(Root,{0,246,170},{1000,6,340},Sky);
    Box(Root,{120,242,66},{520,6,36},Headland,0.f,.9f);
    Box(Root,{-260,241,58},{300,6,20},Headland,0.f,.9f);
    Box(Root,{0,232,20},{1000,14,40},Hedge,0.f,.9f);
    for (double X=-470.;X<480.;X+=58.) Round(Root,{X,226,36.+5.*FMath::Sin(X*.07)},{66,24,30},LeafGreen,0.f,.9f);
    // The stage: a timber deck with a step, a painted mark for Thirty and three spots along its front edge.
    Box(Root,{0,90,DeckTop*.5},{2*DeckHalf,124,DeckTop},Timber,0.f,.6f);
    for (double Y=41.;Y<150.;Y+=13.) Box(Root,{0,Y,DeckTop},{2*DeckHalf,.8,.3},DarkTimber);
    Box(Root,{0,23,1.5},{40,10,3},Timber,0.f,.6f);
    Box(Root,{0,95,DeckTop+.1},{108,22,.3},Cream,0.f,.8f);
    for (int S=0;S<3;++S)
        SpotDisc[S]=Disc(Root,{(1-S)*SideX,FrontY,DeckTop+.4},{27,27,.8},S==1 ? Pale : Brass,S==1 ? 0.f : .5f,.4f);
    // Four posts carry the eave beams; a king post at the back carries the ridge pole forward to the front.
    for (double S:{-1.,1.})
    {
        for (double Y:{40.,140.}) Box(Root,{S*EaveX,Y,(DeckTop+EaveZ)*.5-2.},{4,4,EaveZ-DeckTop-4.},DarkTimber);
        Box(Root,{S*(EaveX+.5),RoofY,EaveZ-2.6},{5,RoofDeep+10.,4},DarkTimber);
    }
    Box(Root,{0,148,(DeckTop+RidgeZ)*.5},{5,5,RidgeZ-DeckTop},DarkTimber);
    Box(Root,{0,RoofY+3.,RidgeZ},{4,RoofDeep+12.,4},DarkTimber);

    for (int B=0;B<2;++B)
    {
        const double S=Bank(B);
        // A mast at each front corner: fifteen marks up its face, every fifth one larger, and a pennant on top.
        Box(Root,{S*MastX,MastY+3.,92},{5,5,184},DarkTimber);
        Box(Root,{S*(MastX+8.5),MastY+3.,178},{12,.8,7},Scarlet);
        // Bunting runs from the mast top out to a lamp post at the side of the terrace.
        const FVector MastTop(S*MastX,MastY+3.,184),PostTop(S*214.,124,150);
        Box(Root,{PostTop.X,PostTop.Y,75},{4,4,150},DarkTimber);
        CoastDockFinish(Round(Root,PostTop+FVector(0,0,6),{12,12,12},Lantern,0.f,.4f),FLinearColor(Lantern),.4f,0.f,1.2f);
        CoastBench::Rod(*this,Root,MastTop,PostTop,.4,Cord);
        for (int K=1;K<8;++K)
            Box(Root,FMath::Lerp(MastTop,PostTop,K/8.)-FVector(0,0,4.5),{5,.6,7},K%3==0 ? Scarlet : K%3==1 ? Canvas : Gold,0.f,.8f);
        for (int K=0;K<15;++K)
            Stud[B][K]=Round(Root,{S*MastX,MastY,EdgeZ(K+1)},K%5==4 ? FVector(6.6,3.,6.6) : FVector(4.4,2.4,4.4),Slate,0.f,.3f);
        // The hoist runs from the handwheel up the mast, along the stay to the ridge pole and down to the half's inner corner.
        CoastBench::Rod(*this,Root,{S*(MastX-3.4),MastY+1.,44},{S*(MastX-3.4),MastY+1.,183},.5,Cord);
        CoastBench::Rod(*this,Root,{S*(MastX-3.4),MastY+1.,183},{S*2.,RoofFront-2.,RidgeZ+2.},.5,Cord);
        Rope[B]=Disc(Root,FVector::ZeroVector,{1.2,1.2,100},Cord);
        // The handwheel on its stand beside the mast: one turn, five marks.
        Box(Root,{S*112.,24,17},{8,8,34},DarkTimber);
        Box(Root,{S*112.,24,1},{18,14,2},Slate,.3f,.5f);
        Wheel[B]=Scene(Root,{S*112.,17,40});
        auto* W=Wheel[B].Get();
        for (int K=0;K<12;++K)
        {
            const double A=2*PI*K/12,E=2*PI*(K+1)/12;
            CoastBench::Rod(*this,W,{12*FMath::Cos(A),0,12*FMath::Sin(A)},{12*FMath::Cos(E),0,12*FMath::Sin(E)},1.3,Steel);
        }
        for (int K=0;K<5;++K) CoastBench::Rod(*this,W,FVector::ZeroVector,{11.4*FMath::Cos(2*PI*K/5),0,11.4*FMath::Sin(2*PI*K/5)},.9,Steel);
        Round(W,FVector::ZeroVector,{6,6,6},Brass,.55f,.35f);
        CoastBench::Rod(*this,W,{0,0,12},{0,-7,12},1.5,Timber);
        // One half of the canopy, hinged along its eave beam. It is built level and one span long; Draw turns and stretches it.
        Roof[B]=Scene(Root,Eave(B));
        auto* R=Roof[B].Get();
        for (int K=0;K<8;++K)
            Box(R,{-S*Span*.5,RoofDeep*(K+.5)/8.-RoofDeep*.5,0},{Span,RoofDeep/8.,1.2},K%2 ? Canvas : Scarlet,0.f,.8f);
        Box(R,{-S*Span*.5,-RoofDeep*.5-.5,-3.4},{Span,1.,6.},Canvas,0.f,.8f);
        for (int K=0;K<9;K+=2) Box(R,{-S*Span*(K+.5)/9.,-RoofDeep*.5-.7,-3.4},{Span/9.,.6,6.},Scarlet,0.f,.8f);
        Box(R,{-S*(Span-1.2),0,.5},{2.4,RoofDeep+2.,2.6},DarkTimber);
    }
    // The ridge latch waits open at the front of the ridge pole, where mark fifteen is.
    RidgeLatch=Box(Root,{0,RoofFront-5.5,RidgeZ+1.},{22,3,5},Brass,.55f,.35f);

    // The portable paper screen rolls up out of its case: it travels rolled and stands only where it is set down.
    Prop[0]=Scene(Root,PropPlace(0,ESpot::Waiting));
    auto* Case=Prop[0].Get();
    Box(Case,{0,0,2.5},{42,6,5},DarkTimber);
    Box(Case,{0,-3.2,2.5},{30,.6,2},Brass,.5f,.4f);
    for (double S:{-1.,1.}) Box(Case,{S*17.,0,.6},{3,12,1.2},Slate,.3f,.5f);
    Sheet=Scene(Case,{0,0,5});
    auto* Page=Sheet.Get();
    Box(Page,{0,0,29},{40,.6,58},Paper,0.f,.85f);
    Box(Page,{0,0,58.8},{42,1.6,1.6},DarkTimber);
    // A painted sun over two waves; nothing on the sheet is turned, so it rolls down flat with the paper.
    Round(Page,{6,-.5,40},{16,.6,16},Gold);
    for (int K=0;K<2;++K) Box(Page,{0,-.45,10.+7.*K},{34.-8.*K,.4,2.4},Sea);
    // The sound tray: five brass cups on a felt-topped stand, each with a knock, a slap or a small horn.
    Prop[1]=Scene(Root,PropPlace(1,ESpot::Waiting));
    auto* Tray=Prop[1].Get();
    for (double S:{-1.,1.}) Box(Tray,{S*15.,0,9},{2,10,18},DarkTimber);
    Box(Tray,{0,0,19},{40,14,2.4},DarkTimber);
    Box(Tray,{0,0,20.5},{37,11,.8},Felt,0.f,.9f);
    for (int K=0;K<5;++K)
    {
        TrayCup[K]=Disc(Tray,{(2-K)*7.2,0,22},{6,6,2.4},Brass,.55f,.38f);
        Round(Tray,{(2-K)*7.2,0,24.6},{3.4,3.4,3.4},K%3==0 ? Ember : K%3==1 ? Sea : Gold,K%3==2 ? .5f : 0.f,.4f);
    }

    auto Glow=[&](FVector At,float Lumens,FColor Tint,float Radius)
    {
        auto* L=Part<UPointLightComponent>(*this,Root);L->SetRelativeLocation(At);
        L->IntensityUnits=ELightUnits::Lumens;L->SetIntensity(Lumens);L->SetAttenuationRadius(1000.f);
        L->SetLightColor(Tint);L->SetSourceRadius(Radius);L->SetCastShadows(false);
    };
    Glow({0,-160,300},230.f,FColor(255,236,206),70.f);
    Glow({-250,40,230},75.f,FColor(196,222,240),80.f);
    Glow({250,40,230},75.f,FColor(196,222,240),80.f);
    Glow({0,170,250},110.f,FColor(236,244,255),90.f);
}

void ACoastThirtyCanopy::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    for (int Id=0;Id<Thirty::Cells;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Unit));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,FVector::ZeroVector);
        };
        ThirtySkin[Id]=Body(Model(TEXT("Thirty"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        FifteenSkin[Id]=Body(Model(TEXT("Fifteen"),FString::Printf(TEXT("Cell%02d"),Thirty::IndexInGroup(Id)+1)));
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* F=Shape(*this,Root,Mesh,FVector::ZeroVector);
        F->SetRelativeScale3D(FVector(Unit));F->SetRelativeRotation(Facing);return F;
    };
    ThirtyFace=Face(Model(TEXT("Thirty"),TEXT("Features")));
    for (int G=0;G<2;++G) FifteenFace[G]=Face(Model(TEXT("Fifteen"),TEXT("Features")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Thirty's big top needs the prepared Thirty and Fifteen packages."));
}

void ACoastThirtyCanopy::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const int Next=int(P.Split)|(int(P.Hold[0])<<1)|(int(P.Hold[1])<<2)|(int(P.Joined)<<3);
    auto End=[&](int Id)
    {
        if (!P.Split) return (P.Joined ? StageMark : ThirtyHome)+LocalThirty(Id);
        const int G=Thirty::GroupForCell(Id,true);
        return (P.Hold[G] ? WheelSpot(G) : WaitSpot(G))+LocalFifteen(Thirty::IndexInGroup(Id));
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(P.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<Thirty::Cells;++Id) From[Id]=First ? End(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.85f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!P.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    // In the rehearsal Thirty bounces once on every beat.
    const double Bounce=RehearseClock>=0.f && RehearseClock<RehearseBeat*RehearseBeats ? 3.4*FMath::Abs(FMath::Sin(PI*RehearseClock/RehearseBeat)) : 0.;
    for (int Id=0;Id<Thirty::Cells;++Id)
    {
        const FVector To=End(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // In the open the cells fly apart; beneath the big top they keep low, under the eave beams. A Fifteen walks as one block.
        if (!From[Id].Equals(To,.5) && T<1.f) At.Z+=FMath::Sin(PI*U)*(!bTransition ? 18. : P.Joined ? 9.+.5*(Id%15) : 30.+2.*(Id%15));
        At.Z+=Bounce;
        Units[Id]->SetRelativeLocation(At);
        ThirtySkin[Id]->SetVisibility(bJoined);FifteenSkin[Id]->SetVisibility(!bJoined);
    }
    const bool Swapping=bTransition && T>.025f && T<.96f;
    ThirtyFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-LocalThirty(0));
    ThirtyFace->SetVisibility(bJoined && !Swapping);
    for (int G=0;G<2;++G)
    {
        FifteenFace[G]->SetRelativeLocation(Units[G*3]->GetRelativeLocation()-LocalFifteen(0));
        FifteenFace[G]->SetVisibility(!bJoined && !Swapping);
    }
}

void ACoastThirtyCanopy::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    PoseCast(Dt);
    if (MissClock>=0.f) {MissClock+=Dt;if (MissClock>=1.1f) MissClock=-1.f;}
    if (TryClock>=0.f) {TryClock+=Dt;if (TryClock>=TryLength) TryClock=-1.f;}
    // The rehearsal counts the marks again in fives: beats 0 to 2 up the left mast, beats 3 to 5 up the right.
    const int Beat=RehearseClock>=0.f ? int(RehearseClock/RehearseBeat) : -1;
    for (int B=0;B<2;++B)
    {
        // One turn of the wheel raises its half five marks.
        const float Goal=float(P.MarksUp(B));
        const float Was=Lift[B];
        Lift[B]=First ? Goal : FMath::FInterpConstantTo(Lift[B],Goal,Dt,7.5f);
        Spin[B]+=(Lift[B]-Was)*72.f;
        Wheel[B]->SetRelativeRotation(FQuat(FVector::YAxisVector,FMath::DegreesToRadians(Bank(B)*Spin[B])));
        // The half turns on its eave and stretches, so its inner edge climbs straight up the gap, level with the marks on its mast.
        const double Rise=EdgeZ(Lift[B])-EaveZ;
        Roof[B]->SetRelativeRotation(Swing(B,FMath::RadiansToDegrees(FMath::Atan2(Rise,Span))));
        Roof[B]->SetRelativeScale3D(FVector(FMath::Sqrt(Span*Span+Rise*Rise)/Span,1,1));
        const FVector Top(Bank(B)*2.,RoofFront-2.,RidgeZ+2.),Tip(Bank(B)*(GapX+1.),RoofFront-2.,EdgeZ(Lift[B])+1.);
        const FVector Line=Tip-Top;
        Rope[B]->SetRelativeLocationAndRotation((Top+Tip)*.5,FQuat::FindBetweenNormals(FVector::UpVector,Line.GetSafeNormal()));
        Rope[B]->SetRelativeScale3D({.012,.012,Line.Size()/100.});
        const int Shown=FMath::FloorToInt(Lift[B]+.05f);
        const bool Held=P.Split && P.Hold[B];
        for (int K=0;K<15;++K)
        {
            const bool Lit=K<Shown;
            const bool Counted=Beat>=0 && K<5*(FMath::Clamp(Beat-3*B,-1,2)+1);
            CoastDockFinish(Stud[B][K].Get(),FLinearColor(Lit ? Gold : Slate),.3f,Lit ? .3f : 0.f,
                !Lit ? (Held ? .12f : 0.f) : Beat<0 ? 1.5f : Counted ? 3.f : .1f);
        }
    }
    // The latch drops over both ridge beams when the roofline joins; a refused latch shakes red and stays open.
    const bool Shake=MissClock>=0.f;
    FVector LatchAt(0,RoofFront-5.5,P.Joined ? EdgeZ(15)+1.6 : RidgeZ+1.);
    if (Shake) LatchAt.X=2.6*FMath::Sin(MissClock*36.f)*(1.f-MissClock/1.1f);
    RidgeLatch->SetRelativeLocation(LatchAt);
    RidgeLatch->SetRelativeRotation(FRotator(P.Joined ? 0.f : 24.f,0.f,0.f));
    CoastDockFinish(RidgeLatch.Get(),FLinearColor(Shake ? Refuse : P.Joined ? Gold : Brass),.35f,.55f,Shake ? 2.4f : P.Joined ? 1.4f : 0.f);

    for (int K=0;K<2;++K)
    {
        const ESpot Now=K ? P.Tray : P.Screen;
        const FVector To=PropPlace(K,Now);
        if (PropSeen[K]!=int(Now))
        {
            PropFrom[K]=PropSeen[K]<0 ? To : Prop[K]->GetRelativeLocation();
            PropTime[K]=PropSeen[K]<0 ? 1.f : 0.f;PropSeen[K]=int(Now);
        }
        PropTime[K]=FMath::Min(1.f,PropTime[K]+Dt/1.1f);
        FVector At=To;
        if (PropTime[K]<1.f) At=Along(K,PropFrom[K],To,FMath::SmoothStep(0.f,1.f,PropTime[K]));
        else if (TryClock>=0.f && TryProp==K)
        {
            // A refused prop goes out, waits and comes back: to the foot of a taken spot along its lane, or to the centre spot,
            // where the paper screen slides in front of Thirty to show why not.
            const float Phase=TryClock/TryLength;
            const float Out=FMath::SmoothStep(0.f,.3f,Phase)-FMath::SmoothStep(.7f,1.f,Phase);
            const FVector Asked=PropPlace(K,TrySpot);
            if (TrySpot!=ESpot::Centre) At=FMath::Lerp(To,FVector(Asked.X,To.Y,To.Z),double(Out));
            else if (Thirty::Placed(Now)) At=FMath::Lerp(To,Asked,.92*Out);
            else At=Along(K,To,Asked,Out);
        }
        Prop[K]->SetRelativeLocation(At);
    }
    // The paper stands up only where the screen is set down. A waiting screen that tries the centre stands up there for a
    // moment, hides Thirty from the inlet, and rolls down again.
    bool Up=Thirty::Placed(P.Screen) && PropTime[0]>=1.f;
    if (!Up && TryClock>=0.f && TryProp==0 && TrySpot==ESpot::Centre) Up=TryClock>TryLength*.3f && TryClock<TryLength*.66f;
    Unroll=First ? (Up ? 1.f : 0.f) : FMath::FInterpConstantTo(Unroll,Up ? 1.f : 0.f,Dt,5.f);
    Sheet->SetRelativeScale3D(FVector(1,1,FMath::Lerp(.05f,1.f,Unroll)));
    for (int S=0;S<3;++S)
    {
        // A free side spot glows softly once the props may be set down; the spot of a refused try glows red.
        const ESpot Here=ESpot(S+1);
        const bool Refusing=TryClock>=0.f && TrySpot==Here;
        const bool Free=!P.Split && P.Rehearsed && Here!=ESpot::Centre && P.Screen!=Here && P.Tray!=Here;
        CoastDockFinish(SpotDisc[S].Get(),FLinearColor(Refusing ? Refuse : Here==ESpot::Centre ? Pale : Brass),.4f,
            Here==ESpot::Centre ? 0.f : .5f,Refusing ? 2.4f : Free ? .6f : 0.f);
    }
    // Each beat of the rehearsal sounds the tray's five cups at once.
    const float Ring=Beat>=0 && Beat<RehearseBeats ? FMath::Exp(-7.f*FMath::Fmod(RehearseClock,RehearseBeat)) : 0.f;
    for (const auto& Cup:TrayCup) CoastDockFinish(Cup.Get(),FLinearColor(Brass),.38f,.55f,2.6f*Ring);
}

void ACoastThirtyCanopy::Sound(Action A,bool Milestone)
{
    const auto& P=Puzzle;
    const bool Refused=P.Refused()!=ERefusal::None;
    FCoastBenchSynth Synth(A==Action::Rehearse ? 4.2f : 2.4f);
    switch (A)
    {
    case Action::Regroup: Synth.Clasp(0.f,330.f); break;
    case Action::LeftWheel: case Action::RightWheel: Synth.Clasp(0.f,262.f); break;
    case Action::RaiseLeft: case Action::LowerLeft: case Action::RaiseRight: case Action::LowerRight:
    {
        // Five marks click over the pawl; a half that reaches mark fifteen knocks softly against the ridge pole.
        for (int K=0;K<5;++K) Synth.Tick(K*.13f,.8f);
        const int Side=A==Action::RaiseLeft || A==Action::LowerLeft ? 0 : 1;
        if ((A==Action::RaiseLeft || A==Action::RaiseRight) && P.Half[Side]==Thirty::Turns) Synth.Clasp(.68f,147.f);
        break;
    }
    case Action::Latch:
        if (Refused) {Synth.Clasp(0.f,123.f);Synth.Clasp(.2f,104.f);}
        else {Synth.Tick(0.f);Synth.Clasp(.06f,196.f);Synth.Clasp(.24f,262.f);}
        break;
    case Action::Rehearse:
        // Knock, slap and horn from the sound tray: five, ten, fifteen, and again for the other half.
        for (int K=0;K<RehearseBeats;++K)
            Synth.Note(K*RehearseBeat,K%3==0 ? FCoastNinePuzzle::ESound::Knock : K%3==1 ? FCoastNinePuzzle::ESound::Slap : FCoastNinePuzzle::ESound::Reply);
        Synth.Chime(RehearseBeat*RehearseBeats);
        break;
    case Action::ScreenLeft: case Action::ScreenCentre: case Action::ScreenRight:
    case Action::TrayLeft: case Action::TrayCentre: case Action::TrayRight:
        // A prop that is set down slides and settles; a refused one gets two low knocks when it reaches the spot.
        if (Refused) {Synth.Clasp(.56f,123.f);Synth.Clasp(.76f,104.f);}
        else {Synth.Clasp(0.f,220.f);Synth.Clasp(1.05f,165.f);}
        break;
    default: return;
    }
    if (Milestone) Synth.Chime(A==Action::Latch ? .5f : 1.f);
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
