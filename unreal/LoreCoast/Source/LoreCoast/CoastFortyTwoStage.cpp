#include "CoastFortyTwoRoutes.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "CoastPhraseTray.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace CoastBench;
using FortyTwo=FCoastFortyTwoPuzzle;
using Action=FCoastFortyTwoPuzzle::EAction;

namespace
{
// Forty-Two is forty-two cells. At seven tenths of the crew's toy size it stands 106 cm wide and each Twenty-One 60 cm.
constexpr double Toy=Scale*.7;
// The two roads run along the front from the depot pad in the middle: the west road to the left (+X) and the
// east road to the right. Marker 1 is at the pad and marker 21 at the road's end, with a wider gap after every seventh.
constexpr double StripY=-36., RoadStart=24., MarkStep=7.4, SevenGap=3.2, PostBack=9., ArchBack=16., Plank=3.8;
constexpr double ScoutY=62., ScoutFirst=36., ScoutStep=32., HomeY=118.;
constexpr float RunTail=.35f;
const FColor Lawn(104,150,92),Yard(214,202,172),Paving(198,186,160),Timber(184,134,90),DarkTimber(110,76,52),Slate(54,63,72),
    Gold(238,190,78),Brass(188,143,80),Cream(244,236,214),Teal(40,128,136),Sky(184,216,236),Hill(92,146,96),HillFar(128,172,120),
    Roof(176,84,70),Rust(204,92,58),Red(206,72,62),MatRed(170,70,64),WestLamp(110,204,150),EastLamp(250,170,90);

double Side(int R) { return R ? -1. : 1.; }
// Forty-Two's seven columns from the left (+X); a Twenty-One's four columns the same way, with its one above the first.
FVector LocalWhole(int Id) { return FVector((3.-Id%7)*80.*Toy,0,(76.+80.*(Id/7))*Toy); }
FVector LocalPart(int K) { return K<20 ? FVector((1.5-K%4)*80.*Toy,0,(76.+80.*(K/4))*Toy) : FVector(1.5*80.*Toy,0,(76.+80.*5)*Toy); }
const FVector Home(0,HomeY,0);
// A scout walks beside its road, a third of the way for every seven markers.
FVector ScoutSpot(int G,int Sevens) { return FVector(Side(G)*(ScoutFirst+ScoutStep*Sevens),ScoutY,0); }
// How far marker K stands from the middle, counted from 0 at the depot.
double MarkX(int K) { return RoadStart+MarkStep*K+SevenGap*(K/FortyTwo::PerSeven); }
// Where a cart waits on the depot pad: the paper screen on the west side, the sound cart on the east side.
double PadX(int Cargo) { return Cargo==FortyTwo::Paper ? 10. : -9.5; }
// After a refused choice the reason is pointed out: the road's first bump for the fragile screen,
// its narrowest gate for the wide cart.
FVector Reason(int Cargo,int Road)
{
    if (Cargo==FortyTwo::Paper)
    {
        int K=0;
        while (K<FortyTwo::Markers-1 && !FortyTwo::Bump(Road,K)) ++K;
        return FVector(Side(Road)*MarkX(K),StripY,17);
    }
    int Seven=0;
    for (int S=1;S<FortyTwo::Sevens;++S) if (FortyTwo::Gate(Road,S)<FortyTwo::Gate(Road,Seven)) Seven=S;
    return FVector(Side(Road)*MarkX(FortyTwo::GateMarker(Seven)),StripY+ArchBack,34);
}
}

void ACoastFortyTwoRoutes::Build()
{
    auto* Root=GetRootComponent();
    auto* Cube=BasicShape(TEXT("Cube"));auto* Tube=BasicShape(TEXT("Cylinder"));
    auto* Ball=BasicShape(TEXT("Sphere"));auto* Peak=BasicShape(TEXT("Cone"));
    auto Box=[&](USceneComponent* P,FVector At,FVector Size,FColor Color,float Metal=0.f,float Rough=.7f)
    {
        return CoastBench::Solid(*this,P,Cube,At,Size,Color,Metal,Rough);
    };
    auto Round=[&](USceneComponent* P,FVector At,FVector Size,FColor Color,float Metal=0.f,float Rough=.7f)
    {
        return CoastBench::Solid(*this,P,Ball,At,Size,Color,Metal,Rough);
    };
    auto Scene=[&](USceneComponent* P,FVector At)
    {
        auto* C=Part<USceneComponent>(*this,P);C->SetRelativeLocation(At);return C;
    };
    // The lawn and the depot's gravel yard.
    Box(Root,{0,40,-5},{900,600,10},Lawn,0.f,.9f);
    Box(Root,{0,70,.3},{460,270,.6},Yard,0.f,.9f);
    // Behind the yard: the afternoon sky, the hills the roads go around, and the depot shed.
    Box(Root,{0,236,170},{1000,10,340},Sky,0.f,.95f);
    Round(Root,{-260,232,30},{420,16,230},HillFar,0.f,.95f);
    Round(Root,{250,232,20},{460,16,260},HillFar,0.f,.95f);
    Round(Root,{20,230,0},{520,16,170},Hill,0.f,.95f);
    Box(Root,{0,208,82},{250,8,164},Timber,0.f,.75f);
    for (int K=0;K<9;++K) Box(Root,{-108.+27.*K,203.6,82},{1.2,1,164},DarkTimber);
    Box(Root,{0,200,170},{286,26,12},Roof,0.f,.6f);
    Box(Root,{0,203,48},{92,2,96},Slate,0.f,.8f);
    // The atlas board over the shed door keeps each cargo's road: the west half for the west road, the east half for the east road.
    Box(Root,{0,201,128},{126,3,48},Cream,0.f,.6f);
    for (double Z:{103.,153.}) Box(Root,{0,200,Z},{132,5,4},DarkTimber);
    Box(Root,{0,199.6,128},{1.6,1,44},DarkTimber);
    for (int R=0;R<2;++R) Box(Root,{Side(R)*31,199,110},{44,1,3},R==0 ? WestLamp : EastLamp,0.f,.4f);
    Atlas[0]=Box(Root,{Side(0)*31,198.5,131},{14,1.5,20},Cream,0.f,.5f);
    CoastDockFinish(Atlas[0].Get(),FLinearColor(FColor(255,250,236)),.5f,0.f,.5f);
    Atlas[1]=CoastBench::Solid(*this,Root,Peak,{Side(1)*31,196,131},{22,22,14},Brass,.6f,.32f);
    Atlas[1]->SetRelativeRotation(FRotator(0,0,90));

    // The arrival mat, where Forty-Two stands whole.
    Mat=Box(Root,{0,HomeY,.9},{126,34,1.2},MatRed,0.f,.85f);
    for (double S:{-1.,1.}) Box(Root,{S*60,HomeY,1.1},{3,34,1.3},Gold,.2f,.5f);

    // The depot pad in the middle, and a road of three boards to each side: seven markers to a board.
    Box(Root,{0,StripY,.7},{38,18,1},Slate,.1f,.6f);
    for (int R=0;R<2;++R)
    {
        for (int S=0;S<FortyTwo::Sevens;++S)
        {
            const int FirstMark=S*FortyTwo::PerSeven;
            const double Mid=Side(R)*(MarkX(FirstMark)+MarkX(FirstMark+6))*.5;
            Box(Root,{Mid,StripY,.8},{MarkStep*7.-.6,13,1.2},Paving,0.f,.8f);
            // The seven's gate: two posts behind the road and, between them, as many planks as the gate is wide.
            const int Wide=FortyTwo::Gate(R,S);
            Arch[R][S]=Scene(Root,{Side(R)*MarkX(FortyTwo::GateMarker(S)),StripY+ArchBack,0});
            for (double Edge:{-1.,1.}) Box(Arch[R][S].Get(),{Edge*(Wide*Plank*.5+1.4),0,11.5},{1.6,1.6,23},DarkTimber);
            Box(Arch[R][S].Get(),{0,.4,19},{Wide*Plank+1.2,1.2,6.4},Slate,.1f,.6f);
            for (int I=0;I<Wide;++I) Box(Arch[R][S].Get(),{(I-(Wide-1)*.5)*Plank,-.7,19},{3.2,.8,4.6},Cream,0.f,.5f);
        }
        for (int K=0;K<FortyTwo::Markers;++K)
        {
            const double X=Side(R)*MarkX(K);
            Box(Root,{X,StripY+PostBack,4},{1.4,1.4,8},DarkTimber);
            Lamp[R][K]=Round(Root,{X,StripY+PostBack,10},{4.2,4.2,4.2},R==0 ? WestLamp : EastLamp,0.f,.3f);
            if (FortyTwo::Bump(R,K)) Hump[R][K]=Round(Root,{X,StripY,1.5},{6.4,12.4,3.4},Rust,0.f,.7f);
        }
        // The road's end at the pavilion: a post whose pennant rises when a cart arrives.
        const double End=Side(R)*(MarkX(FortyTwo::Markers-1)+9.);
        Box(Root,{End,StripY+PostBack,13},{1.6,1.6,26},DarkTimber);
        Pennant[R]=Scene(Root,{End-Side(R)*5.4,StripY+PostBack,22});
        Box(Pennant[R].Get(),FVector::ZeroVector,{9,1,6},Gold,.2f,.4f);
    }

    // The two carts. Each shows its width in planks along its deck: two for the paper screen, four for the sound cart.
    for (int C=0;C<2;++C)
    {
        const int Wide=FortyTwo::Width(C);
        Cart[C]=Scene(Root,{PadX(C),StripY,0});
        Box(Cart[C].Get(),{0,0,3.6},{Wide*Plank+1.4,8.6,1.6},Timber,0.f,.6f);
        for (int I=0;I<Wide;++I) Box(Cart[C].Get(),{(I-(Wide-1)*.5)*Plank,-4.5,3.2},{3.2,.8,2.6},Cream,0.f,.5f);
        for (double Edge:{-1.,1.})
            CoastBench::Solid(*this,Cart[C].Get(),Tube,{Edge*(Wide*Plank*.5-1.2),-5.2,1.5},{3,3,1},DarkTimber)->SetRelativeRotation(FRotator(0,0,90));
        if (C==FortyTwo::Paper)
        {
            // The paper screen stands on its cart: paper on a timber frame.
            Box(Cart[C].Get(),{0,0,10.4},{7.4,1,12},Cream,0.f,.5f);
            for (double Edge:{-1.,1.}) Box(Cart[C].Get(),{Edge*3.9,0,10.4},{.9,1.4,12.6},Timber);
            Box(Cart[C].Get(),{0,0,16.8},{8.7,1.4,.9},Timber);
        }
        else
        {
            // The sound cart carries a speaker box and a brass horn whose bell faces the visitors.
            Box(Cart[C].Get(),{0,.8,8},{12.6,6.4,7.2},Teal,0.f,.6f);
            CoastBench::Solid(*this,Cart[C].Get(),Peak,{0,-4.6,8.2},{7.4,7.4,5.4},Brass,.6f,.32f)->SetRelativeRotation(FRotator(0,0,90));
        }
    }
    // A refused choice shows its reason: a pointer over the bump or the gate that decides it.
    Miss=Scene(Root,{0,StripY,26});
    CoastBench::Solid(*this,Miss.Get(),Peak,FVector::ZeroVector,{9,9,11},Red,.2f,.4f)->SetRelativeRotation(FRotator(180,0,0));
    Round(Miss.Get(),{0,0,8},{4.5,4.5,4.5},Red,.2f,.4f);

    auto Glow=[&](FVector At,float Lumens,FColor Tint,float Radius)
    {
        auto* L=Part<UPointLightComponent>(*this,Root);L->SetRelativeLocation(At);
        L->IntensityUnits=ELightUnits::Lumens;L->SetIntensity(Lumens);L->SetAttenuationRadius(1000.f);
        L->SetLightColor(Tint);L->SetSourceRadius(Radius);L->SetCastShadows(false);
    };
    Glow({0,-160,300},220.f,FColor(255,236,206),70.f);
    Glow({-250,40,230},70.f,FColor(196,222,240),80.f);
    Glow({250,40,230},70.f,FColor(196,222,240),80.f);
    Glow({0,150,250},90.f,FColor(255,230,196),80.f);
}

void ACoastFortyTwoRoutes::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    for (int Id=0;Id<FortyTwo::Cells;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Toy));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,FVector::ZeroVector);
        };
        WholeSkin[Id]=Body(Model(TEXT("FortyTwo"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        PartSkin[Id]=Body(Model(TEXT("TwentyOne"),FString::Printf(TEXT("Cell%02d"),FortyTwo::IndexInGroup(Id)+1)));
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* F=Shape(*this,Root,Mesh,FVector::ZeroVector);
        F->SetRelativeScale3D(FVector(Toy));F->SetRelativeRotation(Facing);return F;
    };
    WholeFace=Face(Model(TEXT("FortyTwo"),TEXT("Features")));
    for (int G=0;G<2;++G) PartFace[G]=Face(Model(TEXT("TwentyOne"),TEXT("Features")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Forty-Two's depot needs the prepared FortyTwo and TwentyOne packages."));
}

void ACoastFortyTwoRoutes::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const int Next=int(P.Split)|(P.Scouted[0]<<1)|(P.Scouted[1]<<3);
    auto Finish=[&](int Id)
    {
        if (!P.Split) return Home+LocalWhole(Id);
        const int G=FortyTwo::GroupForCell(Id,true);
        return ScoutSpot(G,P.Scouted[G])+LocalPart(FortyTwo::IndexInGroup(Id));
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(P.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<FortyTwo::Cells;++Id) From[Id]=First ? Finish(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.8f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!P.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for (int Id=0;Id<FortyTwo::Cells;++Id)
    {
        const FVector To=Finish(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // Splitting, the cells fly apart and regroup; afterwards a scout walks its seven markers in seven small steps.
        if (!From[Id].Equals(To,.5) && T<1.f) At.Z+=bTransition ? FMath::Sin(PI*U)*(14.+2.*(Id/7)) : 4.*FMath::Abs(FMath::Sin(PI*7.f*U));
        Units[Id]->SetRelativeLocation(At);
        WholeSkin[Id]->SetVisibility(bJoined);PartSkin[Id]->SetVisibility(!bJoined);
    }
    const bool Swapping=bTransition && T>.025f && T<.96f;
    WholeFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-LocalWhole(0));
    WholeFace->SetVisibility(bJoined && !Swapping);
    for (int G=0;G<2;++G)
    {
        PartFace[G]->SetRelativeLocation(Units[FortyTwo::FirstOfGroup(G)]->GetRelativeLocation()-LocalPart(0));
        PartFace[G]->SetVisibility(!bJoined && !Swapping);
    }
}

void ACoastFortyTwoRoutes::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    PoseCast(Dt);
    const int Now=SoundingMarker();
    const double Time=GetWorld()->GetTimeSeconds();
    // Markers that the run has counted so far.
    const int Passed=RunClock>=0.f ? FMath::FloorToInt(RunClock/RunBeat)+1 : 0;
    for (int R=0;R<2;++R)
    {
        // The seven being scouted shows marker by marker, with its bumps and its gate as the scout reaches them.
        int Shown=P.MarkersScouted(R);
        if (RunClock>=0.f && RunKind==ERun::Scout && RunRoad==R) Shown=FMath::Min(Shown,RunFirst+Passed);
        for (int K=0;K<FortyTwo::Markers;++K)
        {
            const bool Lit=Now==K && RunRoad==R;
            Lamp[R][K]->SetVisibility(K<Shown);
            CoastDockFinish(Lamp[R][K].Get(),FLinearColor(R==0 ? WestLamp : EastLamp),.3f,0.f,Lit ? 3.f : .5f);
            if (Hump[R][K].IsValid()) Hump[R][K]->SetVisibility(K<Shown);
        }
        for (int S=0;S<FortyTwo::Sevens;++S) Arch[R][S]->SetVisibility(FortyTwo::GateMarker(S)<Shown,true);
        // The pennant rises at the road's end once its cart has rolled in.
        const bool Rolling=RunClock>=0.f && RunKind==ERun::Steer && RunRoad==R;
        Pennant[R]->SetVisibility(P.ArrivedBy(R)>=0 && !Rolling,true);
    }
    for (int C=0;C<2;++C)
    {
        // A cart waits on the depot pad until it has a road, then rolls to the last marker it was steered to.
        const int R=P.RoadOf[C];
        const double Goal=R<0 ? PadX(C) : Side(R)*(P.Moved[C]==0 ? RoadStart : MarkX(P.MarkersMoved(C)-1));
        CartX[C]=First ? float(Goal) : FMath::FInterpConstantTo(CartX[C],float(Goal),Dt,52.f);
        // It rocks over each bump it crosses.
        const bool Rocking=RunKind==ERun::Steer && RunCargo==C && Now>=0 && FortyTwo::Bump(RunRoad,Now);
        Cart[C]->SetRelativeLocation({CartX[C],StripY,Rocking ? 1.6 : 0.});
        // The atlas board keeps the cargo's road.
        Atlas[C]->SetVisibility(P.Chosen(C));
    }
    // After a refused choice the pointer hangs over the reason.
    const bool Refused=P.RefusedCargo()>=0;
    Miss->SetVisibility(Refused,true);
    if (Refused) Miss->SetRelativeLocation(Reason(P.RefusedCargo(),P.RefusedRoad())+FVector(0,0,1.5*FMath::Sin(Time*4.)));
    // The arrival mat glows while it waits for Forty-Two, and turns gold when Forty-Two has arrived.
    const bool Waiting=P.BothDelivered() && !P.Arrived;
    CoastDockFinish(Mat.Get(),FLinearColor(P.Arrived ? Gold : MatRed),.85f,0.f,P.Arrived ? .6f : Waiting ? float(.5+.4*FMath::Sin(Time*4.)) : 0.f);
}

void ACoastFortyTwoRoutes::Perform(Action A)
{
    const auto& P=Puzzle;
    RunClock=-1.f;RunKind=ERun::None;
    switch (A)
    {
    case Action::ScoutWest: case Action::ScoutEast:
        // The scout counts the seven markers it has just walked.
        RunKind=ERun::Scout;RunRoad=A==Action::ScoutWest ? FortyTwo::West : FortyTwo::East;
        RunFirst=P.MarkersScouted(RunRoad)-FortyTwo::PerSeven;
        break;
    case Action::SteerPaper: case Action::SteerSound:
        // The cart's wheels count seven markers along its road.
        RunKind=ERun::Steer;RunCargo=A==Action::SteerPaper ? FortyTwo::Paper : FortyTwo::Sound;RunRoad=P.RoadOf[RunCargo];
        RunFirst=P.MarkersMoved(RunCargo)-FortyTwo::PerSeven;
        break;
    default: break;
    }
    const bool Running=RunKind!=ERun::None;
    const float RunEnd=RunBeat*FortyTwo::PerSeven;
    if (Running) {RunClock=0.f;RunLength=RunEnd+RunTail;}
    FCoastBenchSynth Synth(Running ? RunLength+1.3f : 1.7f);
    switch (A)
    {
    case Action::Regroup:
        Synth.Clasp(0.f,330.f);
        // Forty-Two, whole on the arrival mat with both carts in.
        if (!P.Split && P.Arrived) Synth.Chime(.2f);
        break;
    case Action::ScoutWest: case Action::ScoutEast:
        for (int K=0;K<FortyTwo::PerSeven;++K)
        {
            // A step for each marker, a knock for a bump and a soft note at the gate.
            Synth.Tick(K*RunBeat,.55f);
            if (FortyTwo::Bump(RunRoad,RunFirst+K)) Synth.Note(K*RunBeat,FCoastNinePuzzle::ESound::Knock);
            if (RunFirst+K==FortyTwo::GateMarker(RunFirst/FortyTwo::PerSeven)) Synth.Clasp(K*RunBeat,392.f);
        }
        Synth.Clasp(RunEnd,P.Scouted[RunRoad]==FortyTwo::Sevens ? 523.f : 262.f);
        break;
    case Action::PaperWest: case Action::PaperEast: case Action::SoundWest: case Action::SoundEast:
        // A road that suits is taken with two rising notes. One that does not is refused with two soft low ones.
        if (P.RefusedCargo()<0) {Synth.Tick(0.f,.6f);Synth.Clasp(.06f,392.f);Synth.Clasp(.2f,523.f);}
        else {Synth.Clasp(0.f,196.f);Synth.Clasp(.16f,165.f);}
        break;
    case Action::SteerPaper: case Action::SteerSound:
        for (int K=0;K<FortyTwo::PerSeven;++K)
        {
            Synth.Tick(K*RunBeat,.4f);
            if (FortyTwo::Bump(RunRoad,RunFirst+K)) Synth.Note(K*RunBeat,FCoastNinePuzzle::ESound::Knock);
        }
        if (P.Delivered(RunCargo)) Synth.Chime(RunEnd);
        else Synth.Clasp(RunEnd,262.f);
        break;
    default: return;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
