#include "CoastTwentyGarden.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "CoastPhraseTray.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace CoastBench;
using Twenty=FCoastTwentyPuzzle;
using Action=FCoastTwentyPuzzle::EAction;
using ENote=FCoastTwentyPuzzle::ESound;

namespace
{
// The ten stones run from the wind leaves (left, +X) to the rill (right), one pace apart.
constexpr double FirstStone=126., Pace=28., WindY=30., WaterY=-30.;
constexpr float Beat=.42f;
const FColor Grass(104,150,84),Gravel(216,204,172),Paving(198,190,170),Timber(184,134,90),DarkTimber(122,84,56),Rock(190,184,168),
    Slate(54,63,72),Gold(232,182,74),Brass(188,143,80),Hedge(58,104,66),LeafGreen(104,170,84),Water(52,128,188),Drip(150,206,236),
    Sky(196,222,236),Cream(240,232,212),Pink(232,120,150),Sun(244,204,88),Lamp(206,72,62),Ready(96,190,110);

double StoneX(double K) { return FirstStone-Pace*K; }
double End(int G) { return G ? -1. : 1.; }
const FVector TwentyHome(0,88,0);
FVector EndSpot(int G) { return FVector(End(G)*170.,0,0); }
FVector WaitSpot(int G) { return FVector(End(G)*55.,88,0); }
// Twenty's four columns from the left (+X); a Ten's two columns the same way.
FVector LocalTwenty(int Id) { return FVector((1.5-Id%4)*80.*Scale,0,(76.+80.*(Id/4))*Scale); }
FVector LocalTen(int K) { return FVector((K%2 ? -40. : 40.)*Scale,0,(76.+80.*(K/2))*Scale); }

// Leaves hiss: white noise with its low part taken out, shivering as it fades.
void Rustle(FCoastBenchSynth& Synth,float Start)
{
    FRandomStream Noise(int32(Start*977.f)+11);
    float Last=0.f;
    Synth.Add(Start,.36f,[&](float T,int)
    {
        const float Now=Noise.FRandRange(-1.f,1.f),High=Now-Last;
        Last=Now;
        return .3f*High*FMath::Min(1.f,T/.03f)*FMath::Exp(-T*8.5f)*(.62f+.38f*FMath::Sin(2*PI*21.f*T));
    });
}
// A drop falls into the rill: a short falling note.
void Drop_(FCoastBenchSynth& Synth,float Start)
{
    float Phase=0.f;
    Synth.Add(Start,.18f,[&](float T,int)
    {
        Phase+=2*PI*(430.f+900.f*FMath::Exp(-T*10.f))/FCoastBenchSynth::Rate;
        return .28f*FMath::Sin(Phase)*FMath::Exp(-T*26.f);
    });
}
// Both strong beats on one stone ring a small bell.
void Bell(FCoastBenchSynth& Synth,float Start)
{
    Synth.Add(Start,.7f,[&](float T,int)
    {
        return .12f*FMath::Exp(-T*5.f)*(FMath::Sin(2*PI*784.f*T)+.5f*FMath::Sin(2*PI*1568.f*T));
    });
}
void Sound(FCoastBenchSynth& Synth,float Start,ENote Wind,ENote Rill)
{
    if (Wind==ENote::Rustle) Rustle(Synth,Start);
    if (Rill==ENote::Splash) Synth.Note(Start,FCoastNinePuzzle::ESound::Slap);
    if (Rill==ENote::Drip) Drop_(Synth,Start);
    if (Wind==ENote::Rustle && Rill==ENote::Splash) Bell(Synth,Start);
}
}

void ACoastTwentyGarden::Build()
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
    // The lawn, the gravel path with its ten stepping stones, and a ten-mark strip along each edge.
    Box(Root,{0,40,-5},{860,580,10},Grass,0.f,.9f);
    Box(Root,{0,0,.3},{2*FirstStone+70,38,.6},Gravel,0.f,.9f);
    CoastBench::Solid(*this,Root,Tube,{StoneX(0),0,.7},{29,29,1.4},Gold,.4f,.35f);
    Box(Root,{0,WindY,2.5},{2*FirstStone+34,7,5},Timber,0.f,.55f);
    Box(Root,{0,WaterY,2.5},{2*FirstStone+34,7,5},Rock,0.f,.6f);
    for (int K=0;K<10;++K)
    {
        Stone[K]=CoastBench::Solid(*this,Root,Tube,{StoneX(K),0,1.3},{23,23,2.6},Paving,0.f,.8f);
        Box(Root,{StoneX(K),WindY,7.5},{1.3,1.3,6},DarkTimber);
        Leaf[K]=Round(Root,{StoneX(K),WindY,15},{14,5,12},LeafGreen,0.f,.55f);
        CoastBench::Solid(*this,Root,Tube,{StoneX(K),WaterY,6},{10,10,2.4},Brass,.5f,.4f);
        Drop[K]=Round(Root,{StoneX(K),WaterY,12},{11,11,11},Water,.1f,.2f);
    }
    // The meeting marker hangs over the stone where the rustle and the splash fall together.
    Meet=Scene(Root,{StoneX(0),0,34});
    CoastBench::Solid(*this,Meet.Get(),Peak,FVector::ZeroVector,{13,13,15},Gold,.4f,.3f)->SetRelativeRotation(FRotator(180,0,0));
    Round(Meet.Get(),{0,0,11},{6,6,6},Gold,.4f,.3f);
    // The listening lantern steps along the stones while the trail plays.
    Lantern=Scene(Root,{StoneX(0),0,17});
    Round(Lantern.Get(),FVector::ZeroVector,{11,11,11},Cream,0.f,.3f);

    // The wind leaves: a small tree hung with leaf chimes, and the Navigator's recorder beside it.
    CoastBench::Solid(*this,Root,Tube,{222,62,36},{11,11,72},DarkTimber);
    Round(Root,{222,62,100},{92,84,70},Hedge,0.f,.9f);
    Round(Root,{196,52,86},{56,52,46},LeafGreen,0.f,.9f);
    for (int K=0;K<5;++K)
    {
        const double X=188.+13.*K,Z=52.-6.*(K%2)-3.*(K%3);
        CoastBench::Rod(*this,Root,{X,40,Z+5},{X,40,74},.35,Cream);
        Round(Root,{X,40,Z},{9,3,11},K%2 ? Sun : LeafGreen,.2f,.4f);
    }
    // The water rill: a stone trough with a spout.
    Box(Root,{-222,60,10},{78,28,20},Rock,0.f,.6f);
    Box(Root,{-222,60,20.4},{68,18,1},Water,.1f,.15f);
    Box(Root,{-252,60,28},{12,14,36},Rock,0.f,.6f);
    CoastBench::Rod(*this,Root,{-246,60,40},{-234,60,40},1.6,Brass);
    Box(Root,{-233,60,30},{1.6,3,20},Drip,.1f,.15f);
    for (int G=0;G<2;++G)
    {
        // The Navigator's recorder stands inside the path's end, clear of the Ten, with its lamp toward the camera.
        Box(Root,{End(G)*132,54,15},{3.5,3.5,30},DarkTimber);
        Box(Root,{End(G)*132,53,33},{14,8,10},Slate,.3f,.4f);
        Light[G]=Round(Root,{End(G)*132,48,34},{6,3,6},Lamp,0.f,.3f);
    }

    // The hedge behind, its flower bed, and the overlook gate that opens when the trail is walked.
    Box(Root,{0,224,160},{960,14,320},Hedge,0.f,.9f);
    for (double X=-460.;X<460.;X+=58.)
    {
        Round(Root,{X+29,214,150+16*FMath::Sin(X*.045)},{74,26,70},LeafGreen,0.f,.9f);
        Round(Root,{X+58,216,236+14*FMath::Cos(X*.05)},{80,24,74},LeafGreen,0.f,.9f);
    }
    Box(Root,{80,196,5},{300,22,10},DarkTimber);
    for (int K=0;K<12;++K) Round(Root,{-58.+25.*K,196,14+2.*(K%2)},{11,11,10},K%3==0 ? Pink : K%3==1 ? Sun : Cream,0.f,.5f);
    Box(Root,{-150,214,62},{70,2,116},Sky);
    Box(Root,{-150,213,14},{70,2,14},Water);
    for (double S:{-1.,1.}) Box(Root,{-150+S*37,212,64},{6,6,128},DarkTimber);
    Box(Root,{-150,212,130},{84,6,7},DarkTimber);
    for (int G=0;G<2;++G)
    {
        Gate[G]=Scene(Root,{-150+End(G)*34,209,0});
        Box(Gate[G].Get(),{-End(G)*17,0,58},{33,3,112},Timber,0.f,.55f);
        for (double Z:{28.,92.}) Box(Gate[G].Get(),{-End(G)*17,-2,Z},{33,1.2,5},DarkTimber);
    }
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

void ACoastTwentyGarden::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    for (int Id=0;Id<20;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Scale));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,FVector::ZeroVector);
        };
        TwentySkin[Id]=Body(Model(TEXT("Twenty"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        TenSkin[Id]=Body(Model(TEXT("Ten"),FString::Printf(TEXT("Cell%02d"),Twenty::IndexInGroup(Id)+1)));
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* F=Shape(*this,Root,Mesh,FVector::ZeroVector);
        F->SetRelativeScale3D(FVector(Scale));F->SetRelativeRotation(Facing);return F;
    };
    TwentyFace=Face(Model(TEXT("Twenty"),TEXT("Features")));
    for (int G=0;G<2;++G) TenFace[G]=Face(Model(TEXT("Ten"),TEXT("Features")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Twenty's garden needs the prepared Twenty and Ten packages."));
}

void ACoastTwentyGarden::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const int Next=int(P.Split)|(int(P.AtEnd[0])<<1)|(int(P.AtEnd[1])<<2)|(int(bWalking)<<3);
    auto Finish=[&](int Id)
    {
        if (P.Split)
        {
            const int G=Twenty::GroupForCell(Id,true);
            return (P.AtEnd[G] ? EndSpot(G) : WaitSpot(G))+LocalTen(Twenty::IndexInGroup(Id));
        }
        if (!bWalking) return TwentyHome+LocalTwenty(Id);
        // The walk goes out along the ten stones and back, one stone a beat, with a small hop on each.
        const float Step=PlayClock/Beat,Along=Step<10.f ? Step : 20.f-Step;
        return FVector(StoneX(FMath::Clamp(Along-.5f,0.f,9.f)),0,5.*FMath::Abs(FMath::Sin(PI*Step)))+LocalTwenty(Id);
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(P.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<20;++Id) From[Id]=First ? Finish(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.8f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!P.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for (int Id=0;Id<20;++Id)
    {
        const FVector To=Finish(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // Splitting, the cells fly apart; afterwards each Ten, and Twenty, travels as one block.
        if (!From[Id].Equals(To,.5) && T<1.f) At.Z+=FMath::Sin(PI*U)*(bTransition ? 14.+2.*(Id/4) : 16.);
        Units[Id]->SetRelativeLocation(At);
        TwentySkin[Id]->SetVisibility(bJoined);TenSkin[Id]->SetVisibility(!bJoined);
    }
    const bool Swapping=bTransition && T>.025f && T<.96f;
    TwentyFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-LocalTwenty(0));
    TwentyFace->SetVisibility(bJoined && !Swapping);
    for (int G=0;G<2;++G)
    {
        TenFace[G]->SetRelativeLocation(Units[G*2]->GetRelativeLocation()-LocalTen(0));
        TenFace[G]->SetVisibility(!bJoined && !Swapping);
    }
}

void ACoastTwentyGarden::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    PoseCast(Dt);
    const int Now=SoundingStone(),Meeting=P.Meeting();
    const double Time=GetWorld()->GetTimeSeconds();
    for (int S=0;S<2;++S) Slide[S]=First ? 0.f : FMath::FInterpConstantTo(Slide[S],0.f,Dt,3.2f);
    for (int K=0;K<10;++K)
    {
        const ENote Wind=P.Recorded[0] ? Twenty::Wind(K,P.Shift[0]) : ENote::Rest;
        const ENote Rill=P.Recorded[1] ? Twenty::Water(K,P.Shift[1]) : ENote::Rest;
        const bool Lit=Now==K;
        // A token that has just been slid arrives from the neighbouring stone.
        Leaf[K]->SetVisibility(Wind==ENote::Rustle);
        Leaf[K]->SetRelativeLocation({StoneX(K)+Pace*Slide[0],WindY,15+(Lit ? 5. : 0.)});
        CoastDockFinish(Leaf[K].Get(),FLinearColor(LeafGreen),.55f,0.f,Lit ? 1.4f : 0.f);
        Drop[K]->SetVisibility(Rill!=ENote::Rest);
        Drop[K]->SetRelativeLocation({StoneX(K)+Pace*Slide[1],WaterY,(Rill==ENote::Splash ? 13. : 10.5)+(Lit ? 5. : 0.)});
        Drop[K]->SetRelativeScale3D(Rill==ENote::Splash ? FVector(.13) : FVector(.07,.07,.085));
        CoastDockFinish(Drop[K].Get(),FLinearColor(Rill==ENote::Splash ? Water : Drip),.2f,.1f,Lit ? 1.6f : 0.f);
        const bool Met=Meeting==K;
        CoastDockFinish(Stone[K].Get(),FLinearColor(Met ? Gold : Paving),.8f,0.f,Lit ? 1.1f : Met ? .35f : 0.f);
    }
    Meet->SetVisibility(Meeting>=0,true);
    if (Meeting>=0)
    {
        MeetX=First || MeetX==0.f ? StoneX(Meeting) : FMath::FInterpTo(MeetX,StoneX(Meeting),Dt,7.f);
        Meet->SetRelativeLocation({MeetX,0,34+2.*FMath::Sin(Time*4.)});
    }
    Lantern->SetVisibility(Now>=0 && !bWalking,true);
    if (Now>=0) Lantern->SetRelativeLocation({StoneX(Now),0,17+3.*FMath::Abs(FMath::Sin(PI*PlayClock/Beat))});
    for (int G=0;G<2;++G)
    {
        CoastDockFinish(Light[G].Get(),FLinearColor(P.Recorded[G] ? Ready : Lamp),.3f,0.f,P.Recorded[G] ? 1.6f : .5f);
        // The overlook gate swings open toward the garden once Twenty has walked the kept trail.
        const float Open=P.Complete() ? 1.f : 0.f;
        const float Yaw=Gate[G]->GetRelativeRotation().Yaw,Goal=End(G)*-96.f*Open;
        Gate[G]->SetRelativeRotation(FRotator(0,First ? Goal : FMath::FInterpTo(Yaw,Goal,Dt,3.f),0));
    }
}

int ACoastTwentyGarden::SoundingStone() const
{
    if (PlayClock<0.f) return -1;
    const int B=FMath::FloorToInt(PlayClock/Beat);
    if (B<Twenty::Stones) return B;
    return bWalking && B<Twenty::Beats ? Twenty::Beats-1-B : -1;
}

void ACoastTwentyGarden::StopPlaying()
{
    if (Voice) Voice->Stop();
    if (Cue) Cue->Stop();
    PlayClock=-1.f;bWalking=false;
}

void ACoastTwentyGarden::Play(bool Walking)
{
    const int Count=Walking ? Twenty::Beats : Twenty::Stones;
    FCoastBenchSynth Synth(Beat*Count+(Walking ? 1.5f : .8f));
    for (int B=0;B<Count;++B)
    {
        const int K=B<Twenty::Stones ? B : Twenty::Beats-1-B;
        Sound(Synth,B*Beat,Twenty::Wind(K,Puzzle.Shift[0]),Twenty::Water(K,Puzzle.Shift[1]));
    }
    if (Walking) Synth.Chime(Count*Beat);
    Cue->Stop();Voice->Stop();Voice->SetSound(Synth.Wave(this));Voice->Play();
    PlayClock=0.f;PlayLength=Beat*Count+.4f;bWalking=Walking;
}

void ACoastTwentyGarden::Preview(Action A)
{
    FCoastBenchSynth Synth(1.6f);
    switch (A)
    {
    case Action::Regroup: Synth.Clasp(0.f,330.f); break;
    case Action::LeavesEnd: case Action::RillEnd: Synth.Clasp(0.f,262.f); break;
    // The recorder clicks on and catches one turn of the voice.
    case Action::RecordWind: Synth.Tick(0.f,.9f);Rustle(Synth,.2f);Rustle(Synth,.2f+2*Beat); break;
    case Action::RecordWater:
        Synth.Tick(0.f,.9f);Synth.Note(.2f,FCoastNinePuzzle::ESound::Slap);Drop_(Synth,.2f+Beat);Drop_(Synth,.2f+3*Beat);
        break;
    case Action::SlideWind: case Action::SlideWaterLater: case Action::SlideWaterEarlier:
        Synth.Tick(0.f,.6f);Synth.Clasp(.06f,220.f);
        if (Puzzle.Aligned()) Bell(Synth,.3f);
        // The pattern moves one stone along its strip.
        Slide[A==Action::SlideWind ? 0 : 1]=A==Action::SlideWaterEarlier ? -1.f : 1.f;
        break;
    case Action::Keep: Synth.Clasp(0.f,392.f);Synth.Clasp(.12f,523.f);Synth.Chime(.3f); break;
    default: return;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
