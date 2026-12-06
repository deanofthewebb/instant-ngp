#include "CoastFortyFiveForest.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "CoastPhraseTray.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace CoastBench;
using FortyFive=FCoastFortyFivePuzzle;
using Action=FCoastFortyFivePuzzle::EAction;

namespace
{
// This mission's units stand at seven tenths of the crew's toy scale, as at Thirty-Six's pavilion,
// so that Forty-Five, five cells wide and nine tall, fits the frame.
constexpr double Small=Scale*.7;
// The terrace's height; one square of the map (a window is two squares wide); the map table's slope
// in degrees. All in toy-scale centimetres.
constexpr double DeckTop=42., Pace=13., Slope=38.;
const FColor Lawn(104,150,84),Gravel(216,204,172),Paving(198,190,170),Kerb(232,222,198),Timber(184,134,90),DarkTimber(122,84,56),
    Brass(188,143,80),Gold(232,182,74),Slate(54,63,72),Teal(34,94,89),Cream(240,232,212),Hedge(58,104,66),LeafGreen(96,150,82),
    Paper(238,230,206),PaperShade(202,190,160),PaperGreen(150,196,150),Felt(46,84,74),TrailRed(196,58,52),Water(72,150,206),
    Rock(150,150,146),Sky(196,222,236),Coat(236,150,62),MoonGlow(250,238,196),LampRed(206,62,54),LampGreen(96,190,110),
    LampGold(248,206,110);

// Cells count along the rows from the bottom; column 0 stands on the left (+X, screen left). Forty-Five
// is five columns wide, Thirty-Six six and Nine three.
FVector LocalWhole(int Id) { return FVector((2.-Id%5)*80.*Small,0,(76.+80.*(Id/5))*Small); }
FVector LocalBig(int K) { return FVector((2.5-K%6)*80.*Small,0,(76.+80.*(K/6))*Small); }
FVector LocalLittle(int K) { return FVector((1-K%3)*80.*Small,0,(76.+80.*(K/3))*Small); }
// Forty-Five stands in the middle of the terrace, far enough back that the map table's top edge does
// not cover its feet. Apart, Thirty-Six (group 0) keeps to the left and Nine (group 1) to the right:
// each waits beside the middle, or stands at its own station.
const FVector WholeSpot(0,136,DeckTop);
FVector WaitSpot(int G) { return G ? FVector(-62,136,DeckTop) : FVector(58,136,DeckTop); }
FVector StationSpot(int G) { return G ? FVector(-128,112,DeckTop+1.) : FVector(112,112,DeckTop+1.); }
// The map table leans toward the camera. In its own frame +X is screen left, +Y runs up the slope
// (north on the map) and +Z is the normal toward the camera; the map's middle is the origin.
const FVector TableAt(0,-64.7,44.9);
// A window's middle on the table: column 0 in the west (the left), row 0 nearest the camera.
FVector WindowSpot(double X,double Y,double Up) { return FVector((1.-X)*2.*Pace,(Y-1.)*2.*Pace,Up); }
// A place on the route: the garden gate, one of the five trail windows, or the Moon Deck gate.
FVector RouteSpot(int K,double Up) { return WindowSpot(FortyFive::Route[K].X,FortyFive::Route[K].Y,Up); }
}

void ACoastFortyFiveForest::Build()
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
    // The garden lawn, a gravel apron under the map table, and the paved terrace one step up.
    Box(Root,{0,40,-2},{1100,640,4},Lawn,0.f,.9f);
    Box(Root,{0,-68,.3},{180,124,.6},Gravel,0.f,.85f);
    Box(Root,{0,152,DeckTop*.5},{470,170,DeckTop},Paving,0.f,.75f);
    Box(Root,{0,68,DeckTop+.2},{470,3,.6},Kerb);
    for (double Y=96.;Y<236.;Y+=28.) Box(Root,{0,Y,DeckTop+.05},{470,.8,.3},Kerb);
    Box(Root,{0,56,DeckTop*.25},{470,24,DeckTop*.5},Paving,0.f,.75f);

    // The map table leans toward the camera so that the whole map can be read.
    auto* Table=Scene(Root,TableAt);
    Table->SetRelativeRotation(FQuat(FVector::XAxisVector,FMath::DegreesToRadians(Slope)));
    Box(Table,{0,0,-1.5},{112,120,3},DarkTimber,0.f,.5f);
    Box(Table,{0,0,.1},{106,114,.3},Felt,0.f,.9f);
    for (double X:{-46.,46.}) Box(Root,{X,-24,36},{6,6,72},DarkTimber);
    Box(Root,{0,-106,4},{112,6,8},DarkTimber);
    // On the table's own margin: the garden gate where the trail starts, and the Moon Deck gate where it ends.
    const FVector GardenPad=RouteSpot(0,.6),DeckPad=RouteSpot(FortyFive::Last,.6);
    CoastBench::Solid(*this,Table,Tube,GardenPad,{14,14,1.2},LeafGreen,0.f,.7f);
    for (double E:{-8.,8.}) Box(Table,GardenPad+FVector(E,7.5,2.4),{1.6,1.6,6},DarkTimber);
    CoastBench::Solid(*this,Table,Tube,DeckPad,{14,14,1.2},MoonGlow,0.f,.5f);
    for (double E:{-8.,8.}) Box(Table,DeckPad+FVector(E,-7.5,2.4),{1.6,1.6,6},Gold,.3f,.35f);

    // The trail map lying flat: thirty-six squares, six by six, with a brass clamp along two sides.
    FlatMap=Scene(Table,FVector::ZeroVector);
    auto* Sheet=FlatMap.Get();
    Box(Sheet,{0,0,.6},{78,78,.8},Paper,0.f,.8f);
    for (int K=1;K<6;++K)
    {
        Box(Sheet,{(K-3)*Pace,0,1.05},{.4,78,.12},PaperShade);
        Box(Sheet,{0,(K-3)*Pace,1.05},{78,.4,.12},PaperShade);
    }
    for (double S:{-1.,1.}) Box(Sheet,{S*41.6,0,1.6},{3,80,1.6},Brass,.55f,.35f);
    // The marked trail: four red dashes for each step of the route, two in each of the windows it joins.
    for (int K=0;K<FortyFive::Last;++K)
    {
        const FVector Here=RouteSpot(K,1.15),There=RouteSpot(K+1,1.15);
        const bool Across=FMath::Abs(Here.X-There.X)>1.;
        for (int D=0;D<4;++D)
            Dash[K][D]=Box(Sheet,FMath::Lerp(Here,There,.125+.25*D),Across ? FVector(4.5,1.6,.3) : FVector(1.6,4.5,.3),TrailRed,0.f,.5f);
    }
    // The four windows the trail does not cross show rocks, paper trees or a pond instead.
    auto Mark=[&](int X,int Y,double East,double North,FVector Size,FColor Color)
    {
        CoastBench::Solid(*this,Sheet,Tube,WindowSpot(X,Y,1.+Size.Z*.5)+FVector(-East,North,0),Size,Color,0.f,.85f);
    };
    Mark(2,0,-4,3,{9,7,1.2},Rock);Mark(2,0,5,-2,{7,6,1.},Rock);Mark(2,0,0,-6,{5,4,.8},Rock);
    Mark(0,1,-5,4,{9,9,.6},LeafGreen);Mark(0,1,5,2,{8,8,.6},LeafGreen);Mark(0,1,0,-5,{10,10,.6},LeafGreen);
    Mark(0,2,0,0,{18,12,.4},Water);Mark(0,2,5,-2,{6,3,.5},Cream);
    Mark(1,2,-5,-3,{10,10,.6},LeafGreen);Mark(1,2,5,4,{8,8,.6},LeafGreen);Mark(1,2,5,-5,{3,3,.8},Coat);
    // The window frame: nine windows, three rows of three, each over four squares of the map.
    for (int K=0;K<4;++K)
    {
        Box(Sheet,{(2*K-3)*Pace,0,1.5},{1.6,79.6,2},DarkTimber);
        Box(Sheet,{0,(2*K-3)*Pace,1.5},{79.6,1.6,2},DarkTimber);
    }
    // The shutters hang on the table itself: each is shown or hidden on its own, apart from the map under it.
    for (int W=0;W<9;++W) Shutter[W]=Box(Table,WindowSpot(W%3,W/3,2.9),{24.4,24.4,.8},W%2 ? PaperGreen : Cream,0.f,.75f);
    // The same map folded shut: three folds each way make a tied packet of nine panels.
    FoldedMap=Scene(Table,FVector::ZeroVector);
    auto* Packet=FoldedMap.Get();
    Box(Packet,{0,0,2.2},{27,27,3.6},Paper,0.f,.8f);
    Box(Packet,{1.2,-.8,4.4},{26,26,.8},PaperShade,0.f,.8f)->SetRelativeRotation(FRotator(0,5,0));
    Box(Packet,{0,0,5.},{28.5,3,.5},TrailRed,0.f,.6f);
    Box(Packet,{0,0,5.05},{3,28.5,.5},TrailRed,0.f,.6f);
    // The walker: a small paper visitor with a lantern, who follows the trail a window at a time.
    Stroller=Scene(Table,RouteSpot(0,1.2));
    auto* W=Stroller.Get();
    CoastBench::Solid(*this,W,Tube,{0,0,.4},{10,10,.8},Slate);
    CoastBench::Solid(*this,W,Peak,{0,0,7.3},{8.5,8.5,13},Coat,.1f,.45f);
    CoastBench::Solid(*this,W,Ball,{0,0,15.5},{6,6,6},Cream);
    CoastBench::Solid(*this,W,Ball,{0,-4.2,8.5},{2.8,2.8,2.8},Gold,.3f,.3f);

    for (int G=0;G<2;++G)
    {
        // Each station is a mat with a lamp on a short post, and a cable out to the map table:
        // Thirty-Six's long map press on the left, Nine's place at the window cord on the right.
        const FVector Spot=StationSpot(G);
        const double S=G ? -1. : 1.,Width=G ? 56. : 102.,PostX=Spot.X+S*(Width*.5+10.);
        Box(Root,{Spot.X,Spot.Y,DeckTop+.3},{Width+6,50,.6},Slate,.2f,.5f);
        Box(Root,{Spot.X,Spot.Y,DeckTop+.7},{Width,44,.6},G ? Coat : Teal,.1f,.45f);
        CoastBench::Solid(*this,Root,Tube,{PostX,96,DeckTop+8},{3,3,16},Slate,.5f,.4f);
        StationLamp[G]=CoastBench::Solid(*this,Root,Ball,{PostX,96,DeckTop+19},{9,9,9},LampRed,0.f,.3f);
        CoastBench::Rod(*this,Root,{Spot.X,88,DeckTop+.6},{Spot.X,68,DeckTop+.6},.7,Brass);
        CoastBench::Rod(*this,Root,{Spot.X,68,DeckTop+.6},TableAt+FVector(S*57,0,1),.7,Brass);
    }
    // Nine's window cord hangs from a post on the middle side of its mat, with a brass handle just above Nine's head.
    Box(Root,{-96,118,DeckTop+45},{4,4,90},DarkTimber);
    Box(Root,{-104,118,DeckTop+88},{20,4,4},DarkTimber);
    CoastBench::Rod(*this,Root,{-110,118,DeckTop+88},{-110,118,DeckTop+60},.6,Cream);
    CoastBench::Solid(*this,Root,Ball,{-110,118,DeckTop+58},{6,6,6},Brass,.55f,.35f);

    // Behind the terrace: the paper forest, the hedge and the sky.
    Box(Root,{0,268,175},{1100,8,350},Sky,0.f,.95f);
    Box(Root,{0,260,60},{1100,6,120},Hedge,0.f,.9f);
    for (double X=-520.;X<520.;X+=64.) CoastBench::Solid(*this,Root,Ball,{X+32,256,118+12*FMath::Sin(X*.045)},{78,22,60},LeafGreen,0.f,.9f);
    auto PaperTree=[&](FVector At,double High,FColor Fold)
    {
        CoastBench::Solid(*this,Root,Tube,At+FVector(0,0,High*.1),{High*.09,High*.09,High*.2},DarkTimber);
        CoastBench::Solid(*this,Root,Peak,At+FVector(0,0,High*.42),{High*.56,High*.56,High*.52},Fold,0.f,.85f);
        CoastBench::Solid(*this,Root,Peak,At+FVector(0,0,High*.66),{High*.44,High*.44,High*.44},Paper,0.f,.85f);
        CoastBench::Solid(*this,Root,Peak,At+FVector(0,0,High*.86),{High*.3,High*.3,High*.32},Fold,0.f,.85f);
    };
    PaperTree({212,224,DeckTop},190.,PaperGreen);PaperTree({150,238,DeckTop},150.,LeafGreen);
    PaperTree({72,240,DeckTop},120.,PaperGreen);PaperTree({-58,240,DeckTop},135.,LeafGreen);
    PaperTree({-118,238,DeckTop},112.,PaperGreen);PaperTree({-284,230,DeckTop},150.,LeafGreen);
    // The footpath gate to Moon Deck, shut until the walked route has been compared with the map.
    for (double X:{-238.,-190.}) Box(Root,{X,248,DeckTop+36},{5,5,72},DarkTimber);
    Box(Root,{-214,248,DeckTop+74},{58,5,5},DarkTimber);
    for (int G=0;G<2;++G)
    {
        // Leaf 0 hangs on the post nearer the middle and leaf 1 on the outer post; each reaches the gate's middle.
        const double S=G ? 1. : -1.;
        GateLeaf[G]=Scene(Root,{G ? -235.5 : -192.5,246,DeckTop+31});
        Box(GateLeaf[G].Get(),{S*10.8,0,0},{21,2,58},Timber,0.f,.6f);
        for (double E:{4.,10.8,17.6}) Box(GateLeaf[G].Get(),{S*E,-1.2,0},{1.4,.8,58},DarkTimber);
    }
    Footpath=Scene(Root,{-214,252,DeckTop});
    auto* Path=Footpath.Get();
    CoastDockFinish(Box(Path,{0,0,31},{43,2,62},MoonGlow,0.f,.5f),FLinearColor(MoonGlow),.5f,0.f,1.6f);
    CoastDockFinish(CoastBench::Solid(*this,Path,Ball,{8,-1.4,44},{16,2,16},Gold,0.f,.4f),FLinearColor(Gold),.4f,0.f,2.4f);
    CoastDockFinish(Box(Path,{0,-1.4,10},{14,1,20},Gravel,0.f,.6f),FLinearColor(Gravel),.6f,0.f,.8f);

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

void ACoastFortyFiveForest::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    for (int Id=0;Id<45;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Small));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,FVector::ZeroVector);
        };
        // Apart, a cell wears the skin of its place in Thirty-Six or in Nine.
        const int G=FortyFive::GroupForCell(Id,true),K=FortyFive::IndexInGroup(Id);
        WholeSkin[Id]=Body(Model(TEXT("FortyFive"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        PartSkin[Id]=Body(Model(G ? TEXT("Nine") : TEXT("ThirtySix"),FString::Printf(TEXT("Cell%02d"),K+1)));
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* F=Shape(*this,Root,Mesh,FVector::ZeroVector);
        F->SetRelativeScale3D(FVector(Small));F->SetRelativeRotation(Facing);return F;
    };
    WholeFace=Face(Model(TEXT("FortyFive"),TEXT("Features")));
    BigFace=Face(Model(TEXT("ThirtySix"),TEXT("Features")));
    LittleFace=Face(Model(TEXT("Nine"),TEXT("Features")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Forty-Five's forest needs the prepared FortyFive, ThirtySix and Nine packages."));
}

void ACoastFortyFiveForest::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const int Next=int(P.Split)|(int(P.Hold[0])<<1)|(int(P.Hold[1])<<2);
    auto End=[&](int Id)
    {
        if (!P.Split) return WholeSpot+LocalWhole(Id);
        const int G=FortyFive::GroupForCell(Id,true),K=FortyFive::IndexInGroup(Id);
        return (P.Hold[G] ? StationSpot(G) : WaitSpot(G))+(G ? LocalLittle(K) : LocalBig(K));
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(P.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<45;++Id) From[Id]=First ? End(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.85f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!P.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for (int Id=0;Id<45;++Id)
    {
        const FVector To=End(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // Splitting, four columns of nine regroup six by six and the fifth column three by three;
        // afterwards Thirty-Six and Nine each move as one block.
        if (!From[Id].Equals(To,.5) && T<1.f) At.Z+=FMath::Sin(PI*U)*(bTransition ? 16.+1.2*(Id%9) : 12.);
        Units[Id]->SetRelativeLocation(At);
        WholeSkin[Id]->SetVisibility(bJoined);PartSkin[Id]->SetVisibility(!bJoined);
    }
    const bool Swapping=bTransition && T>.025f && T<.96f;
    WholeFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-LocalWhole(0));
    WholeFace->SetVisibility(bJoined && !Swapping);
    // Thirty-Six's first cell is Forty-Five's first, and Nine's first is the bottom cell of the fifth column.
    BigFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-LocalBig(0));
    BigFace->SetVisibility(!bJoined && !Swapping);
    LittleFace->SetRelativeLocation(Units[4]->GetRelativeLocation()-LocalLittle(0));
    LittleFace->SetVisibility(!bJoined && !Swapping);
}

void ACoastFortyFiveForest::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    PoseCast(Dt);
    // The map lies open while Thirty-Six holds it, and in Forty-Five's hands once the route is compared.
    const bool Unfolded=P.MapOpen();
    FlatMap->SetVisibility(Unfolded,true);FoldedMap->SetVisibility(!Unfolded,true);
    for (int W=0;W<9;++W)
    {
        // An opened window's shutter rolls back toward its far edge, the three of a row one after another.
        const float Rolled=W/3<P.Opened ? 1.f : 0.f;
        Lid[W]=First ? Rolled : FMath::FInterpConstantTo(Lid[W],Rolled,Dt,2.8f-.5f*(W%3));
        Shutter[W]->SetRelativeLocation(WindowSpot(W%3,W/3,2.9)+FVector(0,12.2*Lid[W],0));
        Shutter[W]->SetRelativeScale3D(FVector(.244,.244*FMath::Max(.02f,1.f-Lid[W]),.008));
        Shutter[W]->SetVisibility(Unfolded && Lid[W]<.98f);
    }
    // The dashes of every step the walker has taken turn to gold.
    for (int K=0;K<FortyFive::Last;++K)
        for (int D=0;D<4;++D)
            CoastDockFinish(Dash[K][D].Get(),FLinearColor(K<P.Step ? Gold : TrailRed),.5f,0.f,K<P.Step ? 1.3f : 0.f);
    // The footpath gate swings open toward the garden once the route has been compared.
    const float Ajar=P.Compared ? 1.f : 0.f;
    Swing=First ? Ajar : FMath::FInterpConstantTo(Swing,Ajar,Dt,1.f);
    Footpath->SetVisibility(P.Compared,true);
    for (int G=0;G<2;++G)
    {
        const bool Held=P.Split && P.Hold[G];
        const FColor Lamp=P.Compared ? LampGold : Held ? LampGreen : LampRed;
        CoastDockFinish(StationLamp[G].Get(),FLinearColor(Lamp),.3f,0.f,(P.Compared || Held) ? 1.9f : .7f);
        GateLeaf[G]->SetRelativeRotation(FRotator(0,(G ? -85.f : 85.f)*Swing,0));
    }
    // The walker glides to its place on the route, hopping the frame between two windows, and leans
    // toward a step that is not taken. Off the gates it is only there while the map lies open.
    const FVector Place=RouteSpot(P.Step,1.2);
    WalkerAt=First ? Place : FMath::VInterpConstantTo(WalkerAt,Place,Dt,95.f);
    if (Nudge<1.f) Nudge=FMath::Min(1.f,Nudge+Dt/.45f);
    const double Left=FVector::Dist2D(WalkerAt,Place);
    Stroller->SetRelativeLocation(WalkerAt+NudgeWay*(7.*FMath::Sin(PI*Nudge))+FVector(0,0,4.*FMath::Sin(PI*FMath::Clamp(Left/26.,0.,1.))));
    Stroller->SetVisibility(Unfolded || P.Step==0 || P.Through(),true);
}

void ACoastFortyFiveForest::Sound(Action A,bool Milestone)
{
    const auto& P=Puzzle;
    FCoastBenchSynth Synth(2.4f);
    switch (A)
    {
    case Action::Regroup:
        Synth.Clasp(0.f,330.f);
        // Whole again with the route walked: the gate's latch lifts and the garden chimes.
        if (Milestone) {Synth.Tick(.35f);Synth.Tick(.5f);Synth.Chime(.7f);}
        break;
    case Action::HoldMap:
        // Thirty-Six settles on the press, and the map flaps open or folds shut.
        Synth.Clasp(0.f,262.f);
        for (int K=0;K<3;++K) Synth.Tick(.22f+K*.09f,.45f);
        break;
    case Action::ToWindows: Synth.Clasp(0.f,294.f); break;
    case Action::OpenRow:
        // Three shutters roll open, one after another.
        for (int K=0;K<3;++K) {Synth.Tick(K*.16f,.8f);Synth.Clasp(.05f+K*.16f,220.f+40.f*K);}
        break;
    case Action::North: case Action::East: case Action::South: case Action::West:
        // A footstep on paper, or a soft double knock for a step that is not taken.
        if (P.Missed()==FortyFive::EMiss::None) Synth.Clasp(0.f,P.Step%2 ? 196.f : 174.f);
        else {Synth.Clasp(0.f,98.f);Synth.Clasp(.14f,92.f);}
        break;
    default: return;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
