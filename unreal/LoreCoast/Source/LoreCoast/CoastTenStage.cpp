#include "CoastTenWindows.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace CoastBench;
using Ten=FCoastTenPuzzle;
using Action=FCoastTenPuzzle::EAction;
using ENote=FCoastNinePuzzle::ESound;

namespace
{
constexpr double TableTop=72., TrayY=8., FiveY=33., WallY=100.;
constexpr double WindowX[2]={100.,-100.};
constexpr float Beat=.46f;
const FColor Timber(184,134,90),DarkTimber(122,84,56),Brass(188,143,80),Teal(34,94,89),Stone(198,186,160),
    Felt(38,58,61),Gold(232,182,74),Slate(54,63,72),Sky(196,222,236),Water(52,128,168),Plaster(226,214,190);
const FLinearColor FiveCyan(FColor(92,207,234));

double SlotX(int Window,int K) { return WindowX[Window]+(2-K)*Cell; }
// Ten's columns: even cells on the left (+X, screen left), odd cells on the right.
FVector LocalTen(int Id) { return FVector((Id%2 ? -40. : 40.)*Scale,0,(76.+80.*(Id/2))*Scale); }
// The two Fives wait side by side in the gap between the sills, a hand's width apart.
const FVector TenFloor(0,30,0), FiveFloor[2]={FVector(12.5,30,0),FVector(-12.5,30,0)};
}

void ACoastTenWindows::Build()
{
    auto* Root=GetRootComponent();
    auto* Cube=BasicShape(TEXT("Cube"));auto* Tube=BasicShape(TEXT("Cylinder"));
    auto* Ball=BasicShape(TEXT("Sphere"));auto* Horn=BasicShape(TEXT("Cone"));
    auto Box=[&](USceneComponent* P,FVector At,FVector Size,FColor Color,float Metal=0.f,float Rough=.56f)
    {
        return CoastBench::Solid(*this,P,Cube,At,Size,Color,Metal,Rough);
    };
    // Plaster wall with two window openings, the harbor beyond each one.
    Box(Root,{0,20,-5},{580,300,10},Stone);
    Box(Root,{0,WallY,65},{580,14,130},Plaster);
    Box(Root,{0,WallY,262},{580,14,84},Plaster);
    for (double X:{-222.5,0.,222.5}) Box(Root,{X,WallY,175},{X==0. ? 70. : 135.,14,90},Plaster);
    for (int W=0;W<2;++W)
    {
        const double X=WindowX[W];
        // A painted distance: sky, the far quay and the water between the windows.
        Box(Root,{X,WallY+40,200},{150,4,52},Sky);
        Box(Root,{X,WallY+38,172},{150,4,8},Stone);
        Box(Root,{X,WallY+36,149},{150,4,40},Water);
        for (int J=0;J<3;++J) Box(Root,{X-40.+J*40.,WallY+30,158.+J*4.},{24,3,1.5},FColor(222,240,246));
        auto* Frame=Box(Root,{X,WallY-9,222},{142,8,8},Teal,.1f,.4f);
        Sash[W]=Frame;
        Box(Root,{X,WallY-9,128},{142,8,8},Teal,.1f,.4f);
        for (double Side:{-67.,67.}) Box(Root,{X+Side,WallY-9,175},{8,8,102},Teal,.1f,.4f);
        Box(Root,{X,WallY-9,175},{4,4,92},Teal,.1f,.4f);
        // A brass listening horn above each window.
        auto* Bell=CoastBench::Solid(*this,Root,Horn,{X,WallY-28,246},{34,34,42},Brass,.62f,.34f);
        Bell->SetRelativeRotation(FRotator(-90.,0,0));
        // The sill bench and its phrase tray, one cup for each of a Five's cells.
        Box(Root,{X,28,TableTop-3},{156,72,6},Timber,0.f,.5f);
        Box(Root,{X,-7,TableTop-7},{156,4,10},DarkTimber);
        for (double LX:{-70.,70.}) for (double Y:{2.,56.})
            Box(Root,{X+LX,Y,(TableTop-6.)*.5},{7,7,TableTop-6.},DarkTimber);
        Box(Root,{X,TrayY,TableTop+1},{5*Cell+12,20,2},Felt);
        Trays[W].Build(*this,Root,{SlotX(W,0),TrayY,TableTop},{-Cell,0,0});
        for (int K=0;K<5;++K)
            Lamp[W*5+K]=CoastBench::Solid(*this,Root,Ball,{SlotX(W,K),-9.5,TableTop-7},{5.5,3,5.5},Slate,0.f,.3f);
    }
    Marker=CoastBench::Solid(*this,Root,Horn,{0,TrayY,TableTop+24},{6,6,8},Gold,.4f,.3f);
    Marker->SetRelativeRotation(FRotator(180,0,0));
    auto Light=[&](FVector At,float Lumens,FColor Tint,float Radius)
    {
        auto* L=Part<UPointLightComponent>(*this,Root);L->SetRelativeLocation(At);
        L->IntensityUnits=ELightUnits::Lumens;L->SetIntensity(Lumens);L->SetAttenuationRadius(640.f);
        L->SetLightColor(Tint);L->SetSourceRadius(Radius);L->SetCastShadows(false);
    };
    Light({0,-80,250},84.f,FColor(255,226,190),44.f);
    Light({-180,-150,170},30.f,FColor(196,222,240),60.f);
    Light({180,-150,170},30.f,FColor(196,222,240),60.f);
    (void)Tube;
}

void ACoastTenWindows::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    Facing=FRotator(0,Yaw,0).Quaternion();
    auto* FiveCell=Model(TEXT("Five"),TEXT("Study01_Cell"));
    for (int Id=0;Id<10;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Scale));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,Mesh ? -Mesh->GetBoundingBox().GetCenter() : FVector::ZeroVector);
        };
        TenSkin[Id]=Body(Model(TEXT("Ten"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        FiveSkin[Id]=Body(FiveCell);
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* C=Shape(*this,Root,Mesh,FVector::ZeroVector);
        C->SetRelativeScale3D(FVector(Scale));C->SetRelativeRotation(Facing);return C;
    };
    TenFace=Face(Model(TEXT("Ten"),TEXT("Features")));
    for (int W=0;W<2;++W)
    {
        Standing[W][0]=Face(Model(TEXT("Five"),TEXT("Study01_StationaryFeatures")));
        Standing[W][1]=Face(Model(TEXT("Five"),TEXT("Study01_RaisedGlove")));
        Lying[W]=Face(Model(TEXT("Five"),TEXT("CaseBrace")));
    }
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Ten's duet corner needs the prepared Ten and Five packages."));
}

void ACoastTenWindows::PoseCast(float Dt)
{
    const int Next=int(Puzzle.Split)|(int(Puzzle.AtWindow[0])<<1)|(int(Puzzle.AtWindow[1])<<2);
    auto End=[&](int Id)
    {
        if (!Puzzle.Split) return TenFloor+LocalTen(Id);
        const int W=Ten::GroupForCell(Id,true),K=Ten::IndexInGroup(Id);
        if (Puzzle.AtWindow[W]) return FVector(SlotX(W,K),FiveY,TableTop+Cell*.5);
        return FiveFloor[W]+FVector(0,0,(78.+80.*K)*Scale);
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(Puzzle.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<10;++Id) From[Id]=First ? End(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.8f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!Puzzle.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for (int Id=0;Id<10;++Id)
    {
        const FVector To=End(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // Each Five travels as one countable column; the cells lift clear of the sill.
        if (!From[Id].Equals(To,.5)) At.Z+=FMath::Sin(PI*U)*(14.+2.*(Id/2));
        if (bJoined && bTenPlaying && PlayClock>=0.f)
            At.Z+=1.6*FMath::Max(0.f,FMath::Sin(2.f*PI*PlayClock/Beat));
        Units[Id]->SetRelativeLocation(At);
        TenSkin[Id]->SetVisibility(bJoined);FiveSkin[Id]->SetVisibility(!bJoined);
    }
    const bool Settled=T<.025f || T>.96f;
    TenFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-LocalTen(0));
    TenFace->SetVisibility(Settled && bJoined);
    for (int W=0;W<2;++W)
    {
        // Five W is Ten's column W: cells W, W+2, ... W+8. Her lowest cell stands on the floor;
        // lying, her middle cell (W+4) carries the face.
        const bool Lie=Puzzle.Split && Puzzle.AtWindow[W];
        for (auto& Piece:Standing[W])
        {
            Piece->SetRelativeLocation(Units[W]->GetRelativeLocation()-FVector(0,0,78.*Scale));
            Piece->SetVisibility(Settled && !bJoined && !Lie);
        }
        Lying[W]->SetRelativeLocation(Units[W+4]->GetRelativeLocation()-FVector(0,0,78.*Scale));
        Lying[W]->SetVisibility(Settled && !bJoined && Lie);
    }
}

void ACoastTenWindows::Draw(float Dt)
{
    PoseCast(Dt);
    const int Now=SoundingBeat();
    const auto& Shown=PlayClock>=0.f ? Sounding : Puzzle.Verse;
    for (int W=0;W<2;++W)
    {
        const bool Open=Puzzle.Split && Puzzle.AtWindow[W];
        Trays[W].Show(Shown[W],Now>=0 && Now/5==W ? Now%5 : -1,Open);
        // The window being written glows at its frame.
        const bool Writing=Puzzle.BothWindows() && Puzzle.Window==W && PlayClock<0.f;
        CoastDockFinish(Sash[W].Get(),FLinearColor(Writing ? FColor(230,190,96) : Teal),.4f,.1f,Writing ? .45f : 0.f);
        for (int K=0;K<5;++K)
        {
            const ENote S=Shown[W][K];
            const bool Lit=Now==W*5+K;
            const bool Crewed=Open || bJoined;
            const FLinearColor Base=S==ENote::Rest ? FiveCyan*.35f : SoundColor(S);
            CoastDockFinish(Lamp[W*5+K].Get(),Crewed ? Base : FLinearColor(Slate),.3f,0.f,
                Lit ? (S==ENote::Rest ? .6f : 3.2f) : (Crewed ? .22f : 0.f));
        }
    }
    const bool Choosing=Puzzle.Split && Puzzle.AtWindow[Puzzle.Window] && PlayClock<0.f;
    Marker->SetVisibility(Choosing);
    if (Choosing)
        Marker->SetRelativeLocation({SlotX(Puzzle.Window,Puzzle.Cursor),TrayY,TableTop+26+1.5*FMath::Sin(GetWorld()->GetTimeSeconds()*4.)});
}

int ACoastTenWindows::SoundingBeat() const
{
    if (PlayClock<0.f) return -1;
    const int B=FMath::FloorToInt(PlayClock/Beat);
    return B<Ten::Beats ? B : -1;
}

void ACoastTenWindows::StopPlaying()
{
    if (Voice) Voice->Stop();
    if (Cue) Cue->Stop();
    PlayClock=-1.f;bTenPlaying=false;
}

void ACoastTenWindows::Play(const std::array<FCoastTenPuzzle::FPhrase,2>& Verses,bool WithTen)
{
    FCoastBenchSynth Synth(Beat*Ten::Beats+(WithTen ? 1.4f : .7f));
    for (int B=0;B<Ten::Beats;++B)
    {
        const ENote S=Ten::BeatSound(Verses,B);
        if (S!=ENote::Rest) Synth.Note(B*Beat,S);
    }
    if (WithTen) Synth.Chime(Ten::Beats*Beat);
    Cue->Stop();Voice->Stop();Voice->SetSound(Synth.Wave(this));Voice->Play();
    Sounding=Verses;PlayClock=0.f;PlayLength=Beat*Ten::Beats+.35f;bTenPlaying=WithTen;
}

void ACoastTenWindows::Preview(FCoastTenPuzzle::EAction A)
{
    FCoastBenchSynth Synth(.5f);
    switch (A)
    {
    case Action::Knock: case Action::Slap: case Action::Reply: case Action::Rest: Synth.Note(0.f,Ten::SoundFor(A)); break;
    case Action::Previous: case Action::Next: Synth.Tick(0.f,.55f); break;
    case Action::Call: Synth.Clasp(0.f,392.f); Synth.Clasp(.14f,294.f); break;
    case Action::NearFive: case Action::FarFive: case Action::Regroup: Synth.Clasp(0.f,A==Action::Regroup ? 330.f : 262.f); break;
    case Action::Keep: Synth.Clasp(0.f,392.f); Synth.Clasp(.12f,523.f); break;
    default: return;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
