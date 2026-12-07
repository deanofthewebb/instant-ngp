#include "CoastThirtyFiveSignal.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "CoastPhraseTray.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace CoastBench;
using ThirtyFive=FCoastThirtyFivePuzzle;
using Action=FCoastThirtyFivePuzzle::EAction;
using ERefusal=FCoastThirtyFivePuzzle::ERefusal;

namespace
{
// Thirty-Five is seven cells wide, so this cast stands at three quarters of the map room's toy scale, as Thirty does
// at the big top: one cell is 16.2 cm.
constexpr double Unit=Scale*.75;
// The terrace in toy-scale centimetres: the strip at the water's edge and the spacing of its marks and runs, Thirty's
// key desk, Five's rack of reply lamps with its posts and ticks, the instrument cabinet with its three ports, and the
// far bank across the inlet.
constexpr double StripY=112., StripZ=121., StripLeft=155., MarkPitch=9., RunGap=10.;
constexpr double DeskY=-4., RackY=-16., RackX=-26., PostPitch=13., RungBase=12., RungStep=5.;
constexpr double CabinetX=-144., CabinetFront=38., SocketX=-124., PilotX=-133.5, PilotPitch=5.4;
constexpr double PortZ[3]={58.,38.,18.};
constexpr double FarY=242., Ridge=124.;
const FColor Terrace(208,202,186),Kerb(228,220,200),Sea(58,118,170),Foam(196,222,236),Sky(158,186,214),Headland(70,104,92),
    Rock(176,172,160),Timber(184,134,90),DarkTimber(122,84,56),Steel(86,92,98),Slate(54,63,72),Cream(240,232,212),Ink(30,34,44),
    Gold(232,182,74),Lantern(255,226,170),MoonPale(244,240,222),Blue(44,104,206),DeepBlue(30,66,150),Cyan(96,214,232),
    Cabinet(72,112,120),CableDark(60,56,52),Refuse(214,58,50),Dull(120,70,62);
// One colour for each run of the signal, shared by its marks on the strip, its key on the desk and its reply lamp.
const FColor RunTint[5]={FColor(96,160,226),FColor(240,170,92),FColor(120,190,112),FColor(232,116,106),FColor(170,140,214)};
// The reply lamps' notes climb with them.
const float LampPitch[5]={220.f,262.f,294.f,330.f,392.f};

// Cells count along the rows from the bottom; column 0 stands on the left (+X, screen left). Thirty-Five's six left
// columns are Thirty's and its right column is Five's.
FVector LocalWhole(int Id) { return FVector((3-Id%7)*80.*Unit,0,(76.+80.*(Id/7))*Unit); }
FVector LocalThirty(int K) { return FVector((2.5-K%6)*80.*Unit,0,(76.+80.*(K/6))*Unit); }
FVector LocalFive(int K) { return FVector(0,0,(78.+80.*K)*Unit); }
// Thirty-Five stands behind the strip keys. Apart, Thirty stays at the keys and Five steps to the reply lamps.
const FVector Home(80,20,0), ThirtySpot(80.+40.*Unit,20,0), FiveSpot(-8,RackY,0), ScannerSpot(-104,22,0);
// Where the beam leaves the scanner's viewer, from the scanner's feet.
const FVector ViewerTip(-14,-.4,38);
double MarkX(int I) { return StripLeft-MarkPitch*(I+.5)-RunGap*ThirtyFive::RunOfMark(I); }
FVector MarkAt(int I) { return FVector(MarkX(I),StripY-2.4,StripZ); }
double PostX(int L) { return RackX-PostPitch*L; }
// Reply lamp L owns the 2(L+1) rungs from L(L+1) on: 2 + 4 + 6 + 8 + 10 = 30.
int FirstRung(int L) { return L*(L+1); }
// A dark lamp rests at the foot of its post; a lit one sits above its top rung.
double LampHeight(double Risen) { return 8.+10.2*FMath::Min(Risen,1.)+5.*FMath::Max(Risen-1.,0.); }
FVector Socket(int Port) { return FVector(SocketX,CabinetFront-1.2,PortZ[Port]); }
}

void ACoastThirtyFiveSignal::Build()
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
    auto Lit=[&](USceneComponent* P,FVector At,FVector Size,FColor Color,float Glow)
    {
        auto* Piece=CoastBench::Solid(*this,P,Ball,At,Size,Color,0.f,.3f);
        CoastDockFinish(Piece,FLinearColor(Color),.3f,0.f,Glow);return Piece;
    };
    // The near bank's terrace ends at the water. The inlet lies beyond it, and the far bank rises behind.
    Box(Root,{0,-2,-5},{1200,236,10},Terrace,0.f,.85f);
    Box(Root,{0,114.5,1.2},{1200,5,2.4},Kerb);
    Box(Root,{0,178,-9},{1200,126,2},Sea,.1f,.2f);
    for (double X:{-340.,-170.,20.,210.,380.}) Box(Root,{X,150.+.03*X,-7.8},{72,2.4,.4},Foam);
    for (double X:{-260.,-60.,130.,320.}) Box(Root,{X,198.-.02*X,-7.8},{56,2.,.4},Foam);
    Box(Root,{0,249,170},{1200,6,340},Sky);
    Box(Root,{0,FarY+1.,Ridge*.5},{1200,6,Ridge},Headland,0.f,.9f);
    Box(Root,{0,FarY-3.,5},{1200,3,10},Kerb,0.f,.8f);
    Round(Root,{-232,246.4,216},{40,2,40},MoonPale,0.f,.9f);
    // The far bank: a beacon on the headland, and five lamps that climb from it to Moon Deck under the moon.
    Box(Root,{118,FarY,Ridge+15.},{10,8,30},Rock);
    Round(Root,{118,FarY-1.,Ridge+34.},{11,9,11},Slate,0.f,.4f);
    Beacon=Lit(Root,{118,FarY-3.,Ridge+34.},{13.5,6,13.5},Gold,3.f);
    for (int K=0;K<5;++K)
    {
        const double X=62.-52.*K,High=10.+6.*K;
        Box(Root,{X,FarY,Ridge+High*.5},{2.4,2.4,High},DarkTimber);
        Round(Root,{X,FarY-1.,Ridge+High+3.},{6,5,6},Slate,0.f,.4f);
        Trail[K]=Lit(Root,{X,FarY-2.6,Ridge+High+3.},{7.6,4,7.6},Lantern,2.4f);
    }
    Box(Root,{-206,FarY,Ridge+18.},{6,6,36},DarkTimber);
    Box(Root,{-206,FarY,Ridge+38.},{46,8,4},Timber,0.f,.6f);
    for (double X:{-228.,-206.,-184.}) Box(Root,{X,FarY-3.,Ridge+44.},{1.6,1.6,9},DarkTimber);
    Box(Root,{-206,FarY-3.,Ridge+48.5},{46,1.6,1.6},DarkTimber);
    Round(Root,{-206,FarY-1.,Ridge+56.},{7,6,7},Slate,0.f,.4f);
    DeckLamp=Lit(Root,{-206,FarY-2.8,Ridge+56.},{9,4.4,9},Lantern,2.4f);

    // The signal strip stands at the water's edge: thirty marks in five runs, each run on its own pale plate.
    Box(Root,{0,StripY+1.6,StripZ-9.5},{326,3,3},DarkTimber);
    for (double X:{-160.,-54.,54.,160.}) Box(Root,{X,StripY+1.6,(StripZ-8.)*.5},{4,4,StripZ-8.},DarkTimber);
    for (int R=0;R<ThirtyFive::Runs;++R)
    {
        const int Begin=ThirtyFive::FirstMark(R),Long=ThirtyFive::Length[R];
        Box(Root,{(MarkX(Begin)+MarkX(Begin+Long-1))*.5,StripY,StripZ},{MarkPitch*Long+3.,1.6,14},Cream,0.f,.8f);
    }
    for (int I=0;I<ThirtyFive::Marks;++I)
    {
        // A dark socket for every mark, and a cap in its run's colour that shows while the mark is lit.
        Round(Root,MarkAt(I)+FVector(0,.9,0),{6.4,2.4,6.4},Slate,0.f,.4f);
        Mark[I]=Lit(Root,MarkAt(I),{6.9,3.2,6.9},RunTint[ThirtyFive::RunOfMark(I)],1.7f);
    }
    // Thirty's strip keys: one key for each run, in the strip's order and as wide as its run is long.
    Box(Root,{ThirtySpot.X,DeskY,3.5},{104,16,7},Timber,0.f,.6f);
    double Edge=ThirtySpot.X+50.;
    for (int R=0;R<ThirtyFive::Runs;++R)
    {
        const double Wide=3.*ThirtyFive::Length[R];
        StripKey[R]=Box(Root,{Edge-Wide*.5,DeskY,8.1},{Wide-.4,12,2.2},RunTint[R],0.f,.5f);
        Edge-=Wide+2.5;
    }
    CoastBench::Rod(*this,Root,{ThirtySpot.X+52.,DeskY+4.,2.},{160,StripY-2.,2.},.8,CableDark);

    // Five's reply lamps: five posts in a row, each with ten ticks. A lamp climbs one tick for every mark of its run.
    Box(Root,{RackX-PostPitch*2.,RackY,1.2},{PostPitch*4.+14.,10,2.4},DarkTimber);
    for (int L=0;L<ThirtyFive::Runs;++L)
    {
        const double X=PostX(L);
        Box(Root,{X,RackY+1.2,36},{1.6,1.6,68},Steel,.4f,.4f);
        for (int J=0;J<10;++J) Box(Root,{X,RackY+.6,RungBase+RungStep*J},{4.4,.8,.8},Slate);
        for (int J=0;J<2*(L+1);++J)
            Rung[FirstRung(L)+J]=Lit(Root,{X,RackY-1.2,RungBase+RungStep*J},{6,3,3.8},RunTint[ThirtyFive::RunForLamp(L)],1.5f);
        Lamp[L]=Round(Root,{X,RackY,LampHeight(0.)},{8,8,8},Slate,0.f,.3f);
    }

    // The instrument cabinet: three ports, one above another, each with its own row of lamps: three, six and five.
    Box(Root,{CabinetX,CabinetFront+8.,37},{54,16,74},Cabinet,.1f,.5f);
    Box(Root,{CabinetX,CabinetFront+8.,75.5},{58,18,3},DarkTimber);
    int Next=0;
    for (int Port=0;Port<ThirtyFive::Ports;++Port)
    {
        Box(Root,{CabinetX,CabinetFront-.4,PortZ[Port]},{50,.8,14},Cream,0.f,.8f);
        Round(Root,Socket(Port)+FVector(0,.3,0),{9,2.2,9},Ink,.2f,.4f);
        // A red bar closes a port that the scanner has ruled out.
        Stopper[Port]=Box(Root,Socket(Port)+FVector(0,-1.2,0),{11.5,1.2,3},Refuse,0.f,.5f);
        for (int K=0;K<ThirtyFive::PortLamps[Port];++K)
            Pilot[Next++]=Round(Root,{PilotX-PilotPitch*K,CabinetFront-1.,PortZ[Port]},{4.6,2.6,4.6},Cream,0.f,.3f);
    }
    // The cable from the cabinet to the reply lamps wakes when the matching port is found.
    const FVector CableFrom(CabinetX+27.,CabinetFront+2.,2.4),CableTo(PostX(4)-7.,RackY,2.4);
    CoastBench::Rod(*this,Root,CableFrom,CableTo,.9,CableDark);
    CableLit=CoastBench::Rod(*this,Root,CableFrom+FVector(0,0,.5),CableTo+FVector(0,0,.5),1.,Gold);
    CoastDockFinish(CableLit.Get(),FLinearColor(Gold),.3f,0.f,1.6f);

    // The blue scanning numeral: a figure one with a foot, a flag and two eyes, and a cyan viewer on a round side
    // mount. It has no cells. The recorded trace shows on the viewer as five strokes, one for each run.
    Scanner=Part<USceneComponent>(*this,Root);
    Scanner->SetRelativeLocation(ScannerSpot);
    auto* One=Scanner.Get();
    Box(One,{0,0,2},{18,8,4},Blue,0.f,.4f);
    Box(One,{0,0,23},{8,6,38},Blue,0.f,.4f);
    Box(One,{4.6,0,39.5},{5.2,6,5},Blue,0.f,.4f);
    Box(One,{8.6,0,36.2},{4.4,6,5},Blue,0.f,.4f);
    for (double S:{-1.,1.})
    {
        Round(One,{S*2.,-3.1,33},{3.4,2,3.4},Cream,0.f,.3f);
        Round(One,{S*2.,-4.,33},{1.5,1,1.5},Ink,0.f,.3f);
    }
    Round(One,{-5.2,0,36},{3.4,5.6,5.6},DeepBlue,.3f,.4f);
    CoastDockFinish(Box(One,{-12.5,-1,36.5},{12,1.2,9.6},Cyan,0.f,.2f),FLinearColor(Cyan),.2f,0.f,.9f);
    for (int R=0;R<ThirtyFive::Runs;++R)
    {
        const double Tall=.5*ThirtyFive::Length[R];
        Box(One,{-8.5-2.*R,-1.8,32.6+Tall*.5},{1.2,.5,Tall},Cream);
    }
    Beam=CoastBench::Solid(*this,Root,Tube,FVector::ZeroVector,{1,1,100},Cyan);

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

void ACoastThirtyFiveSignal::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    auto* FiveCellMesh=Model(TEXT("Five"),TEXT("Study01_Cell"));
    for (int Id=0;Id<ThirtyFive::Cells;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Unit));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh,bool Centered)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,Mesh && Centered ? -Mesh->GetBoundingBox().GetCenter() : FVector::ZeroVector);
        };
        WholeSkin[Id]=Body(Model(TEXT("ThirtyFive"),FString::Printf(TEXT("Cell%02d"),Id+1)),false);
        // Apart, the left six columns wear Thirty's own cells and the right column wears Five's.
        if (ThirtyFive::GroupForCell(Id,true)==30)
            PartSkin[Id]=Body(Model(TEXT("Thirty"),FString::Printf(TEXT("Cell%02d"),ThirtyFive::IndexInGroup(Id)+1)),false);
        else PartSkin[Id]=Body(FiveCellMesh,true);
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* F=Shape(*this,Root,Mesh,FVector::ZeroVector);
        F->SetRelativeScale3D(FVector(Unit));F->SetRelativeRotation(Facing);return F;
    };
    WholeFace=Face(Model(TEXT("ThirtyFive"),TEXT("Features")));
    ThirtyFace=Face(Model(TEXT("Thirty"),TEXT("Features")));
    Standing[0]=Face(Model(TEXT("Five"),TEXT("Study01_StationaryFeatures")));
    Standing[1]=Face(Model(TEXT("Five"),TEXT("Study01_RaisedGlove")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Thirty-Five's signal terrace needs the prepared Thirty-Five, Thirty and Five packages."));
}

float ACoastThirtyFiveSignal::LampStart(int L)
{
    // Lamps 0 to L-1 have flashed 2 + 4 + ... = L(L+1) times before lamp L begins.
    return PlayLead+Flash*float(L*(L+1))+Rest*float(L);
}

int ACoastThirtyFiveSignal::Flashing(int& Count,int& Done) const
{
    Count=0;Done=0;
    if (PlayClock<0.f) return -1;
    for (int L=0;L<ThirtyFive::Runs;++L)
    {
        const float Since=PlayClock-LampStart(L);
        const int Long=2*(L+1);
        if (Since<0.f) return -1;
        if (Since<Flash*float(Long)) {Count=FMath::Min(Long,FMath::FloorToInt(Since/Flash)+1);return L;}
        Done=L+1;
    }
    return -1;
}

void ACoastThirtyFiveSignal::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const int Next=int(P.Split);
    int Count=0,Done=0;
    const int Playing=Flashing(Count,Done);
    // Thirty hops as it lights a run, and Five as her lamp climbs or comes back. Playing the reply, Thirty-Five bobs
    // with every pair of flashes.
    const float Climb=RunClock>=0.f && bRunKept ? RunClock-MarkTick*float(ThirtyFive::Length[RunShown])-.1f : ReachClock;
    const double Hop=HopClock>=0.f ? 5.*FMath::Sin(PI*FMath::Min(1.f,HopClock/.45f)) : 0.;
    const double Reach=Climb>=0.f ? 5.*FMath::Sin(PI*FMath::Min(1.f,Climb/.45f)) : 0.;
    const double Bob=Playing>=0 ? 2.4*FMath::Abs(FMath::Sin(PI*(PlayClock-LampStart(Playing))/(Flash*2.f))) : 0.;
    auto End=[&](int Id)
    {
        if (!P.Split) return Home+LocalWhole(Id)+FVector(0,0,Bob);
        const int K=ThirtyFive::IndexInGroup(Id);
        if (ThirtyFive::GroupForCell(Id,true)==5) return FiveSpot+LocalFive(K)+FVector(0,0,Reach);
        return ThirtySpot+LocalThirty(K)+FVector(0,0,Hop);
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(P.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<ThirtyFive::Cells;++Id) From[Id]=First ? End(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.8f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!P.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for (int Id=0;Id<ThirtyFive::Cells;++Id)
    {
        const FVector To=End(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // Thirty keeps its place at the keys. Five's five cells step over to the reply lamps one above another.
        if (!From[Id].Equals(To,.5) && T<1.f) At.Z+=FMath::Sin(PI*U)*(bTransition ? 12.+2.*(Id/7) : 14.);
        Units[Id]->SetRelativeLocation(At);
        WholeSkin[Id]->SetVisibility(bJoined);PartSkin[Id]->SetVisibility(!bJoined);
    }
    const bool Swapping=bTransition && T>.025f && T<.96f;
    WholeFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-LocalWhole(0));
    WholeFace->SetVisibility(bJoined && !Swapping);
    ThirtyFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-LocalThirty(0));
    ThirtyFace->SetVisibility(!bJoined && !Swapping);
    // Five stands on her lowest cell, the floor cell of the right column.
    for (auto& Piece:Standing)
    {
        Piece->SetRelativeLocation(Units[6]->GetRelativeLocation()-LocalFive(0));
        Piece->SetVisibility(!bJoined && !Swapping && T>.96f);
    }
}

void ACoastThirtyFiveSignal::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    if (HopClock>=0.f && (HopClock+=Dt)>.45f) HopClock=-1.f;
    if (ReachClock>=0.f && (ReachClock+=Dt)>.45f) ReachClock=-1.f;
    if (RunClock>=0.f && (RunClock+=Dt)>RunSpan) RunClock=-1.f;
    if (PortClock>=0.f && (PortClock+=Dt)>PortLength) PortClock=-1.f;
    PoseCast(Dt);
    int Count=0,Done=0;
    const int Playing=Flashing(Count,Done);
    const bool Replying=PlayClock>=0.f;
    // The run Thirty is lighting, how many of its marks are lit so far, and whether it has been lit to its end.
    const int Running=RunClock>=0.f ? RunShown : -1;
    const int Counted=Running>=0 ? FMath::Min(ThirtyFive::Length[Running],FMath::FloorToInt(RunClock/MarkTick)+1) : 0;
    const bool Told=Running>=0 && RunClock>=MarkTick*float(ThirtyFive::Length[Running])+.1f;
    // A run longer than one still waiting is turned down once it has been counted.
    const bool Longer=Told && !bRunKept && P.Found;
    for (int I=0;I<ThirtyFive::Marks;++I)
    {
        const int R=ThirtyFive::RunOfMark(I),Within=I-ThirtyFive::FirstMark(R),L=ThirtyFive::Rank(R);
        bool bLit=P.HasLamp(R);
        // The reply lights the strip again in its own order, run by run and mark by mark.
        if (Replying) bLit=PlayClock>=PlayLead && (L<Done || (L==Playing && Within<Count));
        // Thirty's light runs along the run. A run that gets no lamp goes dark again.
        else if (R==Running) bLit=Within<Counted && (bRunKept || RunClock<RunSpan-.12f);
        // A shorter run that still waits blinks while a longer one is turned down.
        else if (Longer && !bLit && ThirtyFive::Length[R]<ThirtyFive::Length[Running]) bLit=FMath::Fmod(RunClock,.3f)<.15f;
        Mark[I]->SetVisibility(bLit);
    }
    for (int R=0;R<ThirtyFive::Runs;++R)
    {
        // A key dips while Thirty holds it down.
        FVector At=StripKey[R]->GetRelativeLocation();
        At.Z=R==Running && RunClock<.5f ? 7.3 : 8.1;
        StripKey[R]->SetRelativeLocation(At);
    }
    for (int L=0;L<ThirtyFive::Runs;++L)
    {
        const bool bHas=L<P.Answered;
        const int Long=2*(L+1);
        // A lamp begins to climb when its run has been lit to the end: one tick for each mark.
        const bool Waiting=bHas && Running>=0 && bRunKept && L==P.Answered-1 && !Told;
        const float Goal=bHas && !Waiting ? float(Long) : 0.f;
        Rise[L]=First ? Goal : FMath::FInterpConstantTo(Rise[L],Goal,Dt,16.f);
        // The lamp that was asked to answer too long a run shakes at the foot of its post.
        const bool Shaking=Longer && L==P.Answered;
        FVector At(PostX(L),RackY,LampHeight(Rise[L]));
        if (Shaking) At.X+=1.6*FMath::Sin(RunClock*40.f);
        Lamp[L]->SetRelativeLocation(At);
        const int Shown=FMath::FloorToInt(Rise[L]+.05f);
        for (int J=0;J<Long;++J)
            Rung[FirstRung(L)+J]->SetVisibility(Replying ? PlayClock>=PlayLead && (L<Done || (L==Playing && J<Count)) : J<Shown);
        const bool Flashes=L==Playing && FMath::Fmod(PlayClock-LampStart(L),Flash)<Flash*.6f;
        const bool Settled=bHas && Rise[L]>float(Long)-.1f;
        CoastDockFinish(Lamp[L].Get(),FLinearColor(Shaking ? Refuse : bHas ? RunTint[ThirtyFive::RunForLamp(L)] : P.Found ? Cream : Slate),.3f,0.f,
            Shaking ? 2.f : Flashes ? 4.f : Settled ? 1.5f : P.Found ? .2f : 0.f);
    }

    // The scanner counts a port's lamps through its viewer, one by one, and then gives its verdict.
    const int Looking=PortClock>=0.f ? PortShown : -1;
    const bool Judged=Looking>=0 && PortClock>=PortVerdict;
    int Index=0;
    for (int Port=0;Port<ThirtyFive::Ports;++Port)
    {
        const bool Counting=Port==Looking && !Judged;
        const bool Matched=P.Found && Port==ThirtyFive::MatchingPort() && !Counting, Barred=P.Ruled[Port] && !Counting;
        Stopper[Port]->SetVisibility(Barred);
        const int Seen=Counting ? FMath::Clamp(FMath::FloorToInt((PortClock-.2f)/.09f)+1,0,ThirtyFive::PortLamps[Port]) : 0;
        const bool Flick=Barred && Port==Looking && FMath::Fmod(PortClock,.22f)<.11f;
        for (int K=0;K<ThirtyFive::PortLamps[Port];++K,++Index)
        {
            const bool Tallied=Counting && K<Seen;
            CoastDockFinish(Pilot[Index].Get(),FLinearColor(Matched ? Gold : Flick ? Refuse : Barred ? Dull : Tallied ? Cyan : Cream),.3f,0.f,
                Matched ? 1.8f : Flick ? 2.2f : Barred ? 0.f : Tallied ? 2.f : .25f);
        }
    }
    CableLit->SetVisibility(P.Found && (Looking<0 || Judged));
    // The scanner hops to look, and shakes its head at a port that does not match.
    FVector Stand=ScannerSpot;
    const bool Wrong=Judged && P.Ruled[Looking];
    if (Looking>=0) Stand.Z+=3.*FMath::Sin(PI*FMath::Min(1.f,PortClock/.4f));
    if (Wrong) Stand.X+=1.4*FMath::Sin(PortClock*30.f)*(PortLength-PortClock)/(PortLength-PortVerdict);
    Scanner->SetRelativeLocation(Stand);
    // The viewer's beam rests on the port being looked at, and stays on the matching port once it is found.
    const int Aim=Looking>=0 ? Looking : P.Found ? ThirtyFive::MatchingPort() : -1;
    Beam->SetVisibility(Aim>=0);
    if (Aim>=0)
    {
        const FVector Eye=Stand+ViewerTip,Line=Socket(Aim)-Eye;
        Beam->SetRelativeLocationAndRotation(Eye+Line*.5,FQuat::FindBetweenNormals(FVector::UpVector,Line.GetSafeNormal()));
        Beam->SetRelativeScale3D({.008,.008,Line.Size()/100.});
        CoastDockFinish(Beam.Get(),FLinearColor(Wrong ? Refuse : Looking<0 ? Gold : Cyan),.3f,0.f,Looking<0 ? .9f : 2.4f);
    }

    // The far beacon answers when the fifth lamp has finished: two long blinks with its horn. Then its lamps light the
    // way to Moon Deck, one after another, and stay lit.
    const float Far=Replying ? PlayClock-FarLead : PlayLength;
    Beacon->SetVisibility(P.Played && Far>=0.f && (Far>=1.f || FMath::Fmod(Far,.5f)<.38f));
    for (int K=0;K<5;++K) Trail[K]->SetVisibility(P.Played && Far>=1.1f+.18f*float(K));
    DeckLamp->SetVisibility(P.Played && Far>=2.f);
}

void ACoastThirtyFiveSignal::Sound(Action A,bool Milestone)
{
    const bool Refused=Puzzle.Refused()!=ERefusal::None;
    FCoastBenchSynth Synth(A==Action::Play ? PlayLength+.8f : 3.4f);
    if (A==Action::Regroup) Synth.Clasp(0.f,330.f);
    else if (ThirtyFive::IsPort(A))
    {
        // One tick for each lamp the scanner counts, then its verdict.
        for (int K=0;K<ThirtyFive::PortLamps[ThirtyFive::PortFor(A)];++K) Synth.Tick(.2f+.09f*float(K),.6f);
        if (Refused) {Synth.Clasp(PortVerdict,123.f);Synth.Clasp(PortVerdict+.2f,104.f);}
        else {Synth.Clasp(PortVerdict,196.f);Synth.Clasp(PortVerdict+.18f,262.f);}
        if (Milestone) Synth.Chime(PortVerdict+.4f);
    }
    else if (ThirtyFive::IsRun(A))
    {
        // One tick for each mark Thirty lights. Then the lamp climbs as many ticks and settles on its own note,
        // or two low knocks turn the run down.
        const int Run=ThirtyFive::RunFor(A),Long=ThirtyFive::Length[Run];
        for (int K=0;K<Long;++K) Synth.Tick(MarkTick*float(K),.7f);
        const float After=MarkTick*float(Long)+.12f;
        if (Refused) {Synth.Clasp(After,123.f);Synth.Clasp(After+.2f,104.f);}
        else
        {
            for (int K=0;K<Long;++K) Synth.Tick(After+.0625f*float(K),.35f);
            Synth.Clasp(After+.0625f*float(Long),LampPitch[ThirtyFive::Rank(Run)]);
        }
        if (Milestone) Synth.Chime(After+.0625f*float(Long)+.25f);
    }
    else if (A==Action::TakeBack) {Synth.Tick(0.f,.5f);Synth.Clasp(.08f,165.f);}
    else if (A==Action::Play)
    {
        // Every lamp flashes once for each mark of its run, on its own note: 2, 4, 6, 8 and 10.
        for (int L=0;L<ThirtyFive::Runs;++L)
            for (int K=0;K<2*(L+1);++K)
            {
                Synth.Tick(LampStart(L)+Flash*float(K),.45f);
                Synth.Clasp(LampStart(L)+Flash*float(K),LampPitch[L]);
            }
        // The far bank answers with the ferry's reed, twice, and its lamps come on one by one.
        Synth.Note(FarLead,FCoastNinePuzzle::ESound::Reply);
        Synth.Note(FarLead+.5f,FCoastNinePuzzle::ESound::Reply);
        for (int K=0;K<5;++K) Synth.Tick(FarLead+1.1f+.18f*float(K),.5f);
        Synth.Chime(FarLead+2.f);
    }
    else return;
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
