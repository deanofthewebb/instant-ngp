#include "CoastTwentyFivePanel.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "CoastPhraseTray.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace CoastBench;
using TwentyFive=FCoastTwentyFivePuzzle;
using Action=FCoastTwentyFivePuzzle::EAction;
using ENote=FCoastTwentyFivePuzzle::ESound;

namespace
{
// The story panel stands on the right (-X) beside the inlet path, and its rows line up with the friends' rows.
// The chart table with the four piles of tiles stands in front of Twenty on the left.
constexpr double FrameX=-80., FrameY=96., TableTop=26.6, HeapY=-29.;
constexpr float Beat=.72f;
const FColor Quay(206,198,178),Gravel(196,186,160),Timber(184,134,90),DarkTimber(122,84,56),Rock(190,184,168),Brass(188,143,80),
    Gold(232,182,74),Slate(54,63,72),Sky(196,222,236),Sea(70,140,190),Headland(96,140,104),Cream(240,232,212),Paper(244,230,196),
    Ink(40,44,58),Night(30,38,66),Dusk(126,138,160),Red(206,52,48);
// One colour for each row of the panel, so every row reads as one strip of the story.
const FColor Strip[5]={FColor(86,150,196),FColor(236,172,104),FColor(120,176,112),FColor(226,120,110),FColor(150,130,190)};

const FVector Home(58,62,0), TwentyRack(98,62,0), FiveSpot(8,62,0);
// Twenty-Five's five columns from the left (+X): four of Twenty's, then Five's.
FVector Local(int Id) { return FVector((2-Id%5)*80.*Scale,0,(76.+80.*(Id/5))*Scale); }
FVector LocalTwenty(int K) { return FVector((1.5-K%4)*80.*Scale,0,(76.+80.*(K/4))*Scale); }
FVector LocalFive(int K) { return FVector(0,0,(78.+80.*K)*Scale); }
// The centre of a place on the panel: rows count from the top, columns from the left.
FVector Place(int Row,int Column) { return FVector(FrameX+(2-Column)*Cell,FrameY,(76.+80.*(4-Row))*Scale); }
// A lot waits on the chart table as a pile of five in front of one column of Twenty, the top row's tile on top.
FVector Heap(int Lot,int Row) { return FVector(TwentyRack.X+(1.5-Lot)*Cell,HeapY,TableTop+.7+1.5*(4-Row)); }
}

void ACoastTwentyFivePanel::Build()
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
    // The quay beside the inlet: paving, the gravel inlet path on the right, a low wall, and the view across the water.
    Box(Root,{0,40,-5},{920,620,10},Quay,0.f,.85f);
    Box(Root,{-180,40,.3},{56,620,.6},Gravel,0.f,.9f);
    Box(Root,{40,160,14},{380,8,28},Rock,0.f,.6f);
    Box(Root,{40,160,29.5},{384,12,3},Cream);
    Box(Root,{0,246,170},{1000,6,340},Sky);
    Box(Root,{0,242,40},{1000,6,80},Sea,.1f,.3f);
    Box(Root,{190,239,88},{420,6,18},Headland,0.f,.9f);
    Box(Root,{320,237,112},{9,4,34},Cream);
    Box(Root,{320,236,131},{11,4,6},Red);

    // The inlet chart table: the chart of the inlet, a compass, and four piles of five story tiles.
    Box(Root,{TwentyRack.X,HeapY,TableTop-2.6},{116,50,4},Timber,0.f,.5f);
    for (double X:{-52.,52.}) for (double Y:{-20.,20.})
        Box(Root,{TwentyRack.X+X,HeapY+Y,(TableTop-4.6)*.5},{6,6,TableTop-4.6},DarkTimber);
    Box(Root,{TwentyRack.X,HeapY,TableTop-.3},{108,44,.6},Paper,0.f,.8f);
    Box(Root,{TwentyRack.X,HeapY+19,TableTop+.1},{100,1.2,.3},Ink);
    Box(Root,{TwentyRack.X,HeapY-19,TableTop+.1},{100,1.2,.3},Sea);
    CoastBench::Solid(*this,Root,Tube,{TwentyRack.X-48,HeapY-13,TableTop+.2},{9,9,.5},Cream);
    Box(Root,{TwentyRack.X-48,HeapY-11.5,TableTop+.6},{1.2,4.5,.3},Red);

    // The story panel: a timber frame of five places by five on two posts, with a lamp on each post.
    const double MidZ=(76.+160.)*Scale, Span=5*Cell;
    Box(Root,{FrameX,FrameY+2.4,MidZ},{Span+7,2,Span+7},DarkTimber,0.f,.6f);
    Box(Root,{FrameX,FrameY+1.2,MidZ},{Span+1,.6,Span+1},Slate,0.f,.85f);
    Box(Root,{FrameX,FrameY+2.4,3.1},{Span+16,6,6.2},Timber,0.f,.55f);
    Box(Root,{FrameX,FrameY+2.4,MidZ+Span*.5+5.5},{Span+16,6,4},Timber,0.f,.55f);
    for (int I=0;I<2;++I)
    {
        const double PostX=FrameX+(I ? -1. : 1.)*(Span*.5+5.5);
        Box(Root,{PostX,FrameY+2.4,68},{5,5,136},Timber,0.f,.55f);
        CoastBench::Solid(*this,Root,Tube,{PostX,FrameY+2.4,137},{8,8,2},Brass,.55f,.35f);
        Lamp[I]=Round(Root,{PostX,FrameY+2.4,142.5},{9,9,9},Cream,0.f,.3f);
    }
    for (int W=0;W<TwentyFive::Windows;++W)
    {
        // A paper window in a brass frame. Its three shadows wait behind the paper, and its cue hangs in the corner.
        const FVector At=Place(W,TwentyFive::WindowColumn(W));
        Pane[W]=Box(Root,At+FVector(0,.6,0),{Cell-2.4,.8,Cell-2.4},Paper,0.f,.8f);
        for (double S:{-1.,1.})
        {
            Box(Root,At+FVector(S*(Cell*.5-.9),0,0),{1.4,2,Cell-.4},Brass,.55f,.35f);
            Box(Root,At+FVector(0,0,S*(Cell*.5-.9)),{Cell-.4,2,1.4},Brass,.55f,.35f);
        }
        for (int K=0;K<3;++K) Shade[W][K]=Scene(Root,At+FVector(0,-.2,0));
        auto* Ferry=Shade[W][0].Get();
        Box(Ferry,{0,0,-4.4},{13,.5,3.2},Night);
        Box(Ferry,{.6,0,-1.4},{7.5,.5,3},Night);
        Box(Ferry,{-1.2,0,1.8},{2,.5,3.6},Night);
        Box(Ferry,{0,0,-6.9},{15.5,.5,.9},Dusk);
        auto* Lantern=Shade[W][1].Get();
        Box(Lantern,{0,0,-1.2},{6.4,.5,7.6},Night);
        Box(Lantern,{0,0,3.2},{8.6,.5,1.4},Night);
        Box(Lantern,{0,0,4.8},{2.6,.5,1.8},Night);
        Box(Lantern,{0,0,-5.6},{8,.5,1.4},Night);
        CoastDockFinish(Box(Lantern,{0,-.35,-1.2},{2.6,.3,4},Gold,0.f,.4f),FLinearColor(Gold),.4f,0.f,1.4f);
        auto* Gull=Shade[W][2].Get();
        Box(Gull,{3.7,0,.4},{8,.5,1.7},Night)->SetRelativeRotation(FRotator(24,0,0));
        Box(Gull,{-3.7,0,.4},{8,.5,1.7},Night)->SetRelativeRotation(FRotator(-24,0,0));
        Round(Gull,{0,0,-1.2},{3.4,.6,2.6},Night);
        Token[W]=Round(Root,At+FVector(-6.6,-.7,6.6),{4.4,1.6,4.4},Slate,0.f,.35f);
    }
    // The gold marker frames the window Five is visiting.
    Ring=Scene(Root,Place(0,0)+FVector(0,-1.4,0));
    for (double S:{-1.,1.})
    {
        CoastDockFinish(Box(Ring.Get(),{S*(Cell*.5+.2),0,0},{1.6,1.2,Cell+2.},Gold,.3f,.4f),FLinearColor(Gold),.4f,.3f,.9f);
        CoastDockFinish(Box(Ring.Get(),{0,0,S*(Cell*.5+.2)},{Cell+2.,1.2,1.6},Gold,.3f,.4f),FLinearColor(Gold),.4f,.3f,.9f);
    }
    // Twenty story tiles: cream paper, the row's colour along the foot, and a sun that moves across the row.
    for (int L=0;L<TwentyFive::Lots;++L)
        for (int R=0;R<TwentyFive::Side;++R)
        {
            const int I=L*TwentyFive::PerLot+R;
            Tile[I]=Scene(Root,Heap(L,R));
            Sheet[I]=Box(Tile[I].Get(),FVector::ZeroVector,{Cell-2.,1.2,Cell-2.},Cream,0.f,.75f);
            Box(Tile[I].Get(),{0,-.7,-5.6},{Cell-2.,.3,5.6},Strip[R],0.f,.6f);
            Round(Tile[I].Get(),{5.4-3.6*L,-.7,3.6},{4.6,.4,4.6},Strip[R],0.f,.6f);
        }

    auto Light=[&](FVector At,float Lumens,FColor Tint,float Radius)
    {
        auto* L=Part<UPointLightComponent>(*this,Root);L->SetRelativeLocation(At);
        L->IntensityUnits=ELightUnits::Lumens;L->SetIntensity(Lumens);L->SetAttenuationRadius(1000.f);
        L->SetLightColor(Tint);L->SetSourceRadius(Radius);L->SetCastShadows(false);
    };
    Light({0,-160,300},230.f,FColor(255,236,206),70.f);
    Light({-250,40,230},75.f,FColor(196,222,240),80.f);
    Light({250,40,230},75.f,FColor(196,222,240),80.f);
    Light({0,170,250},110.f,FColor(236,244,255),90.f);
}

void ACoastTwentyFivePanel::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    auto* FiveCellMesh=Model(TEXT("Five"),TEXT("Study01_Cell"));
    for (int Id=0;Id<25;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Scale));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh,bool Centered)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,Mesh && Centered ? -Mesh->GetBoundingBox().GetCenter() : FVector::ZeroVector);
        };
        WholeSkin[Id]=Body(Model(TEXT("TwentyFive"),FString::Printf(TEXT("Cell%02d"),Id+1)),false);
        // Apart, the left four columns wear Twenty's own cells and the right column wears Five's.
        if (TwentyFive::GroupForCell(Id,true)==20)
            PartSkin[Id]=Body(Model(TEXT("Twenty"),FString::Printf(TEXT("Cell%02d"),TwentyFive::IndexInGroup(Id)+1)),false);
        else PartSkin[Id]=Body(FiveCellMesh,true);
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* F=Shape(*this,Root,Mesh,FVector::ZeroVector);
        F->SetRelativeScale3D(FVector(Scale));F->SetRelativeRotation(Facing);return F;
    };
    WholeFace=Face(Model(TEXT("TwentyFive"),TEXT("Features")));
    TwentyFace=Face(Model(TEXT("Twenty"),TEXT("Features")));
    Standing[0]=Face(Model(TEXT("Five"),TEXT("Study01_StationaryFeatures")));
    Standing[1]=Face(Model(TEXT("Five"),TEXT("Study01_RaisedGlove")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Twenty-Five's story panel needs the prepared Twenty-Five, Twenty and Five packages."));
}

void ACoastTwentyFivePanel::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const int Next=int(P.Split);
    // Reading the panel, Twenty-Five bobs once for every row. Twenty hops as a lot is laid or lifted,
    // and Five hops as she steps to another window.
    const double Bob=SoundingWindow()>=0 ? 2.5*FMath::Abs(FMath::Sin(PI*(PlayClock-PlayLead)/Beat)) : 0.;
    const double Hop=HopClock>=0.f ? 6.*FMath::Sin(PI*FMath::Min(1.f,HopClock/.45f)) : 0.;
    const double Step=StepClock>=0.f ? 5.*FMath::Sin(PI*FMath::Min(1.f,StepClock/.4f)) : 0.;
    auto End=[&](int Id)
    {
        if (!P.Split) return Home+Local(Id)+FVector(0,0,Bob);
        const int K=TwentyFive::IndexInGroup(Id);
        if (TwentyFive::GroupForCell(Id,true)==5) return FiveSpot+LocalFive(K)+FVector(0,0,Step);
        return TwentyRack+LocalTwenty(K)+FVector(0,0,Hop);
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(P.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<25;++Id) From[Id]=First ? End(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.8f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!P.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for (int Id=0;Id<25;++Id)
    {
        const FVector To=End(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // Splitting, the cells fly apart; afterwards Twenty and Five each stand as one countable block.
        if (!From[Id].Equals(To,.5) && T<1.f) At.Z+=FMath::Sin(PI*U)*(bTransition ? 14.+2.*(Id/5) : 16.);
        Units[Id]->SetRelativeLocation(At);
        WholeSkin[Id]->SetVisibility(bJoined);PartSkin[Id]->SetVisibility(!bJoined);
    }
    const bool Swapping=bTransition && T>.025f && T<.96f;
    WholeFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-Local(0));
    WholeFace->SetVisibility(bJoined && !Swapping);
    TwentyFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-LocalTwenty(0));
    TwentyFace->SetVisibility(!bJoined && !Swapping);
    // Five stands on her lowest cell, the floor cell of the right column.
    for (auto& Piece:Standing)
    {
        Piece->SetRelativeLocation(Units[4]->GetRelativeLocation()-LocalFive(0));
        Piece->SetVisibility(!bJoined && !Swapping && T>.96f);
    }
}

void ACoastTwentyFivePanel::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    if (HopClock>=0.f && (HopClock+=Dt)>.45f) HopClock=-1.f;
    if (StepClock>=0.f && (StepClock+=Dt)>.4f) StepClock=-1.f;
    PoseCast(Dt);
    const int Now=SoundingWindow();
    // A lot's five tiles fly between the chart table and the panel one after another, the top row's tile first.
    for (int L=0;L<TwentyFive::Lots;++L)
    {
        const float Goal=L<P.Laid ? 1.f : 0.f;
        Flight[L]=First ? Goal : FMath::FInterpConstantTo(Flight[L],Goal,Dt,1.f/.8f);
        for (int R=0;R<TwentyFive::Side;++R)
        {
            const int I=L*TwentyFive::PerLot+R;
            const float F=FMath::SmoothStep(0.f,1.f,FMath::Clamp(Flight[L]*1.6f-.15f*R,0.f,1.f));
            const FVector Off=Heap(L,R),On=Place(R,TwentyFive::TileColumn(L,R));
            // The tile crosses in front of Five and turns in to the panel at the end of its flight.
            const FVector At(FMath::Lerp(Off.X,On.X,double(F)),FMath::Lerp(Off.Y,On.Y,double(F*F*F*F)),
                FMath::Lerp(Off.Z,On.Z,double(F))+FMath::Sin(PI*F)*34.);
            Tile[I]->SetRelativeLocationAndRotation(At,FQuat(FVector::XAxisVector,FMath::DegreesToRadians(-90.f*(1.f-F))));
            // Read row by row: the tiles of the sounding window's row light up with it.
            CoastDockFinish(Sheet[I].Get(),FLinearColor(Cream),.75f,0.f,Now==R && F>.99f ? .6f : 0.f);
        }
    }
    for (int W=0;W<TwentyFive::Windows;++W)
    {
        const bool Lit=Now==W;
        const int Kind=int(P.Detail[W])-1;
        for (int K=0;K<3;++K) Shade[W][K]->SetVisibility(Kind==K,true);
        // A window glows once it has a shadow, and the one being read glows brightest.
        CoastDockFinish(Pane[W].Get(),FLinearColor(Kind>=0 ? Paper : Dusk),.8f,0.f,Lit ? 2.4f : Kind>=0 ? .55f : .08f);
        Token[W]->SetVisibility(P.Attached[W]);
        CoastDockFinish(Token[W].Get(),SoundColor(P.Cue[W]),.35f,0.f,Lit ? 3.f : P.Cue[W]==ENote::Rest ? 0.f : .5f);
    }
    Ring->SetVisibility(P.Split && P.Tiled(),true);
    const FVector Marked=Place(P.Cursor,TwentyFive::WindowColumn(P.Cursor))+FVector(0,-1.4,0);
    Ring->SetRelativeLocation(First ? Marked : FMath::VInterpTo(Ring->GetRelativeLocation(),Marked,Dt,12.f));
    // Mounted beside the inlet path, the played panel keeps its two lamps lit.
    for (auto& Globe:Lamp) CoastDockFinish(Globe.Get(),FLinearColor(P.Played ? Gold : Cream),.3f,0.f,P.Played ? 2.2f : .1f);
}

int ACoastTwentyFivePanel::SoundingWindow() const
{
    if (PlayClock<PlayLead) return -1;
    const int B=FMath::FloorToInt((PlayClock-PlayLead)/Beat);
    return B<TwentyFive::Windows ? B : -1;
}

void ACoastTwentyFivePanel::StopPlaying()
{
    if (Voice) Voice->Stop();
    if (Cue) Cue->Stop();
    PlayClock=-1.f;
}

void ACoastTwentyFivePanel::Play(bool Rejoining)
{
    const int Count=TwentyFive::Windows;
    // Rejoining, Twenty-Five comes together first and then begins at the top row.
    const float Lead=Rejoining ? .95f : .15f;
    FCoastBenchSynth Synth(Lead+Beat*Count+1.5f);
    if (Rejoining) Synth.Clasp(0.f,330.f);
    for (int W=0;W<Count;++W)
    {
        // Twenty-Five turns to the next row with a soft tick, and the row's window gives its cue. A rest stays quiet.
        Synth.Tick(Lead+W*Beat,.4f);
        if (Puzzle.Cue[W]!=ENote::Rest) Synth.Note(Lead+W*Beat+.08f,Puzzle.Cue[W]);
    }
    Synth.Chime(Lead+Count*Beat);
    Cue->Stop();Voice->Stop();Voice->SetSound(Synth.Wave(this));Voice->Play();
    PlayClock=0.f;PlayLead=Lead;PlayLength=Lead+Beat*Count+1.25f;
}

void ACoastTwentyFivePanel::Preview(Action A,int Window)
{
    FCoastBenchSynth Synth(1.4f);
    switch (A)
    {
    case Action::Regroup: Synth.Clasp(0.f,330.f); break;
    case Action::Lay:
        // Five tiles click into their places one after another; the twentieth settles the panel.
        for (int K=0;K<5;++K) Synth.Tick(.5f+K*.075f,.7f);
        if (Puzzle.Tiled()) Synth.Clasp(.92f,196.f);
        break;
    case Action::Lift: for (int K=0;K<5;++K) Synth.Tick(.5f+K*.075f,.45f); break;
    case Action::PreviousWindow: case Action::NextWindow: Synth.Tick(0.f,.55f); break;
    // A paper shadow slides in behind the window.
    case Action::Ferry: Synth.Tick(0.f,.5f);Synth.Clasp(.05f,220.f); break;
    case Action::Lantern: Synth.Tick(0.f,.5f);Synth.Clasp(.05f,262.f); break;
    case Action::Gull: Synth.Tick(0.f,.5f);Synth.Clasp(.05f,311.f); break;
    case Action::Attach:
        // The cue is pinned to its window and sounds once.
        Synth.Clasp(0.f,392.f);
        if (Puzzle.Cue[Window]!=ENote::Rest) Synth.Note(.16f,Puzzle.Cue[Window]);
        break;
    default: return;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
