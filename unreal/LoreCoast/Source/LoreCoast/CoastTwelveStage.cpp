#include "CoastTwelveCrane.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "CoastPhraseTray.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace CoastBench;
using Twelve=FCoastTwelvePuzzle;
using Action=FCoastTwelvePuzzle::EAction;

namespace
{
// The crane's pivot height, the beam tips and the far plinths, in toy-scale centimetres.
constexpr double Pivot=150., Tip=142., FarY=240., FacadeY=310., PlinthTop=34., CrateH=50., Plank=7.;
const FColor Stone(198,186,160),Slab(112,116,112),Wet(78,92,86),Steel(86,92,98),Rust(150,92,58),Timber(184,134,90),
    DarkTimber(122,84,56),Crane(226,178,58),Brass(188,143,80),Gold(232,182,74),Glass(206,228,232),Sky(196,222,236),
    Water(52,128,168),Plaster(226,214,190),Teal(34,94,89),Moss(92,116,84),Brick(176,104,78),Pane(40,58,66),Granite(146,140,128);

double MarkX(int Mark) { return 30.+16.*(Mark-1); }
double Side(int Arm) { return Arm ? -1. : 1.; }
// Cells count up the columns from the bottom row; even cells stand on the left (+X, screen left).
FVector Local(int Id) { return FVector((Id%2 ? -40. : 40.)*Scale,0,(76.+80.*(Id/2))*Scale); }
FQuat Lean(float Degrees) { return FQuat(FVector::YAxisVector,FMath::DegreesToRadians(Degrees)); }
// Twelve waits beside the mast, clear of the dial; each Six waits in front of her crate.
const FVector TwelveFloor(70,-55,0), SixFloor[2]={FVector(125,-55,0),FVector(-125,-55,0)};
}

FVector ACoastTwelveCrane::BeamPoint(double ArmX,double Up) const
{
    return FVector(0,CraneY,Pivot)+Lean(Tilt).RotateVector(FVector(ArmX,0,Up));
}

void ACoastTwelveCrane::Build()
{
    auto* Root=GetRootComponent();
    auto* Cube=BasicShape(TEXT("Cube"));auto* Tube=BasicShape(TEXT("Cylinder"));auto* Ball=BasicShape(TEXT("Sphere"));
    auto Box=[&](USceneComponent* P,FVector At,FVector Size,FColor Color,float Metal=0.f,float Rough=.6f)
    {
        return CoastBench::Solid(*this,P,Cube,At,Size,Color,Metal,Rough);
    };
    auto Scene=[&](USceneComponent* P,FVector At)
    {
        auto* C=Part<USceneComponent>(*this,P);C->SetRelativeLocation(At);return C;
    };
    // The near apron, the dry bay floor with its rails, the quay walls and the tide line.
    Box(Root,{0,-110,-5},{520,120,10},Stone);
    Box(Root,{0,130,-6},{460,360,10},Slab,0.f,.82f);
    Box(Root,{0,130,-.6},{14,360,1},Wet,0.f,.9f);
    for (double X:{-40.,40.}) Box(Root,{X,130,1.5},{5,360,3},Steel,.7f,.38f);
    for (double Y=-40.;Y<=FacadeY-20.;Y+=22.) Box(Root,{0,Y,.4},{96,7,.8},DarkTimber);
    for (double S:{-1.,1.})
    {
        Box(Root,{S*236,70,110},{16,480,220},Granite,0.f,.78f);
        for (double Z:{55.,110.,165.}) Box(Root,{S*227.5,70,Z},{1,480,1.5},Slab,0.f,.9f);
        Box(Root,{S*236,70,223},{22,484,6},Plaster);
        Box(Root,{S*228,130,96},{1,340,7},Moss,0.f,.9f);
        // Iron mooring rings, from the days the bay held water.
        for (double Y:{20.,150.,260.})
            CoastBench::Rod(*this,Root,{S*227,Y,80},{S*227,Y,96},2.,Rust);
    }
    // The warehouse front across the far quay: brick over a stone base, a row of tall windows,
    // a hoist beam over the loading gate, and the harbor beyond the gate.
    for (double S:{-1.,1.})
    {
        Box(Root,{S*260,FacadeY,20},{400,16,40},Stone);
        Box(Root,{S*260,FacadeY,180},{400,16,280},Brick,0.f,.8f);
        for (double X:{150.,280.,410.})
        {
            Box(Root,{S*X,FacadeY-9,215},{62,3,86},Teal,.1f,.45f);
            Box(Root,{S*X,FacadeY-11,215},{52,2,76},Pane,.3f,.15f);
            Box(Root,{S*X,FacadeY-12,215},{4,2,76},Teal,.1f,.45f);
            Box(Root,{S*X,FacadeY-13,168},{70,8,5},Stone);
        }
    }
    Box(Root,{0,FacadeY,225},{120,16,190},Brick,0.f,.8f);
    Box(Root,{0,FacadeY-6,136},{132,10,10},Stone);
    Box(Root,{0,FacadeY,326},{940,26,12},Plaster);
    CoastBench::Rod(*this,Root,{0,FacadeY-8,280},{0,FacadeY-70,280},5.,DarkTimber);
    CoastBench::Solid(*this,Root,Tube,{0,FacadeY-66,270},{14,14,4},Steel,.6f,.4f)->SetRelativeRotation(FRotator(0,0,90));
    CoastBench::Rod(*this,Root,{0,FacadeY-66,262},{0,FacadeY-66,214},.8,FColor(171,137,92));
    Box(Root,{0,FacadeY+80,170},{240,4,340},Sky);
    Box(Root,{0,FacadeY+75,40},{240,4,40},Water);
    for (int G=0;G<2;++G)
    {
        auto* Hinge=Scene(Root,{Side(G)*60,FacadeY-6,0});
        Box(Hinge,{-Side(G)*30,0,65},{60,6,130},Teal,.1f,.45f);
        for (double Z:{25.,105.}) Box(Hinge,{-Side(G)*30,-3.6,Z},{54,1.5,5},Brass,.5f,.4f);
        Gate[G]=Hinge;
        Box(Root,{Side(G)*Tip,FarY,PlinthTop*.5},{66,58,PlinthTop},Stone,0.f,.5f);
        Box(Root,{Side(G)*Tip,FarY-29.5,PlinthTop*.6},{30,1.5,8},Brass,.55f,.35f);
    }
    // Near-apron details: a bollard and a coil of rope.
    CoastBench::Solid(*this,Root,Tube,{180,-150,18},{20,20,36},Steel,.4f,.5f);
    CoastBench::Solid(*this,Root,Ball,{180,-150,36},{24,24,14},Steel,.4f,.5f);
    CoastBench::Solid(*this,Root,Tube,{-185,-140,4},{44,44,8},FColor(171,137,92));

    // The hand-crane: a yellow carriage on the rails, a mast, and a balance beam with two arms.
    Carriage=Scene(Root,FVector::ZeroVector);
    auto* Car=Carriage.Get();
    Box(Car,{0,0,18},{112,62,16},Crane,.2f,.45f);
    for (double X:{-40.,40.}) for (double Y:{-22.,22.})
    {
        auto* W=CoastBench::Solid(*this,Car,Tube,{X,Y,9},{18,18,7},Steel,.6f,.4f);
        W->SetRelativeRotation(FRotator(90,0,0));
    }
    Box(Car,{0,0,(26.+Pivot-8.)*.5},{14,14,Pivot-34.},Crane,.2f,.45f);
    Box(Car,{0,0,Pivot-10},{22,22,8},Steel,.6f,.4f);
    // The balance dial on the mast: a needle that leans with the beam, gold at level.
    auto* Dial=CoastBench::Solid(*this,Car,Tube,{0,-8,104},{34,34,2},Plaster);
    Dial->SetRelativeRotation(FRotator(0,0,90));
    Box(Car,{0,-9.5,119},{2,1,4},Gold,.4f,.3f);
    Needle=Scene(Car,{0,-10.5,104});
    Box(Needle.Get(),{0,0,7},{1.6,1,14},FColor(170,38,40),.1f,.4f);
    // The handwheel: six spokes on a rim of twelve, turned by the player.
    Box(Car,{-46,-30,34},{26,6,6},Steel,.6f,.4f);
    Wheel=Scene(Car,{-60,-36,40});
    for (int K=0;K<12;++K)
    {
        const double A=2*PI*K/12,B=2*PI*(K+1)/12;
        CoastBench::Rod(*this,Wheel.Get(),{19*FMath::Cos(A),0,19*FMath::Sin(A)},{19*FMath::Cos(B),0,19*FMath::Sin(B)},2.2,Steel);
    }
    for (int K=0;K<6;++K)
        CoastBench::Rod(*this,Wheel.Get(),FVector::ZeroVector,{18*FMath::Cos(2*PI*K/6),0,18*FMath::Sin(2*PI*K/6)},1.5,Steel);
    CoastBench::Solid(*this,Wheel.Get(),Ball,FVector::ZeroVector,{9,9,9},Brass,.55f,.35f);
    CoastBench::Rod(*this,Wheel.Get(),{0,0,19},{0,-9,19},2.4,Timber);

    Beam=Scene(Car,{0,0,Pivot});
    auto* Bar=Beam.Get();
    Box(Bar,FVector::ZeroVector,{2*Tip+10,14,10},DarkTimber);
    Box(Bar,{0,0,Plank-1.5},{2*Tip,26,3},Timber,0.f,.5f);
    CoastBench::Solid(*this,Bar,Tube,{0,0,0},{14,14,20},Brass,.55f,.35f)->SetRelativeRotation(FRotator(0,0,90));
    for (int Arm=0;Arm<2;++Arm)
    {
        // Six brass marks along each arm, counted out from the mast.
        for (int M=1;M<=6;++M)
            Stud[Arm][M-1]=Box(Bar,{Side(Arm)*MarkX(M),-13.6,Plank-1.},{5,1.6,5},Brass,.55f,.35f);
        Box(Bar,{Side(Arm)*Tip,0,-8},{8,8,10},Steel,.6f,.4f);
        Rope[Arm]=CoastBench::Solid(*this,Root,Tube,FVector::ZeroVector,{2,2,100},FColor(171,137,92));
        Hook[Arm]=CoastBench::Solid(*this,Root,Cube,FVector::ZeroVector,{7,5,6},Steel,.6f,.4f);
        // An empty display crate: timber edges around glass sides.
        Crate[Arm]=Scene(Root,FVector::ZeroVector);
        auto* C=Crate[Arm].Get();
        Box(C,{0,0,2},{56,48,4},Timber);
        Box(C,{0,0,CrateH-2},{56,48,4},Timber);
        for (double X:{-26.,26.}) for (double Y:{-22.,22.}) Box(C,{X,Y,CrateH*.5},{4,4,CrateH},DarkTimber);
        Box(C,{0,-23,CrateH*.5},{48,1,CrateH-8},Glass,.3f,.08f);
        Box(C,{0,23,CrateH*.5},{48,1,CrateH-8},Glass,.3f,.08f);
        for (double X:{-27.,27.}) Box(C,{X,0,CrateH*.5},{1,40,CrateH-8},Glass,.3f,.08f);
        Box(C,{0,0,CrateH+2},{10,4,4},Steel,.6f,.4f);
    }
    auto Light=[&](FVector At,float Lumens,FColor Tint,float Radius)
    {
        auto* L=Part<UPointLightComponent>(*this,Root);L->SetRelativeLocation(At);
        L->IntensityUnits=ELightUnits::Lumens;L->SetIntensity(Lumens);L->SetAttenuationRadius(900.f);
        L->SetLightColor(Tint);L->SetSourceRadius(Radius);L->SetCastShadows(false);
    };
    Light({0,-160,320},210.f,FColor(255,232,200),70.f);
    Light({-200,60,240},70.f,FColor(196,222,240),80.f);
    Light({200,60,240},70.f,FColor(196,222,240),80.f);
    Light({0,200,240},90.f,FColor(255,226,190),60.f);
}

void ACoastTwelveCrane::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    Facing=FRotator(0,Yaw,0).Quaternion();
    auto* SixCell=Model(TEXT("Six"),TEXT("Case_Cell"));
    for (int Id=0;Id<12;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Scale));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,FVector::ZeroVector);
        };
        TwelveSkin[Id]=Body(Model(TEXT("Twelve"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        SixSkin[Id]=Body(SixCell);
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* C=Shape(*this,Root,Mesh,FVector::ZeroVector);
        C->SetRelativeScale3D(FVector(Scale));C->SetRelativeRotation(Facing);return C;
    };
    TwelveFace=Face(Model(TEXT("Twelve"),TEXT("Features")));
    for (int G=0;G<2;++G) SixFace[G]=Face(Model(TEXT("Six"),TEXT("Case_Features")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Twelve's loading bay needs the prepared Twelve and Six packages."));
}

void ACoastTwelveCrane::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const int Next=int(P.Split)|(int(P.Seated[0])<<1)|(int(P.Seated[1])<<2)|(P.Mark[0]<<3)|(P.Mark[1]<<6);
    auto Riding=[&](int G){return P.Split && P.Seated[G];};
    auto Origin=[&](int G)
    {
        return Riding(G) ? BeamPoint(Side(G)*MarkX(P.Mark[G]),Plank) : SixFloor[G];
    };
    auto Turn=[&](int Id){return P.Split && Riding(Twelve::GroupForCell(Id,true)) ? Lean(Tilt)*Facing : Facing;};
    auto End=[&](int Id)
    {
        if (!P.Split) return TwelveFloor+Local(Id);
        const int G=Twelve::GroupForCell(Id,true),K=Twelve::IndexInGroup(Id);
        return Origin(G)+(Riding(G) ? Lean(Tilt) : FQuat::Identity).RotateVector(Local(K));
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(P.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<12;++Id)
        {
            From[Id]=First ? End(Id) : Units[Id]->GetRelativeLocation();
            FromTurn[Id]=First ? Turn(Id) : Units[Id]->GetRelativeRotation().Quaternion();
        }
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.85f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!P.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for (int Id=0;Id<12;++Id)
    {
        const FVector To=End(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // Splitting, the cells fly apart; afterwards each Six hops as one countable block, onto the beam or along it.
        if (!From[Id].Equals(To,.5) && T<1.f) At.Z+=FMath::Sin(PI*U)*(bTransition ? 22.+2.*(Id%6) : 18.);
        Units[Id]->SetRelativeLocationAndRotation(At,FQuat::Slerp(FromTurn[Id],Turn(Id),U));
        TwelveSkin[Id]->SetVisibility(bJoined);SixSkin[Id]->SetVisibility(!bJoined);
    }
    const bool Swapping=bTransition && T>.025f && T<.96f;
    TwelveFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-Local(0));
    TwelveFace->SetVisibility(!Swapping && bJoined);
    for (int G=0;G<2;++G)
    {
        // A Six's floor is her lowest cell less its own offset, leaning with the beam when she rides it.
        const FQuat Q=Units[G*6]->GetRelativeRotation().Quaternion();
        SixFace[G]->SetRelativeLocationAndRotation(Units[G*6]->GetRelativeLocation()-(Q*Facing.Inverse()).RotateVector(Local(0)),Q);
        SixFace[G]->SetVisibility(!Swapping && !bJoined);
    }
}

void ACoastTwelveCrane::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    const float Target=12.f*FMath::Tanh(P.Torque()/14.f);
    Tilt=First ? Target : Tilt+(Target-Tilt)*FMath::Min(1.f,Dt*3.5f);
    const float Goal=P.Far ? FarY : 0.f;
    const float Was=CraneY;
    CraneY=First ? Goal : FMath::FInterpConstantTo(CraneY,Goal,Dt,FarY/2.4f);
    WheelTurn+=(CraneY-Was)*2.4f;
    const bool Carrying=!P.Delivered || Drop<1.f;
    const float Lift=(!P.Delivered && P.CanRoll()) ? 1.f : 0.f;
    Hoist=First ? Lift : Hoist+(Lift-Hoist)*FMath::Min(1.f,Dt*3.f);
    if (Drop<1.f) Drop=FMath::Min(1.f,Drop+Dt/1.2f);
    PoseCast(Dt);
    Carriage->SetRelativeLocation({0,CraneY,0});
    Beam->SetRelativeRotation(Lean(Tilt));
    Wheel->SetRelativeRotation(FQuat(FVector::YAxisVector,FMath::DegreesToRadians(WheelTurn)));
    Needle->SetRelativeRotation(Lean(2.5f*Tilt));
    for (int Arm=0;Arm<2;++Arm)
    {
        const FVector TipAt=BeamPoint(Side(Arm)*Tip,-13);
        // Before the release each crate hangs from its tip, resting on whatever is below when the rope is slack.
        const bool OverPlinth=FMath::Abs(TipAt.Y-FarY)<30.;
        const double Ground=OverPlinth ? PlinthTop : 0.;
        // Slack, a level beam sets each crate on the floor; hoisted, the crates ride 46 cm up, clear of the plinths.
        const double Slack=Pivot-13.-CrateH-5.,Line=FMath::Lerp(Slack,Slack-46.,double(Hoist));
        const double Bottom=FMath::Max(Ground,TipAt.Z-Line-CrateH-5.);
        FVector CrateAt(TipAt.X,TipAt.Y,Bottom);
        if (P.Delivered)
        {
            const float Fall=FMath::SmoothStep(0.f,1.f,FMath::Min(1.f,Drop/.6f));
            CrateAt=FVector(Side(Arm)*Tip,FarY,FMath::Lerp(Bottom,PlinthTop,double(Fall)));
        }
        Crate[Arm]->SetRelativeLocation(CrateAt);
        // The rope runs from the tip to the crate's ring, or to a free hook once the crate is let go.
        const float Free=P.Delivered ? FMath::Clamp((Drop-.6f)/.4f,0.f,1.f) : 0.f;
        const double HookZ=FMath::Lerp(CrateAt.Z+CrateH+5.,TipAt.Z-22.,double(Free));
        const double Length=FMath::Max(2.,TipAt.Z-HookZ);
        Rope[Arm]->SetRelativeLocation({TipAt.X,TipAt.Y,TipAt.Z-Length*.5});
        Rope[Arm]->SetRelativeScale3D({.02,.02,Length/100.});
        Hook[Arm]->SetRelativeLocation({TipAt.X,TipAt.Y,HookZ});
        for (int M=1;M<=6;++M)
        {
            const bool Here=P.Split && P.Seated[Arm] && P.Mark[Arm]==M;
            CoastDockFinish(Stud[Arm][M-1].Get(),FLinearColor(Here ? Gold : Brass),.35f,.55f,Here ? 1.4f : 0.f);
        }
        const float Open=P.Delivered ? (Carrying ? FMath::Clamp(Drop,0.f,1.f) : 1.f) : 0.f;
        Gate[Arm]->SetRelativeRotation(FRotator(0,Side(Arm)*-78.*Open,0));
    }
}

void ACoastTwelveCrane::Sound(Action A,bool Discovery)
{
    const bool Crossing=A==Action::Crank;
    FCoastBenchSynth Synth(Crossing ? 2.8f : A==Action::Release ? 2.2f : .9f);
    switch (A)
    {
    case Action::Regroup: Synth.Clasp(0.f,330.f); break;
    case Action::LeftArm: case Action::RightArm:
        Synth.Clasp(0.f,262.f);
        // The beam's pin creaks as the load changes.
        Synth.Add(.12f,.5f,[&](float T,int At){return .5f*FMath::Exp(-T*7.f)*Synth.Low[At]*(.5f+.5f*FMath::Sin(2*PI*(62.f+40.f*T)*T));});
        break;
    case Action::LeftOut: case Action::LeftIn: case Action::RightIn: case Action::RightOut:
        Synth.Tick(0.f,.6f);Synth.Clasp(.06f,220.f);
        if (Discovery) Synth.Clasp(.3f,523.f);
        break;
    case Action::Crank:
        // The handwheel's pawl clicks over its teeth while the carriage rumbles along the rails.
        for (int K=0;K<18;++K) Synth.Tick(K*.135f,.75f);
        Synth.Add(0.f,2.5f,[&](float T,int At){return .9f*Synth.Low[At]*FMath::Min(1.f,T/.3f)*FMath::Min(1.f,(2.5f-T)/.4f);});
        break;
    case Action::Release:
        Synth.Clasp(0.f,147.f);Synth.Clasp(.55f,110.f);Synth.Chime(.9f);
        break;
    default: return;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
