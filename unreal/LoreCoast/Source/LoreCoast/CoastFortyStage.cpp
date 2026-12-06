#include "CoastFortyDoors.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "CoastPhraseTray.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace CoastBench;
using Forty=FCoastFortyPuzzle;
using Action=FCoastFortyPuzzle::EAction;

namespace
{
// Forty is forty cells. At three quarters of the crew's toy size it stands 130 cm wide and each Twenty 65 cm.
constexpr double Toy=Scale*.75;
// Two strips of twenty cue lamps run along the front, each from its door (cue 1) to the join in the middle (cue 20).
constexpr double StripY=-36., StripEnd=186., LampStep=8.4, FiveGap=3.4, LampZ=7.;
constexpr double DoorX=132., DoorY=62., WaitX=46., HomeY=118., FrameX=150., FrameY=150., RopeZ=178., TonightReach=150.;
constexpr float RehearseBeat=.22f, TestBeat=.06f, ShowBeat=.2f, RunTail=.45f;
// The whole show rests for two beats on the join, between its two twenties.
constexpr int JoinRest=2;
// The five lamp notes, low to high.
constexpr float LampHz[Forty::Notes]={262.f,294.f,330.f,392.f,440.f};
const FColor Lawn(92,136,96),Boards(196,160,112),Seam(150,116,78),Timber(184,134,90),DarkTimber(110,76,52),Slate(54,63,72),
    Gold(238,190,78),Brass(188,143,80),Cream(244,236,214),PaperLamp(250,150,130),SoundLamp(96,196,214),Teal(40,128,136),
    Dusk(70,84,138),Sea(46,100,152),Moon(250,244,220),Red(206,72,62),Hemp(171,137,92);

// The paper door stands on the left (+X, screen left) and the sound door on the right.
double Side(int D) { return D ? -1. : 1.; }
// Forty's eight columns from the left (+X); a Twenty's four columns the same way.
FVector LocalForty(int Id) { return FVector((3.5-Id%8)*80.*Toy,0,(76.+80.*(Id/8))*Toy); }
FVector LocalTwenty(int K) { return FVector((1.5-K%4)*80.*Toy,0,(76.+80.*(K/4))*Toy); }
const FVector FortyHome(0,HomeY,0);
FVector DoorSpot(int D) { return FVector(Side(D)*DoorX,DoorY,0); }
FVector WaitSpot(int D) { return FVector(Side(D)*WaitX,HomeY,0); }
// Cue K of an opening, counted from 0 at its door; a wider gap after every fifth lamp shows the fives.
FVector LampSpot(int D,int K) { return FVector(Side(D)*(StripEnd-LampStep*K-FiveGap*(K/Forty::CuesPerFive)),StripY,0); }

// A paper cue is a soft tap on a paper drum; a sound cue is a small bell an octave higher.
void CueNote(FCoastBenchSynth& Synth,float Start,int Opening,int Index)
{
    const float Hz=LampHz[Forty::Note(Opening,Index)];
    if (Opening==0) {Synth.Clasp(Start,Hz);Synth.Tick(Start,.25f);return;}
    Synth.Add(Start,.5f,[&](float T,int)
    {
        return .13f*FMath::Exp(-T*7.f)*(FMath::Sin(2*PI*2.f*Hz*T)+.45f*FMath::Sin(2*PI*4.f*Hz*T));
    });
}
}

void ACoastFortyDoors::Build()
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
    // The festival lawn and the pavilion's plank floor.
    Box(Root,{0,40,-5},{900,600,10},Lawn,0.f,.9f);
    Box(Root,{0,70,.4},{470,270,.8},Boards,0.f,.75f);
    for (int K=0;K<8;++K) Box(Root,{0,-50.+34.*K,.9},{470,.8,.3},Seam,0.f,.8f);
    // Behind the pavilion: the evening sky over the sea, a few early stars, and the moon the festival waits for.
    Box(Root,{0,236,170},{1000,10,340},Dusk,0.f,.95f);
    Box(Root,{0,230,50},{1000,4,100},Sea,.1f,.4f);
    Box(Root,{0,227.5,100},{1000,1,1.4},Cream,0.f,.5f);
    CoastBench::Solid(*this,Root,Tube,{-82,229,214},{42,42,2},Moon,0.f,.4f)->SetRelativeRotation(FRotator(0,0,90));
    for (int K=0;K<9;++K) Box(Root,{-228.+57.*K,229,150.+((K*37)%80)},{1.8,1,1.8},Cream,0.f,.4f);

    for (int D=0;D<2;++D)
    {
        const double S=Side(D),X=S*FrameX;
        // A door frame on each side of the pavilion. Its tall outer post carries the lantern rope.
        Box(Root,{X-S*42,FrameY,72},{8,8,144},DarkTimber);
        Box(Root,{X+S*42,FrameY,RopeZ*.5},{8,8,RopeZ},DarkTimber);
        Box(Root,{X,FrameY,147},{96,10,8},DarkTimber);
        if (D==0)
        {
            // The paper door: a screen of paper on timber ribs, with a paper lantern.
            Box(Root,{X,FrameY+2,71},{76,2,142},Cream,0.f,.6f);
            for (double Rib:{-19.,19.}) Box(Root,{X+Rib,FrameY,71},{2.2,2.4,142},Timber);
            for (double Z:{36.,84.,128.}) Box(Root,{X,FrameY,Z},{76,2.4,2.2},Timber);
            Round(Root,{X,FrameY-9,108},{22,20,26},PaperLamp,0.f,.4f);
            for (double Z:{94.,122.}) CoastBench::Solid(*this,Root,Tube,{X,FrameY-9,Z},{11,11,2.4},DarkTimber);
        }
        else
        {
            // The sound door: a curtain, with a brass horn whose bell faces the visitors.
            Box(Root,{X,FrameY+2,71},{76,2,142},Teal,0.f,.8f);
            for (double Fold:{-25.,-8.,9.,26.}) Box(Root,{X+Fold,FrameY+.6,71},{2.4,1,142},Slate,0.f,.8f);
            CoastBench::Solid(*this,Root,Peak,{X,FrameY-10,108},{30,30,22},Brass,.6f,.32f)->SetRelativeRotation(FRotator(0,0,90));
        }
    }
    // Tonight's lantern hangs from a rope between the doors and slides to the door whose opening begins.
    CoastBench::Rod(*this,Root,{FrameX+42,FrameY,RopeZ},{-FrameX-42,FrameY,RopeZ},.8,Hemp);
    Tonight=Scene(Root,{TonightReach,FrameY,RopeZ-12.});
    Box(Tonight.Get(),{0,0,9},{1.2,1.2,6},DarkTimber);
    CoastDockFinish(Round(Tonight.Get(),FVector::ZeroVector,{14,14,15},Gold,.2f,.3f),FLinearColor(Gold),.3f,.2f,1.8f);

    // The festival notice stands behind Forty. Once the whole show has played, it points visitors to both doors.
    for (double S:{-1.,1.}) Box(Root,{S*52,200,76},{5,5,152},DarkTimber);
    Box(Root,{0,199,127},{116,3,46},Cream,0.f,.6f);
    for (double Z:{102.,152.}) Box(Root,{0,198,Z},{124,5,4},DarkTimber);
    for (int D=0;D<2;++D)
    {
        const double S=Side(D);
        Notice[D]=Scene(Root,{S*29,196,127});
        Box(Notice[D].Get(),{-S*4,0,0},{18,2,6},D==0 ? PaperLamp : SoundLamp,0.f,.4f);
        CoastBench::Solid(*this,Notice[D].Get(),Peak,{S*12,0,0},{16,3,14},D==0 ? PaperLamp : SoundLamp,0.f,.4f)
            ->SetRelativeRotation(FRotator(-90.*S,0,0));
    }

    for (int D=0;D<2;++D)
    {
        // Each five of cue lamps sits on its own board, so the count shows: five, ten, fifteen, twenty.
        for (int F=0;F<Forty::Fives;++F)
        {
            const double Mid=(LampSpot(D,F*Forty::CuesPerFive).X+LampSpot(D,F*Forty::CuesPerFive+4).X)*.5;
            Box(Root,{Mid,StripY,1.6},{LampStep*5.-1.,11,1.6},DarkTimber,0.f,.6f);
        }
        for (int K=0;K<Forty::Cues;++K)
        {
            CoastBench::Solid(*this,Root,Tube,LampSpot(D,K)+FVector(0,0,3.2),{6.4,6.4,1.6},Slate,.3f,.45f);
            CueLamp[D][K]=Round(Root,LampSpot(D,K)+FVector(0,0,LampZ),{6.2,6.2,6.2},D==0 ? PaperLamp : SoundLamp,0.f,.3f);
        }
    }
    // The join stands between the two strips. Each half of its lantern lights when the join has held from that door.
    Box(Root,{0,StripY,9},{5,5,18},DarkTimber);
    Box(Root,{0,StripY,19.5},{18,7.4,3},Brass,.5f,.4f);
    for (int D=0;D<2;++D)
    {
        Box(Root,{Side(D)*4.1,StripY,27},{7.6,6.4,12},Slate,.2f,.5f);
        JoinHalf[D]=Box(Root,{Side(D)*4.1,StripY-.4,27},{7.8,7,12.2},Gold,.3f,.3f);
    }
    // A refused test shows where the light stopped: a pointer over the first cue lamp that is still dark.
    Miss=Scene(Root,{0,StripY,23});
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

void ACoastFortyDoors::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    for (int Id=0;Id<Forty::Cells;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Toy));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,FVector::ZeroVector);
        };
        FortySkin[Id]=Body(Model(TEXT("Forty"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        TwentySkin[Id]=Body(Model(TEXT("Twenty"),FString::Printf(TEXT("Cell%02d"),Forty::IndexInGroup(Id)+1)));
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* F=Shape(*this,Root,Mesh,FVector::ZeroVector);
        F->SetRelativeScale3D(FVector(Toy));F->SetRelativeRotation(Facing);return F;
    };
    FortyFace=Face(Model(TEXT("Forty"),TEXT("Features")));
    for (int G=0;G<2;++G) TwentyFace[G]=Face(Model(TEXT("Twenty"),TEXT("Features")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Forty's pavilion needs the prepared Forty and Twenty packages."));
}

void ACoastFortyDoors::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const int Next=int(P.Split)|(int(P.AtDoor[0])<<1)|(int(P.AtDoor[1])<<2);
    auto Finish=[&](int Id)
    {
        if (!P.Split) return FortyHome+LocalForty(Id);
        const int G=Forty::GroupForCell(Id,true);
        return (P.AtDoor[G] ? DoorSpot(G) : WaitSpot(G))+LocalTwenty(Forty::IndexInGroup(Id));
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(P.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<Forty::Cells;++Id) From[Id]=First ? Finish(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.8f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!P.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    // The Twenty that rehearses nods on each cue, and Forty nods through the whole show.
    double Nod[2]={0.,0.};
    if (RunSounding() && RunKind!=ERun::Test)
    {
        const double Hop=2.2*FMath::Abs(FMath::Sin(PI*RunClock/RunBeat));
        if (RunKind==ERun::Show) Nod[0]=Nod[1]=Hop;
        else Nod[RunOpening]=Hop;
    }
    for (int Id=0;Id<Forty::Cells;++Id)
    {
        const FVector To=Finish(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // Splitting, the cells fly apart; afterwards each Twenty, and Forty, travels as one block.
        if (!From[Id].Equals(To,.5) && T<1.f) At.Z+=FMath::Sin(PI*U)*(bTransition ? 14.+2.*(Id/8) : 16.);
        At.Z+=Nod[Forty::GroupForCell(Id,true)];
        Units[Id]->SetRelativeLocation(At);
        FortySkin[Id]->SetVisibility(bJoined);TwentySkin[Id]->SetVisibility(!bJoined);
    }
    const bool Swapping=bTransition && T>.025f && T<.96f;
    FortyFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-LocalForty(0));
    FortyFace->SetVisibility(bJoined && !Swapping);
    for (int G=0;G<2;++G)
    {
        TwentyFace[G]->SetRelativeLocation(Units[G*4]->GetRelativeLocation()-LocalTwenty(0));
        TwentyFace[G]->SetVisibility(!bJoined && !Swapping);
    }
}

void ACoastFortyDoors::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    PoseCast(Dt);
    int NowOpening=-1,NowCue=-1;
    const bool Lit=Sounding(NowOpening,NowCue);
    const double Time=GetWorld()->GetTimeSeconds();
    // Lamps that the run has reached so far.
    const int Passed=RunClock>=0.f ? FMath::FloorToInt(RunClock/RunBeat)+1 : 0;
    // The join rings while the show rests on it between the two twenties, and again when the last cue arrives.
    const bool Ringing=RunKind==ERun::Show && RunClock>=0.f &&
        ((Passed>Forty::Cues && Passed<=Forty::Cues+JoinRest) || !RunSounding());
    for (int D=0;D<2;++D)
    {
        // A five that is being rehearsed lights lamp by lamp, as each cue sounds.
        int Shown=P.CuesReady(D);
        if (RunClock>=0.f && RunKind==ERun::Rehearsal && RunOpening==D) Shown=FMath::Min(Shown,RunFirst+Passed);
        for (int K=0;K<Forty::Cues;++K)
        {
            const bool Now=Lit && NowOpening==D && NowCue==K;
            CueLamp[D][K]->SetVisibility(K<Shown);
            CueLamp[D][K]->SetRelativeLocation(LampSpot(D,K)+FVector(0,0,LampZ+(Now ? 4. : 0.)));
            CoastDockFinish(CueLamp[D][K].Get(),FLinearColor(D==0 ? PaperLamp : SoundLamp),.3f,0.f,Now ? 3.2f : .5f);
        }
        // A test's light has to arrive before the join shows that it holds from that door.
        const bool Arriving=RunSounding() && RunKind==ERun::Test && RunOpening==D;
        JoinHalf[D]->SetVisibility(P.Held[D] && !Arriving);
        CoastDockFinish(JoinHalf[D].Get(),FLinearColor(Gold),.3f,.3f,Ringing ? 3.4f : 1.1f);
        // The festival notice points to both doors once the first whole show has ended.
        Notice[D]->SetVisibility(P.Complete() && !bPremiere,true);
    }
    // After a refused test the pointer hangs over the first cue lamp that is still dark.
    const int Short=P.ShortOpening();
    const bool Stopped=Short>=0 && !RunSounding();
    Miss->SetVisibility(Stopped,true);
    if (Stopped) Miss->SetRelativeLocation(LampSpot(Short,P.CuesReady(Short))+FVector(0,0,23.+1.5*FMath::Sin(Time*4.)));
    // Tonight's lantern slides along its rope to the door whose opening begins the show.
    const float Goal=float(Side(P.Opener)*TonightReach);
    TonightX=First ? Goal : FMath::FInterpTo(TonightX,Goal,Dt,7.f);
    Tonight->SetRelativeLocation({TonightX,FrameY,RopeZ-12.});
}

bool ACoastFortyDoors::Sounding(int& Opening,int& Index) const
{
    if (!RunSounding()) return false;
    const int B=FMath::FloorToInt(RunClock/RunBeat);
    if (RunKind!=ERun::Show) {Opening=RunOpening;Index=RunFirst+B;return true;}
    // The whole show rests on the join between its two twenties.
    if (B>=Forty::Cues && B<Forty::Cues+JoinRest) return false;
    const int Along=B<Forty::Cues ? B : B-JoinRest;
    Opening=Forty::OpeningAt(RunOpening,Along);Index=Forty::CueAt(Along);
    return true;
}

void ACoastFortyDoors::Perform(Action A)
{
    const auto& P=Puzzle;
    RunClock=-1.f;RunKind=ERun::None;RunFirst=0;RunCount=0;
    switch (A)
    {
    case Action::RehearsePaper: case Action::RehearseSound:
        // The five cues just added sound one by one.
        RunKind=ERun::Rehearsal;RunOpening=A==Action::RehearsePaper ? 0 : 1;RunBeat=RehearseBeat;
        RunFirst=P.CuesReady(RunOpening)-Forty::CuesPerFive;RunCount=Forty::CuesPerFive;
        break;
    case Action::TestPaper: case Action::TestSound:
        // A quick light runs from the door along every rehearsed cue, toward the join.
        RunKind=ERun::Test;RunOpening=A==Action::TestPaper ? 0 : 1;RunBeat=TestBeat;RunCount=P.CuesReady(RunOpening);
        break;
    case Action::Play:
        RunKind=ERun::Show;RunOpening=P.Opener;RunBeat=ShowBeat;RunCount=Forty::Show+JoinRest;
        break;
    default: break;
    }
    const bool Running=RunKind!=ERun::None;
    if (Running) {RunClock=0.f;RunLength=RunBeat*RunCount+RunTail;}
    FCoastBenchSynth Synth(Running ? RunLength+1.3f : 1.2f);
    switch (A)
    {
    case Action::Regroup: Synth.Clasp(0.f,330.f); break;
    case Action::PaperDoor: case Action::SoundDoor: Synth.Clasp(0.f,262.f); break;
    case Action::RehearsePaper: case Action::RehearseSound:
        for (int K=0;K<RunCount;++K) CueNote(Synth,K*RunBeat,RunOpening,RunFirst+K);
        // The twentieth cue reaches the join.
        if (P.Ready(RunOpening)) Synth.Clasp(RunCount*RunBeat,523.f);
        break;
    case Action::RewindPaper: case Action::RewindSound: Synth.Tick(0.f,.6f);Synth.Clasp(.06f,196.f); break;
    case Action::TestPaper: case Action::TestSound:
        for (int K=0;K<RunCount;++K) Synth.Tick(K*RunBeat,.35f);
        // The join rings when it holds. When it cannot hold yet, two soft low notes say so.
        if (P.RefusedTest()==0) Synth.Chime(RunCount*RunBeat);
        else {Synth.Clasp(RunCount*RunBeat,196.f);Synth.Clasp(RunCount*RunBeat+.16f,165.f);}
        break;
    case Action::Choose: Synth.Tick(0.f,.6f);Synth.Clasp(.06f,P.Opener==0 ? 392.f : 523.f); break;
    case Action::Play:
        // Tonight's opening sounds its twenty cues, the join rings, and the other opening sounds its twenty.
        for (int B=0;B<Forty::Show;++B)
            CueNote(Synth,(B<Forty::Cues ? B : B+JoinRest)*RunBeat,Forty::OpeningAt(P.Opener,B),Forty::CueAt(B));
        Synth.Clasp(Forty::Cues*RunBeat,523.f);
        Synth.Chime(RunCount*RunBeat);
        break;
    default: return;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
