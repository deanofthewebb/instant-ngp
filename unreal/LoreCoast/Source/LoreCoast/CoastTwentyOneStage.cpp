#include "CoastTwentyOneOverlook.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "CoastPhraseTray.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace CoastBench;
using TwentyOne=FCoastTwentyOnePuzzle;
using Action=FCoastTwentyOnePuzzle::EAction;
using EWay=FCoastTwentyOnePuzzle::EWay;

namespace
{
// Twenty marks run from west (left, +X) to east, one step apart; the overlook looks north across the sea.
constexpr double FirstMark=138., Step=14.5;
const FColor Terrace(214,206,186),Gravel(196,186,160),Paving(186,178,158),Timber(184,134,90),DarkTimber(122,84,56),Rock(190,184,168),
    Slate(54,63,72),Gold(232,182,74),Brass(188,143,80),Hedge(58,104,66),LeafGreen(104,170,84),Water(52,128,188),Sky(196,222,236),
    Sea(70,140,190),Headland(96,140,104),Cream(240,232,212),Paper(236,226,200),Ink(40,44,58),Red(206,52,48),Sand(222,206,160),Ready(96,190,110);

double MarkX(double K) { return FirstMark-Step*K; }
const double EndX=FirstMark-Step*19.;
const FVector Home(60,58,0), TwentyRibbon(160,56,0), OneWait(0,36,0), OneEnd(EndX,0,0), OneNew(EndX,-24,0);
// Twenty's four columns from the left (+X); One stands above the first column.
FVector Local(int Id) { return Id<20 ? FVector((1.5-Id%4)*80.*Scale,0,(76.+80.*(Id/4))*Scale) : FVector(1.5*80.*Scale,0,(76.+80.*5)*Scale); }
// The ways One can try from the ribbon's end: north is away from the camera, east is to the right.
FVector Toward(int Way) { return Way==int(EWay::North) ? FVector(0,1,0) : Way==int(EWay::East) ? FVector(-1,0,0) : FVector(0,-1,0); }

// Wind over the overlook: a long breath of hiss that swells and falls.
void Gust(FCoastBenchSynth& Synth,float Start)
{
    FRandomStream Noise(53);
    float Last=0.f;
    Synth.Add(Start,1.3f,[&](float T,int)
    {
        const float Now=Noise.FRandRange(-1.f,1.f),High=Now-Last;
        Last=Now;
        return .2f*High*FMath::Sin(PI*FMath::Min(1.f,T/1.3f))*(.7f+.3f*FMath::Sin(2*PI*5.f*T));
    });
}
}

void ACoastTwentyOneOverlook::Build()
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
    auto Scene=[&](USceneComponent* P,FVector At)
    {
        auto* C=Part<USceneComponent>(*this,P);C->SetRelativeLocation(At);return C;
    };
    // The terrace, the surveyed path and its twenty pegs; every fifth peg is taller, with a brass cap.
    Box(Root,{0,40,-5},{920,620,10},Terrace,0.f,.85f);
    Box(Root,{0,0,.3},{2*FirstMark+44,26,.6},Gravel,0.f,.9f);
    for (int K=0;K<20;++K)
    {
        const bool Fifth=K%5==4;
        Peg[K]=Box(Root,{MarkX(K),15,Fifth ? 8. : 5.},{2.2,2.2,Fifth ? 16. : 10.},Timber);
        if (Fifth) Round(Root,{MarkX(K),15,17.5},{5,5,5},Brass,.55f,.35f);
    }
    // The old survey ribbon: four lengths of five marks, unrolled from the reel at the path's start.
    CoastBench::Solid(*this,Root,Tube,{FirstMark+15,5,7},{13,13,8},DarkTimber)->SetRelativeRotation(FRotator(0,0,90));
    for (int J=0;J<4;++J)
    {
        Ribbon[J]=Scene(Root,{MarkX(5*J)+Step*.5,5,1.5});
        auto* R=Ribbon[J].Get();
        Box(R,{-Step*2.5,0,0},{Step*5-.6,5,1},Cream,0.f,.6f);
        for (int I=0;I<5;++I) Box(R,{-Step*(I+.5),0,.6},{1.4,5,.3},Red);
    }
    // North of the ribbon's end a hedge; east the overlook rail; south a stone toward the inlet.
    Box(Root,{EndX,36,22},{78,16,44},Hedge,0.f,.9f);
    for (double X:{-24.,0.,24.}) Round(Root,{EndX+X,30,40},{30,22,22},LeafGreen,0.f,.9f);
    Box(Root,{EndX-30,54,14},{8,152,28},Rock,0.f,.6f);
    Box(Root,{EndX-30,54,29.5},{12,156,3},Cream);
    Box(Root,{12,130,14},{368,8,28},Rock,0.f,.6f);
    Box(Root,{12,130,29.5},{372,12,3},Cream);
    Box(Root,{-170,-102,.5},{240,124,1},Water,.1f,.15f);
    Box(Root,{-170,-38,.5},{240,8,1},Sand);
    NewStone=CoastBench::Solid(*this,Root,Tube,{EndX,-24,1.3},{21,21,2.6},Paving,0.f,.8f);
    CoastBench::Solid(*this,Root,Tube,{EndX+7,-47,1.2},{17,17,2.4},Paving,0.f,.8f);
    CoastBench::Solid(*this,Root,Tube,{EndX+18,-68,1.2},{15,15,2.4},Paving,0.f,.8f);
    Flag=Scene(Root,{EndX+10,-24,0});
    CoastBench::Rod(*this,Flag.Get(),FVector::ZeroVector,{0,0,36},.7,DarkTimber);
    Box(Flag.Get(),{-6.5,0,31},{13,1,8},Red);
    // A compass set in the terrace: its red arm points north, away from the camera.
    CoastBench::Solid(*this,Root,Tube,{-62,-32,.5},{34,34,1},Cream);
    Box(Root,{-62,-22,1.3},{4,15,.6},Red);
    Box(Root,{-62,-42,1.3},{3,11,.6},Slate);
    for (double S:{-1.,1.}) Box(Root,{-62+S*10.5,-32,1.3},{11,3,.6},Slate);
    // The view the overlook is for: sky, sea, a far headland and its light.
    Box(Root,{0,246,170},{1000,6,340},Sky);
    Box(Root,{0,242,40},{1000,6,80},Sea,.1f,.3f);
    Box(Root,{-150,239,88},{400,6,18},Headland,0.f,.9f);
    Box(Root,{-300,237,112},{9,4,34},Cream);
    Box(Root,{-300,236,131},{11,4,6},Red);
    // The chart table: the old map's twenty marks in four fives, north at the top.
    Box(Root,{-40,100,24},{9,9,48},DarkTimber);
    auto* Board=Scene(Root,{-40,92,56});
    Board->SetRelativeRotation(FQuat(FVector::XAxisVector,FMath::DegreesToRadians(48.f)));
    Box(Board,{0,0,-1.2},{92,62,1.6},DarkTimber);
    Box(Board,FVector::ZeroVector,{86,56,1.6},Paper,0.f,.8f);
    const auto Dot=[](int K){return FVector(33.-3.45*K,7,1.3);};
    for (int K=0;K<20;++K)
        Box(Board,Dot(K),K%5==4 ? FVector(2.8,2.8,.9) : FVector(1.7,1.7,.7),K%5==4 ? Brass : Ink,K%5==4 ? .5f : 0.f,.5f);
    CoastBench::Solid(*this,Board,Tube,{-33,-15,1.},{13,13,.6},Cream);
    Box(Board,{-33,-11.5,1.5},{1.8,7,.5},Red);
    Box(Board,{-33,-18.5,1.5},{1.4,5,.5},Slate);
    Bend=Scene(Board,Dot(19));
    Box(Bend.Get(),{0,-3.6,0},{1.3,7.2,.7},Gold,.3f,.4f);
    Box(Bend.Get(),{0,-7.2,.1},{3.2,3.2,1.},Gold,.3f,.4f);
    Miss[0]=Scene(Board,Dot(19));
    Box(Miss[0].Get(),{0,3.6,0},{1.3,7.2,.7},Red);
    Miss[1]=Scene(Board,Dot(19));
    Box(Miss[1].Get(),{-3.6,0,0},{7.2,1.3,.7},Red);
    // The Explorer's new paper-route fold lies on the chart once the bend is traced.
    Fold=Scene(Board,{27,-17,1.4});
    for (int K=0;K<3;++K) Box(Fold.Get(),{-5.*K,K%2 ? 1.2 : -1.2,.3*K},{6,9,.5},Cream)->SetRelativeRotation(FRotator(0,K%2 ? 14 : -14,0));
    Box(Fold.Get(),{-5,0,1.2},{14,1,.4},Gold,.3f,.4f);
    // The Navigator's recorder on the rail keeps the overlook's wind once the new end is marked.
    Box(Root,{EndX-30,72,36},{10,15,10},Slate,.3f,.4f);
    Lamp=Round(Root,{EndX-30,63.5,37},{6,3,6},Red,0.f,.3f);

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

void ACoastTwentyOneOverlook::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    for (int Id=0;Id<21;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Scale));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,FVector::ZeroVector);
        };
        WholeSkin[Id]=Body(Model(TEXT("TwentyOne"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        PartSkin[Id]=Body(Id<20 ? Model(TEXT("Twenty"),FString::Printf(TEXT("Cell%02d"),Id+1)) : Model(TEXT("One"),TEXT("Dock_Cell")));
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* F=Shape(*this,Root,Mesh,FVector::ZeroVector);
        F->SetRelativeScale3D(FVector(Scale));F->SetRelativeRotation(Facing);return F;
    };
    WholeFace=Face(Model(TEXT("TwentyOne"),TEXT("Features")));
    TwentyFace=Face(Model(TEXT("Twenty"),TEXT("Features")));
    OneFace=Face(Model(TEXT("One"),TEXT("Face03_Features")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Twenty-One's overlook needs the prepared Twenty-One, Twenty and One packages."));
}

void ACoastTwentyOneOverlook::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const bool Walking=WalkClock>=0.f;
    const int Next=int(P.Split)|(int(P.AtRibbon)<<1)|(int(P.OneAtEnd)<<2)|(int(P.Flagged)<<3)|(int(Walking)<<4);
    auto Finish=[&](int Id)
    {
        if (!P.Split)
        {
            if (!Walking) return Home+Local(Id);
            // Twenty-One walks the twenty marks eastward, then takes the one step south.
            const float Mark=WalkClock/WalkBeat;
            return FVector(MarkX(FMath::Clamp(Mark-.5f,0.f,19.f)),-24.*FMath::Clamp(Mark-20.f,0.f,1.f),
                4.*FMath::Abs(FMath::Sin(PI*FMath::Min(Mark,21.f))))+Local(Id);
        }
        if (Id<20) return (P.AtRibbon ? TwentyRibbon : Home)+Local(Id);
        FVector Floor=P.Flagged ? OneNew : P.OneAtEnd ? OneEnd : OneWait;
        // Trying a closed way, One goes out toward it and comes back.
        if (TryClock>=0.f) Floor+=Toward(TryWay)*17.*FMath::Sin(PI*FMath::Min(1.f,TryClock/.8f));
        return Floor+FVector(0,0,82.*Scale);
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(P.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<21;++Id) From[Id]=First ? Finish(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.8f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!P.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for (int Id=0;Id<21;++Id)
    {
        const FVector To=Finish(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // One hops off Twenty's corner; afterwards each friend, and Twenty-One, travels as one block.
        if (!From[Id].Equals(To,.5) && T<1.f) At.Z+=FMath::Sin(PI*U)*(bTransition && Id<20 ? 6. : 16.);
        Units[Id]->SetRelativeLocation(At);
        WholeSkin[Id]->SetVisibility(bJoined);PartSkin[Id]->SetVisibility(!bJoined);
    }
    const bool Swapping=bTransition && T>.025f && T<.96f;
    const FVector Corner=Units[0]->GetRelativeLocation()-Local(0);
    WholeFace->SetRelativeLocation(Corner);
    WholeFace->SetVisibility(bJoined && !Swapping);
    TwentyFace->SetRelativeLocation(Corner);
    TwentyFace->SetVisibility(!bJoined && !Swapping);
    OneFace->SetRelativeLocation(Units[20]->GetRelativeLocation()-FVector(0,0,82.*Scale));
    OneFace->SetVisibility(!bJoined && !Swapping);
}

void ACoastTwentyOneOverlook::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    if (TryClock>=0.f && (TryClock+=Dt)>.8f) TryClock=-1.f;
    if (MissClock>=0.f && (MissClock+=Dt)>1.1f) MissClock=-1.f;
    PoseCast(Dt);
    for (int J=0;J<4;++J)
    {
        const float Goal=J<P.Stretched ? 1.f : 0.f;
        Lay[J]=First ? Goal : FMath::FInterpConstantTo(Lay[J],Goal,Dt,1.f/.55f);
        Ribbon[J]->SetVisibility(Lay[J]>.01f,true);
        Ribbon[J]->SetRelativeScale3D({FMath::Max(.001f,Lay[J]),1.f,1.f});
    }
    const int Reached=WalkMark();
    for (int K=0;K<20;++K)
    {
        const bool Measured=Lay[K/5]*5.f>K%5+.5f;
        const bool Passed=Reached>=K;
        CoastDockFinish(Peg[K].Get(),FLinearColor(Passed ? Gold : Timber),.55f,0.f,Passed ? 1.3f : Measured ? .22f : 0.f);
    }
    CoastDockFinish(NewStone.Get(),FLinearColor(P.Flagged ? Gold : Paving),.8f,0.f,Reached>=20 ? 1.4f : P.Flagged ? .3f : 0.f);
    Flag->SetVisibility(P.Flagged,true);
    Bend->SetVisibility(P.Traced,true);
    Fold->SetVisibility(P.Traced,true);
    for (int W=0;W<2;++W) Miss[W]->SetVisibility(MissClock>=0.f && MissWay==W,true);
    CoastDockFinish(Lamp.Get(),FLinearColor(P.Flagged ? Ready : Red),.3f,0.f,P.Flagged ? 1.6f : .5f);
}

void ACoastTwentyOneOverlook::Sound(Action A)
{
    const auto& P=Puzzle;
    FCoastBenchSynth Synth(A==Action::Walk ? WalkBeat*TwentyOne::Cells+1.6f : 2.2f);
    switch (A)
    {
    case Action::Regroup: Synth.Clasp(0.f,330.f); break;
    case Action::TwentyToRibbon: case Action::OneToEnd: Synth.Clasp(0.f,262.f); break;
    case Action::Stretch: case Action::Rewind:
        // Five marks tick off the reel.
        for (int K=0;K<5;++K) Synth.Tick(K*.1f,.7f);
        if (A==Action::Stretch && P.Laid()) Synth.Clasp(.56f,196.f);
        break;
    case Action::StepNorth: case Action::StepEast:
        // A soft bump against the hedge or the rail.
        Synth.Tick(.3f,.5f);Synth.Clasp(.34f,A==Action::StepEast ? 131.f : 110.f);
        break;
    case Action::StepSouth:
        // The flag goes in, and the Navigator's recorder catches the overlook's wind.
        Synth.Clasp(.3f,392.f);Synth.Clasp(.42f,523.f);Gust(Synth,.6f);
        break;
    case Action::TraceNorth: case Action::TraceEast: Synth.Tick(0.f,.6f);Synth.Clasp(.1f,147.f);Synth.Clasp(.3f,131.f); break;
    case Action::TraceSouth: for (int K=0;K<3;++K) Synth.Tick(K*.11f,.6f);Synth.Chime(.4f); break;
    case Action::Walk:
        // One tick a mark, a firmer step on every fifth, and a chime on the twenty-first.
        for (int K=0;K<TwentyOne::Cells;++K)
        {
            Synth.Tick(K*WalkBeat,.7f);
            if (K%5==4) Synth.Clasp(K*WalkBeat,262.f);
        }
        Synth.Chime(TwentyOne::Old*WalkBeat);
        break;
    default: return;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
