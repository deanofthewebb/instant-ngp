#include "CoastThirtyFourDishes.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "CoastPhraseTray.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Sound/SoundWaveProcedural.h"

using namespace CoastBench;
using ThirtyFour=FCoastThirtyFourPuzzle;
using Action=FCoastThirtyFourPuzzle::EAction;

namespace
{
// This mission's friends stand at eight tenths of the crew's toy scale, cells and faces alike,
// so that a Seventeen six rows high fits beside its dish.
constexpr double Mini=Scale*.8;
// The channel's half width, the dishes' height, and the trace board's place and mark pitch, in toy-scale centimetres.
// The dishes are low: from the camera, the top of a taller dish would hide the bottom cells of a friend at the back of its bank.
constexpr double Half=70., DishHigh=42., BoardY=205., BoardZ=166., MarkStep=18.;
// One mark of the recording, in seconds.
constexpr float Beat=.24f;
const FColor Quay(198,186,160),Kerb(232,222,198),InletBlue(46,108,150),Deep(30,74,112),SkyBlue(170,208,228),Headland(86,104,96),
    Timber(150,108,72),Steel(86,92,98),Brass(188,143,80),Gold(240,196,84),Slate(54,63,72),Cream(240,232,212),BuoyRed(206,62,52),
    Agreeing(96,200,110),Differing(214,84,70);

double Bank(int B) { return B ? -1. : 1.; }
// Each dish, its beam and its trace have their bank's colour: amber for the west, teal for the east.
FColor DishColor(int B) { return B ? FColor(64,196,200) : FColor(244,176,62); }
// Cells count along the rows from the bottom; column 0 stands on the left (+X, screen left).
FVector Local(int Id) { return FVector((2.5-Id%6)*80.*Mini,0,(76.+80.*(Id/6))*Mini); }
FVector PartLocal(int J) { return FVector((1-J%3)*80.*Mini,0,(76.+80.*(J/3))*Mini); }
// Thirty-Four stands at the back of the west bank. A Seventeen waits at the back of its own bank, or listens beside its dish.
const FVector WholeFloor(150,120,0);
FVector WaitSpot(int B) { return FVector(Bank(B)*150.,120,0); }
FVector DishSpot(int B) { return FVector(Bank(B)*144.,-40,0); }
FVector DishTop(int B) { return FVector(Bank(B)*92.,-64,DishHigh); }
// The five buoys lie up the inlet, the first one nearest, stepping from side to side of the channel so
// that none hides the next. A dish aims at a buoy's lamp; between two buoys its aim sweeps across the water.
FVector BuoySpot(double K) { return FVector(14.*FMath::Cos(PI*K),-60.+60.*K,-10); }
FVector BuoyTop(double K) { return BuoySpot(K)+FVector(0,0,19); }
// A mark's place along the board: the first mark on the left.
double MarkX(int K) { return (8-K)*MarkStep; }
double RowBase(int B) { return BoardZ+(B ? -44. : 18.); }
// The bell buoy: a struck note with a bright partial that dies away first.
void Bell(FCoastBenchSynth& Synth,float Start,float Gain)
{
    Synth.Add(Start,.6f,[&](float T,int)
    {
        return Gain*FMath::Exp(-T*6.f)*(.30f*FMath::Sin(2*PI*622.f*T)+.16f*FMath::Sin(2*PI*1716.f*T)*FMath::Exp(-T*9.f));
    });
}
}

void ACoastThirtyFourDishes::Build()
{
    auto* Root=GetRootComponent();
    auto* Cube=BasicShape(TEXT("Cube"));auto* Tube=BasicShape(TEXT("Cylinder"));auto* Ball=BasicShape(TEXT("Sphere"));
    auto Box=[&](USceneComponent* P,FVector At,FVector Size,FColor Color,float Metal=0.f,float Rough=.62f)
    {
        return CoastBench::Solid(*this,P,Cube,At,Size,Color,Metal,Rough);
    };
    auto Scene=[&](USceneComponent* P,FVector At)
    {
        auto* C=Part<USceneComponent>(*this,P);C->SetRelativeLocation(At);return C;
    };
    // The inlet: water between two stone banks, running out to the sea between two headlands.
    Box(Root,{0,40,-12},{2*Half,640,4},InletBlue,0.f,.25f);
    for (double Y=-210.;Y<220.;Y+=60.) Box(Root,{0,Y,-9.9},{2*Half-30,2,.3},SkyBlue,0.f,.3f);
    for (double S:{-1.,1.})
    {
        Box(Root,{S*(Half+245),40,-20},{490,640,40},Quay,0.f,.8f);
        Box(Root,{S*(Half+4),40,.6},{8,640,1.2},Kerb);
        for (double Y:{-110.,20.,180.}) CoastBench::Solid(*this,Root,Tube,{S*(Half+16),Y,6},{8,8,12},Steel,.6f,.4f);
        CoastBench::Solid(*this,Root,Ball,{S*330,230,30},{430,8,170},Headland,0.f,.9f);
    }
    Box(Root,{0,236,160},{1100,12,360},SkyBlue,0.f,.9f);
    Box(Root,{0,229,22},{1100,2,64},Deep,0.f,.35f);

    // Five buoys mark the channel. One of them is the bell, and nothing tells them apart until the dishes find it.
    for (int K=0;K<ThirtyFour::Buoys;++K)
    {
        const FVector Spot=BuoySpot(K);
        CoastBench::Solid(*this,Root,Ball,Spot+FVector(0,0,2),{20,20,12},BuoyRed,0.f,.45f);
        CoastBench::Solid(*this,Root,Tube,Spot+FVector(0,0,7),{12,12,2.4},Cream);
        CoastBench::Rod(*this,Root,Spot+FVector(0,0,8),Spot+FVector(0,0,15),1.2,Steel);
        BuoyLamp[K]=CoastBench::Solid(*this,Root,Ball,BuoyTop(K),{10,10,10},Slate,0.f,.35f);
    }

    for (int B=0;B<2;++B)
    {
        // A listening dish on a post at the quay's edge, in its bank's colour. Its bowl turns toward the
        // buoy it is aimed at, and a thin beam shows the aim while its Seventeen listens.
        const FVector Top=DishTop(B);
        Box(Root,{Top.X,Top.Y,2},{26,26,4},Steel,.5f,.5f);
        CoastBench::Rod(*this,Root,{Top.X,Top.Y,4},{Top.X,Top.Y,DishHigh-4.},3.,Steel);
        DishHead[B]=Scene(Root,Top);
        auto* Bowl=DishHead[B].Get();
        CoastBench::Solid(*this,Bowl,Ball,{-3,0,0},{12,36,36},DishColor(B),.1f,.4f);
        CoastBench::Solid(*this,Bowl,Tube,{2.6,0,0},{30,30,1.5},Cream,.2f,.4f)->SetRelativeRotation(FRotator(90,0,0));
        CoastBench::Rod(*this,Bowl,{3,0,0},{22,0,0},1.,Steel);
        CoastBench::Solid(*this,Bowl,Ball,{22,0,0},{6,6,6},Brass,.6f,.35f);
        Beam[B]=CoastBench::Solid(*this,Root,Tube,FVector::ZeroVector,{2,2,100},DishColor(B));
        // The trace board's row for this dish: the west dish's seventeen marks above, the east dish's below.
        // A tag in the dish's colour stands at the left end, and a tick under the row marks each of its seventeen places.
        Box(Root,{9.*MarkStep,BoardY-2.5,RowBase(B)+15.},{6,2,30},DishColor(B));
        for (int K=0;K<ThirtyFour::Marks;++K)
        {
            Box(Root,{MarkX(K),BoardY-2.5,RowBase(B)-2.5},{11,2,3},Cream,0.f,.5f);
            TraceBar[B][K]=Box(Root,{MarkX(K),BoardY-3.,RowBase(B)+15.},{11,3,30},DishColor(B),0.f,.4f);
        }
    }
    // The board hangs over the water at the back. Between the two rows a lamp for each mark shows whether the traces agree there.
    Box(Root,{0,BoardY,BoardZ},{17*MarkStep+28.,4,104},Slate,0.f,.6f);
    for (double S:{-1.,1.}) Box(Root,{S*(8.5*MarkStep+18.),BoardY+2.,112},{6,6,224},Timber);
    for (int K=0;K<ThirtyFour::Marks;++K) AgreeLamp[K]=CoastBench::Solid(*this,Root,Ball,{MarkX(K),BoardY-3.,BoardZ},{9,5,9},Slate,0.f,.4f);

    auto Light=[&](FVector At,float Lumens,FColor Tint,float Radius)
    {
        auto* L=Part<UPointLightComponent>(*this,Root);L->SetRelativeLocation(At);
        L->IntensityUnits=ELightUnits::Lumens;L->SetIntensity(Lumens);L->SetAttenuationRadius(1000.f);
        L->SetLightColor(Tint);L->SetSourceRadius(Radius);L->SetCastShadows(false);
    };
    Light({0,-150,340},240.f,FColor(255,232,200),70.f);
    Light({-240,80,260},80.f,FColor(196,222,240),80.f);
    Light({240,80,260},80.f,FColor(196,222,240),80.f);
    Light({0,150,230},95.f,FColor(255,226,190),60.f);
}

void ACoastThirtyFourDishes::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    for (int Id=0;Id<34;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Mini));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,FVector::ZeroVector);
        };
        WholeSkin[Id]=Body(Model(TEXT("ThirtyFour"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        PartSkin[Id]=Body(Model(TEXT("Seventeen"),FString::Printf(TEXT("Cell%02d"),ThirtyFour::IndexInGroup(Id)+1)));
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* F=Shape(*this,Root,Mesh,FVector::ZeroVector);
        F->SetRelativeScale3D(FVector(Mini));F->SetRelativeRotation(Facing);return F;
    };
    WholeFace=Face(Model(TEXT("ThirtyFour"),TEXT("Features")));
    for (int G=0;G<2;++G) PartFace[G]=Face(Model(TEXT("Seventeen"),TEXT("Features")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Thirty-Four's dishes need the prepared Thirty-Four and Seventeen packages."));
}

void ACoastThirtyFourDishes::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const int Next=int(P.Split)|(int(P.AtDish[0])<<1)|(int(P.AtDish[1])<<2);
    auto End=[&](int Id)
    {
        if (!P.Split) return WholeFloor+Local(Id);
        const int G=ThirtyFour::GroupForCell(Id,true);
        return (P.AtDish[G] ? DishSpot(G) : WaitSpot(G))+PartLocal(ThirtyFour::IndexInGroup(Id));
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(P.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<34;++Id) From[Id]=First ? End(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.85f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!P.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for (int Id=0;Id<34;++Id)
    {
        const FVector To=End(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // Splitting, the cells fly apart and one Seventeen hops the water; afterwards each Seventeen moves as one block.
        if (!From[Id].Equals(To,.5) && T<1.f) At.Z+=FMath::Sin(PI*U)*(bTransition ? 30.+2.*(Id%17) : 18.);
        Units[Id]->SetRelativeLocation(At);
        WholeSkin[Id]->SetVisibility(bJoined);PartSkin[Id]->SetVisibility(!bJoined);
    }
    const bool Swapping=bTransition && T>.025f && T<.96f;
    WholeFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-Local(0));
    WholeFace->SetVisibility(bJoined && !Swapping);
    for (int G=0;G<2;++G)
    {
        // A Seventeen's first cell is the bottom-left cell of its half: cell 0 on the west, cell 3 on the east.
        PartFace[G]->SetRelativeLocation(Units[G*3]->GetRelativeLocation()-PartLocal(0));
        PartFace[G]->SetVisibility(!bJoined && !Swapping);
    }
}

void ACoastThirtyFourDishes::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    PoseCast(Dt);
    const int Now=SoundingMark();
    for (int B=0;B<2;++B)
    {
        // A dish turns toward the buoy it is aimed at, and its beam reaches that buoy's lamp while its Seventeen listens.
        Bearing[B]=First ? float(P.Aim[B]) : FMath::FInterpConstantTo(Bearing[B],float(P.Aim[B]),Dt,4.f);
        const FVector Eye=DishTop(B),Target=BuoyTop(Bearing[B]),Line=Target-Eye;
        DishHead[B]->SetRelativeRotation(Line.Rotation());
        Beam[B]->SetRelativeLocationAndRotation((Eye+Target)*.5,FQuat::FindBetweenNormals(FVector::UpVector,Line.GetSafeNormal()));
        Beam[B]->SetRelativeScale3D({.02,.02,Line.Size()/100.});
        Beam[B]->SetVisibility(P.Split && P.AtDish[B]);
        CoastDockFinish(Beam[B].Get(),FLinearColor(DishColor(B)),.4f,0.f,1.2f);
        // The board draws a tall bar for every ring the dish hears, or the recorded channel once Thirty-Four carries it.
        for (int K=0;K<ThirtyFour::Marks;++K)
        {
            TraceBar[B][K]->SetVisibility(P.Shown(B,K));
            if (P.Shown(B,K)) CoastDockFinish(TraceBar[B][K].Get(),FLinearColor(DishColor(B)),.4f,0.f,K==Now ? 2.4f : .6f);
        }
    }
    const bool Comparing=P.Drawing(0) && P.Drawing(1);
    for (int K=0;K<ThirtyFour::Marks;++K)
    {
        // Green where the two traces agree, red where they differ, dark while only one dish draws.
        const bool Same=P.Shown(0,K)==P.Shown(1,K);
        CoastDockFinish(AgreeLamp[K].Get(),FLinearColor(!Comparing ? Slate : Same ? Agreeing : Differing),.4f,0.f,
            !Comparing ? 0.f : K==Now ? 2.4f : Same ? .9f : .6f);
    }
    for (int K=0;K<ThirtyFour::Buoys;++K)
    {
        // A buoy's lamp takes the colour of the dish aimed at it. The bell, once recorded, stays gold.
        const bool WestOn=P.Split && P.AtDish[0] && P.Aim[0]==K,EastOn=P.Split && P.AtDish[1] && P.Aim[1]==K;
        const bool Found=P.Recorded && K==ThirtyFour::Source;
        const FColor Tint=Found ? Gold : WestOn && EastOn ? Cream : WestOn ? DishColor(0) : EastOn ? DishColor(1) : Slate;
        CoastDockFinish(BuoyLamp[K].Get(),FLinearColor(Tint),.35f,0.f,Found ? 1.8f : WestOn || EastOn ? 1.2f : 0.f);
    }
}

int ACoastThirtyFourDishes::SoundingMark() const
{
    if (PlayClock<0.f) return -1;
    const int B=FMath::FloorToInt(PlayClock/Beat);
    return B<ThirtyFour::Marks ? B : -1;
}

void ACoastThirtyFourDishes::StopPlaying()
{
    if (Voice) Voice->Stop();
    if (Cue) Cue->Stop();
    PlayClock=-1.f;
}

void ACoastThirtyFourDishes::Play()
{
    // The two recorded channels, mark for mark: the west dish's on the left and the east dish's on
    // the right. Both dishes pointed at the bell, so both channels hold all ten rings.
    const float Length=Beat*ThirtyFour::Marks+1.4f;
    FCoastBenchSynth Left(Length),Right(Length);
    for (int K=0;K<ThirtyFour::Marks;++K)
    {
        Left.Tick(K*Beat,.22f);Right.Tick(K*Beat,.22f);
        if (ThirtyFour::Rang(K)) {Bell(Left,K*Beat,1.f);Bell(Right,K*Beat+.012f,.9f);}
    }
    Left.Chime(Beat*ThirtyFour::Marks);Right.Chime(Beat*ThirtyFour::Marks+.02f);
    // Interleave the two mono buffers into one two-channel wave, as FCoastBenchSynth::Wave does for one.
    TArray<int16> PCM;PCM.SetNumUninitialized(2*Left.Mix.Num());
    for (int I=0;I<Left.Mix.Num();++I)
    {
        PCM[2*I]=int16(FMath::Clamp(Left.Mix[I],-.95f,.95f)*30000.f);
        PCM[2*I+1]=int16(FMath::Clamp(Right.Mix[I],-.95f,.95f)*30000.f);
    }
    auto* Stereo=NewObject<USoundWaveProcedural>(this);
    Stereo->SetSampleRate(FCoastBenchSynth::Rate);Stereo->NumChannels=2;Stereo->Duration=float(Left.Mix.Num())/FCoastBenchSynth::Rate;
    Stereo->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
    Cue->Stop();Voice->Stop();Voice->SetSound(Stereo);Voice->Play();
    PlayClock=0.f;PlayLength=Beat*ThirtyFour::Marks+1.3f;
}

void ACoastThirtyFourDishes::Sound(Action A)
{
    const auto& P=Puzzle;
    FCoastBenchSynth Synth(3.4f);
    // What a listening dish hears is played back softly, mark by mark, whenever its trace changes.
    auto Hear=[&](int B,float Start)
    {
        for (int K=0;K<ThirtyFour::Marks;++K) if (P.Shown(B,K)) Bell(Synth,Start+K*.1f,.45f);
    };
    switch (A)
    {
    case Action::Regroup: Synth.Clasp(0.f,330.f); break;
    case Action::WestDish: case Action::EastDish:
        Synth.Clasp(0.f,262.f);Hear(ThirtyFour::DishFor(A),.3f);
        break;
    case Action::WestFarther: case Action::WestNearer: case Action::EastFarther: case Action::EastNearer:
        Synth.Tick(0.f,.7f);Hear(ThirtyFour::DishFor(A),.25f);
        if (P.Matched()) Synth.Chime(2.f);
        break;
    case Action::Record: Synth.Tick(0.f,.9f);Synth.Tick(.14f,.9f);Synth.Chime(.34f); break;
    default: return;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
