#include "CoastFiftyPostcard.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "CoastPhraseTray.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace CoastBench;
using Fifty=FCoastFiftyPuzzle;
using Action=FCoastFiftyPuzzle::EAction;

namespace
{
// Fifty is ten cells wide, so its cells are 13.4 cm here. Cells and faces share the scale.
constexpr double Small=Scale*.62, Unit=80.*Small;
// The two projects hang behind the marks, each above a shelf: the Explorer's paper screen on the
// left (+X) and the Navigator's reply board on the right.
constexpr double PropX=120., PropY=112., PaneZ=122., PaneW=100., PaneH=64., ShelfTop=74., Pitch=19.;
constexpr float Lead=.25f, NoteGap=.46f, ReplyLead=.3f, ReplyGap=.5f;
// The closing phrase climbs, turns and comes home: nine notes, then a full chord on the tenth.
constexpr float Melody[9]={293.66f,392.f,493.88f,440.f,392.f,329.63f,293.66f,246.94f,220.f};
constexpr float Chord[5]={98.f,146.83f,196.f,246.94f,392.f};
const FColor Boards(176,150,124),Walk(214,196,164),Timber(184,134,90),DarkTimber(122,84,56),Honey(226,164,74),Brass(188,143,80),
    Gold(232,182,74),Slate(54,63,72),Sky(196,222,236),Evening(44,58,110),Sea(70,140,190),Cream(240,232,212),Paper(244,230,196),
    Night(30,38,66),Rope(222,206,170),Water(86,150,196),Foam(170,206,226),White(238,238,232),Teal(60,128,132),Ink(40,44,58);
// One paper colour for each folded card: the waves, the pier, the ferry, the lighthouse and the gull.
const FColor Card[5]={FColor(86,150,196),FColor(206,170,120),FColor(214,96,84),FColor(240,236,224),FColor(150,160,176)};

// Named DeckMark, not Mark: inside a member function Mark is UObject's own Mark(EObjectMark).
const FVector Home(0,40,0), DeckMark[2]={FVector(118,40,0),FVector(-118,40,0)};
FVector LocalWhole(int Id) { return FVector((4.5-Id%10)*Unit,0,(76.+80.*(Id/10))*Small); }
FVector LocalHalf(int K) { return FVector((2-K%5)*Unit,0,(76.+80.*(K/5))*Small); }
// Place K of five on a shelf, counted from the left: the screen's shelf (0) or the board's (1).
FVector OnShelf(int Board,int K) { return FVector((Board ? -PropX : PropX)+(2-K)*Pitch,PropY-5.,ShelfTop); }
// Place I of the harbor reply on the board, counted from the left.
FVector InReply(int I) { return FVector(-PropX+(2-I)*Pitch,PropY-.8,PaneZ); }

// A nylon string, plucked: a quick pick, then harmonics that fade faster the higher they are.
void Pluck(FCoastBenchSynth& Synth,float Start,float Hz,float Gain,float Length)
{
    Synth.Add(Start,Length,[&](float T,int At)
    {
        const float W=2*PI*Hz*T;
        return Gain*(FMath::Min(1.f,T/.003f)*(FMath::Exp(-T*3.f)*FMath::Sin(W)+.5f*FMath::Exp(-T*4.6f)*FMath::Sin(2*W)+
            .26f*FMath::Exp(-T*7.f)*FMath::Sin(3*W)+.12f*FMath::Exp(-T*10.f)*FMath::Sin(4*W))+.8f*Synth.Low[At]*FMath::Exp(-T*190.f));
    });
}

// The Navigator's five cues: a rope knock, a water slap, the ferry's horn, the harbor bell and a gull.
void CueSound(FCoastBenchSynth& Synth,float Start,Fifty::ECue Kind,float Gain)
{
    switch (Kind)
    {
    case Fifty::ECue::Knock:
        Synth.Add(Start,.32f,[&](float T,int At)
        {
            // Rope-wrapped timber struck once against a bollard.
            return Gain*(FMath::Exp(-T*24.f)*(.62f*FMath::Sin(2*PI*142*T)+.22f*FMath::Sin(2*PI*356*T))+1.4f*Synth.Low[At]*FMath::Exp(-T*75.f));
        });
        break;
    case Fifty::ECue::Slap:
        Synth.Add(Start,.42f,[&](float T,int At)
        {
            // A small wave meets the quay wall: a short burst of water and a low thump.
            const float Env=FMath::Min(1.f,T/.004f)*FMath::Exp(-T*13.f);
            return Gain*(2.4f*Env*Synth.Low[At]*(.6f+.4f*FMath::Sin(2*PI*9.f*T))+.28f*FMath::Sin(2*PI*78*T)*FMath::Exp(-T*20.f));
        });
        break;
    case Fifty::ECue::Horn:
        Synth.Add(Start,.46f,[&](float T,int At)
        {
            // The ferry's two reeds, a third apart, with a breath that swells and lets go.
            const float Breath=(1.f-FMath::Exp(-T/.04f))*FMath::Exp(-FMath::Max(0.f,T-.3f)/.055f);
            float Sum=0.f;
            for (const float Hz:{191.f,240.4f})
            {
                const float W=2*PI*Hz*T;
                Sum+=FMath::Sin(W)+.48f*FMath::Sin(2*W+.14f)+.26f*FMath::Sin(3*W)+.12f*FMath::Sin(5*W);
            }
            return Gain*.36f*FMath::Tanh(.6f*Sum+.12f*Synth.Low[At])*Breath;
        });
        break;
    case Fifty::ECue::Bell:
        Synth.Add(Start,.9f,[&](float T,int)
        {
            // A small bronze bell: a strike tone and three partials that die away one after another.
            const float W=2*PI*622.f*T;
            return Gain*.2f*FMath::Min(1.f,T/.002f)*(FMath::Exp(-T*3.6f)*FMath::Sin(W)+.6f*FMath::Exp(-T*5.f)*FMath::Sin(2.01f*W)+
                .4f*FMath::Exp(-T*8.f)*FMath::Sin(2.76f*W)+.25f*FMath::Exp(-T*12.f)*FMath::Sin(5.4f*W));
        });
        break;
    case Fifty::ECue::Gull:
        Synth.Add(Start,.44f,[&](float T,int)
        {
            // Two falling cries.
            const float Cry=FMath::Fmod(T,.22f);
            const float W=2*PI*(1650.f*Cry-1900.f*Cry*Cry);
            return Gain*.2f*FMath::Min(1.f,Cry/.012f)*FMath::Exp(-Cry*11.f)*(FMath::Sin(W)+.35f*FMath::Sin(2*W)+.18f*FMath::Sin(3*W));
        });
        break;
    default: break;
    }
}
}

void ACoastFiftyPostcard::Build()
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
    auto Disc=[&](USceneComponent* P,FVector At,FVector Size,FColor Color,float Metal=0.f,float Rough=.7f)
    {
        return CoastBench::Solid(*this,P,Tube,At,Size,Color,Metal,Rough);
    };
    auto Scene=[&](USceneComponent* P,FVector At)
    {
        auto* C=Part<USceneComponent>(*this,P);C->SetRelativeLocation(At);return C;
    };
    // The moon deck: a timber stage, the promenade beyond it with its rail and ten lamps, and the sea and sky behind.
    Box(Root,{0,40,-5},{920,620,10},Boards,0.f,.85f);
    Box(Root,{0,206,11},{1000,64,22},Walk,0.f,.85f);
    Box(Root,{0,176,40},{1000,3,3},Cream);
    for (int K=0;K<11;++K) Box(Root,{(5-K)*58.,176,31},{3,3,18},Cream);
    SkyWall=Box(Root,{0,246,170},{1000,6,340},Sky,0.f,.9f);
    Box(Root,{0,242,62},{1000,6,124},Sea,.1f,.3f);
    Moon=Round(Root,{-196,238,214},{27,3,27},Cream,0.f,.4f);
    CoastDockFinish(Moon.Get(),FLinearColor(Cream),.4f,0.f,1.6f);
    for (int K=0;K<Fifty::Notes;++K)
    {
        // One lamp for each note of the closing phrase, counted from the left.
        const double X=(4.5-K)*58.;
        Box(Root,{X,204,95},{4,4,146},Slate,.3f,.5f);
        Disc(Root,{X,204,168.6},{9,9,1.2},Brass,.55f,.38f);
        Globe[K]=Round(Root,{X,204,175.5},{13,13,13},Cream,0.f,.3f);
    }
    // The two marks on the deck: a paper mat before the screen and the round listening platform before the board.
    Box(Root,DeckMark[0]+FVector(0,0,.4),{84,40,.8},Paper,0.f,.8f);
    Disc(Root,DeckMark[1]+FVector(0,0,.5),{88,88,1.},Teal,0.f,.6f);
    Disc(Root,DeckMark[1]+FVector(0,0,1.1),{76,76,.4},Slate,0.f,.6f);
    for (int B=0;B<2;++B)
    {
        // Each project hangs in a timber frame on two posts, above a shelf with five brass places.
        const double X=B ? -PropX : PropX;
        Box(Root,{X,PropY+2.4,PaneZ},{PaneW+8,2,PaneH+8},DarkTimber,0.f,.6f);
        Box(Root,{X,PropY+2.4,PaneZ+PaneH*.5+6.},{PaneW+18,6,4},Timber,0.f,.55f);
        for (double S:{-1.,1.}) Box(Root,{X+S*(PaneW*.5+6.5),PropY+2.4,80},{5,5,160},Timber,0.f,.55f);
        Box(Root,{X,PropY-5.,ShelfTop-1.2},{PaneW+8,11,2.4},Timber,0.f,.5f);
        for (int K=0;K<5;++K)
        {
            auto* Spot=Disc(Root,OnShelf(B,K)+FVector(0,0,.25),{12,9,.5},Brass,.55f,.38f);
            if (B) Hook[K]=Spot;
        }
    }

    // The Explorer's paper screen. Each step stands a folded card on the shelf and throws its shadow on the
    // paper: the waves, the pier, the ferry, the lighthouse and a gull make the postcard.
    Pane=Box(Root,{PropX,PropY+.6,PaneZ},{PaneW,.8,PaneH},Paper,0.f,.8f);
    // Where each shadow belongs on the paper; +X is the left of the picture.
    const FVector Spots[5]={FVector(0,0,-25),FVector(30,0,-13),FVector(-6,0,-14),FVector(-36,0,-3),FVector(4,0,20)};
    for (int K=0;K<Fifty::Steps;++K)
    {
        Shadow[K]=Scene(Root,FVector(PropX,PropY-.1,PaneZ)+Spots[K]);
        Fold[K]=Scene(Root,OnShelf(0,K));
        Box(Fold[K].Get(),{0,0,6.},{12,1.2,11},Card[K],0.f,.8f);
        Box(Fold[K].Get(),{0,-1.6,1.2},{12,3.6,1.2},Card[K],0.f,.8f);
    }
    auto Dark=[&](int K,double X,double Z,double W,double H) { return Box(Shadow[K].Get(),{X,0,Z},{W,.5,H},Night); };
    // The waves: a band of sea with four crests.
    Dark(0,0,-2.5,92,5);
    for (int I=0;I<4;++I) Round(Shadow[0].Get(),{34.5-23.*I,0,1.2},{16,.5,7.6},Night);
    // The pier: a deck on three legs, with a lamp at its seaward end.
    Dark(1,0,3,34,3);
    for (int I=0;I<3;++I) Dark(1,12.-12.*I,-3.5,2.6,10);
    Dark(1,-13,7.5,2,6);
    Round(Shadow[1].Get(),{-13,0,11.5},{4.4,.5,4.4},Night);
    // The ferry: hull, cabin and funnel.
    Dark(2,0,-3.5,28,6);Dark(2,-1,2,16,5);Dark(2,3,7,4,6);
    // The lighthouse, with its lamp alight.
    Dark(3,0,-17,14,4);Dark(3,0,-2,8,26);Dark(3,0,12,12,2);Dark(3,0,15.5,7,5);Dark(3,0,19.5,9.5,3);
    CoastDockFinish(Box(Shadow[3].Get(),{0,-.35,15.5},{3.4,.3,3},Gold,0.f,.4f),FLinearColor(Gold),.4f,0.f,1.6f);
    // The gull.
    Dark(4,4.6,.5,10,2)->SetRelativeRotation(FRotator(24,0,0));
    Dark(4,-4.6,.5,10,2)->SetRelativeRotation(FRotator(-24,0,0));
    Round(Shadow[4].Get(),{0,0,-1.1},{4.4,.6,3.2},Night);

    // The Navigator's reply board: five brass cups in a row for the harbor reply, with chalk pips that
    // count the places from one to five. The five cues wait on the shelf below.
    Box(Root,{-PropX,PropY+.6,PaneZ},{PaneW,.8,PaneH},Slate,0.f,.85f);
    Box(Root,{-PropX,PropY+.1,PaneZ-11.5},{PaneW-10,.4,1.},Cream);
    for (int I=0;I<Fifty::Cues;++I)
    {
        Cup[I]=Round(Root,InReply(I),{15,2.4,15},Brass,.55f,.38f);
        for (int D=0;D<=I;++D) Round(Root,InReply(I)+FVector((I*.5-D)*2.6,.6,-17.),{1.7,.5,1.7},Cream);
    }
    for (int K=0;K<Fifty::Cues;++K) Token[K]=Scene(Root,OnShelf(1,K)+FVector(0,0,5.6));
    // A rope knock: a timber block in a turn of rope.
    Box(Token[0].Get(),{0,0,.6},{9,4,7.6},Timber,0.f,.6f);
    Box(Token[0].Get(),{0,-.3,-1.6},{10.4,4.8,2.2},Rope,0.f,.9f);
    // A water slap: a wave and its splash.
    Round(Token[1].Get(),{0,0,-1.4},{11.5,4,6.4},Water,.1f,.3f);
    Round(Token[1].Get(),{-2.6,0,2.6},{5.4,3.6,5.4},Foam,.1f,.3f);
    // The ferry's horn.
    CoastBench::Solid(*this,Token[2].Get(),Peak,{0,0,.4},{9.5,9.5,10.5},Brass,.55f,.38f);
    Disc(Token[2].Get(),{0,0,-4.8},{10.5,10.5,1.2},Brass,.55f,.38f);
    // The harbor bell.
    Round(Token[3].Get(),{0,0,0},{8.6,6,8.6},Gold,.5f,.35f);
    Box(Token[3].Get(),{0,0,5.2},{2.4,2.4,2.6},Gold,.5f,.35f);
    Round(Token[3].Get(),{0,0,-4.9},{2.8,2.8,2.8},Ink);
    // A gull.
    Box(Token[4].Get(),{3.7,0,.6},{8.4,1.6,2},White)->SetRelativeRotation(FRotator(24,0,0));
    Box(Token[4].Get(),{-3.7,0,.6},{8.4,1.6,2},White)->SetRelativeRotation(FRotator(-24,0,0));
    Round(Token[4].Get(),{0,0,-.8},{4.6,2.6,3.4},White);

    // Fifty's guitar waits on its stand at the front of the deck.
    const FVector Stand(0,-70,0);
    Box(Root,Stand+FVector(0,2,1.),{16,9,2},DarkTimber,0.f,.6f);
    Round(Root,Stand+FVector(0,0,12.),{20,5,20},Honey,0.f,.35f);
    Round(Root,Stand+FVector(0,0,23.),{15,5,15},Honey,0.f,.35f);
    Round(Root,Stand+FVector(0,-.6,18.5),{5.6,5,5.6},Ink);
    Box(Root,Stand+FVector(0,-2.2,8.),{6.4,1.2,1.2},DarkTimber);
    Box(Root,Stand+FVector(0,0,35.5),{2.8,2,15},DarkTimber,0.f,.5f);
    Box(Root,Stand+FVector(0,0,44.),{4.4,2,3.6},DarkTimber,0.f,.5f);
    Strings=Box(Root,Stand+FVector(0,-2.9,26.),{1.7,.4,35},Gold,.3f,.4f);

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

void ACoastFiftyPostcard::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    for (int Id=0;Id<50;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Small));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,FVector::ZeroVector);
        };
        WholeSkin[Id]=Body(Model(TEXT("Fifty"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        // Apart, each half wears Twenty-Five's own cells, in Twenty-Five's order.
        HalfSkin[Id]=Body(Model(TEXT("TwentyFive"),FString::Printf(TEXT("Cell%02d"),Fifty::IndexInGroup(Id)+1)));
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* F=Shape(*this,Root,Mesh,FVector::ZeroVector);
        F->SetRelativeScale3D(FVector(Small));F->SetRelativeRotation(Facing);return F;
    };
    WholeFace=Face(Model(TEXT("Fifty"),TEXT("Features")));
    for (auto& Mask:HalfFace) Mask=Face(Model(TEXT("TwentyFive"),TEXT("Features")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Fifty's postcard needs the prepared Fifty and Twenty-Five packages."));
}

void ACoastFiftyPostcard::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const int Next=int(P.Split);
    const int Note=SoundingNote();
    // Fifty bobs once for every plucked note and stands still for the last chord. Apart, a Twenty-Five
    // hops as it adds to its project or takes something back.
    const double Bob=Note>=0 && Note<Fifty::Notes-1 ? 2.2*FMath::Abs(FMath::Sin(PI*(PlayClock-Lead)/NoteGap)) : 0.;
    const double Hop=HopClock>=0.f ? 4.*FMath::Sin(PI*FMath::Min(1.f,HopClock/.4f)) : 0.;
    auto End=[&](int Id)
    {
        if (!P.Split) return Home+LocalWhole(Id)+FVector(0,0,Bob);
        const int G=Fifty::GroupForCell(Id,true);
        return DeckMark[G]+LocalHalf(Fifty::IndexInGroup(Id))+FVector(0,0,G==Hopper ? Hop : 0.);
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First;
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<50;++Id) From[Id]=First ? End(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.8f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!P.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for (int Id=0;Id<50;++Id)
    {
        FVector At=FMath::Lerp(From[Id],End(Id),U);
        // Splitting, the cells fly apart row by row; afterwards each Twenty-Five stands as one countable block.
        if (bTransition && T<1.f) At.Z+=FMath::Sin(PI*U)*(9.+1.5*(Id/10));
        Units[Id]->SetRelativeLocation(At);
        WholeSkin[Id]->SetVisibility(bJoined);HalfSkin[Id]->SetVisibility(!bJoined);
    }
    const bool Swapping=bTransition && T>.025f && T<.96f;
    WholeFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-LocalWhole(0));
    WholeFace->SetVisibility(bJoined && !Swapping);
    for (int G=0;G<2;++G)
    {
        // Each Twenty-Five's face follows its own floor cell: cell 0 on the left, cell 5 on the right.
        HalfFace[G]->SetRelativeLocation(Units[5*G]->GetRelativeLocation()-LocalHalf(0));
        HalfFace[G]->SetVisibility(!bJoined && !Swapping);
    }
}

void ACoastFiftyPostcard::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    if (HopClock>=0.f && (HopClock+=Dt)>.4f) HopClock=-1.f;
    if (ReplyClock>=0.f && (ReplyClock+=Dt)>ReplyLead+ReplyGap*Fifty::Cues) ReplyClock=-1.f;
    PoseCast(Dt);
    const int Note=SoundingNote();
    // The paper screen: each performed step stands its card on the shelf and unfolds its shadow on the paper.
    // In the closing phrase the first five notes pass over the five cards.
    for (int K=0;K<Fifty::Steps;++K)
    {
        const bool Shown=K<P.Folded;
        Grow[K]=First ? float(Shown) : FMath::FInterpConstantTo(Grow[K],float(Shown),Dt,1.f/.3f);
        const double Size=FMath::Max(.05,double(FMath::SmoothStep(0.f,1.f,Grow[K])));
        Shadow[K]->SetVisibility(Shown,true);Shadow[K]->SetRelativeScale3D(FVector(1.,1.,Size));
        Fold[K]->SetVisibility(Shown,true);Fold[K]->SetRelativeScale3D(FVector(Size));
        Fold[K]->SetRelativeLocation(OnShelf(0,K)+FVector(0,0,Note==K ? 2.5 : 0.));
    }
    CoastDockFinish(Pane.Get(),FLinearColor(Paper),.8f,0.f,.12f+.13f*P.Folded+(Note>=0 && Note<Fifty::Steps ? .8f : 0.f));
    // The harbor reply: a cue waits on the shelf until the Navigator gives it a place, then sits in that cup.
    // The cup that is sounding glows: in the reply played through, or under the last five notes of the closing phrase.
    const int Heard=ReplyClock>=ReplyLead ? FMath::Min(Fifty::Cues-1,FMath::FloorToInt((ReplyClock-ReplyLead)/ReplyGap)) :
        Note>=Fifty::Steps ? Note-Fifty::Steps : -1;
    for (int K=0;K<Fifty::Cues;++K)
    {
        int Place=-1;
        for (int I=0;I<Fifty::Cues;++I) if (int(P.Reply[I])==K+1) Place=I;
        const FVector To=Place<0 ? Hook[K]->GetRelativeLocation()+FVector(0,0,5.35) :
            Cup[Place]->GetRelativeLocation()+FVector(0,-3.4,Place==Heard ? 2.5 : 0.);
        Token[K]->SetRelativeLocation(First ? To : FMath::VInterpTo(Token[K]->GetRelativeLocation(),To,Dt,12.f));
    }
    for (int I=0;I<Fifty::Cues;++I)
        CoastDockFinish(Cup[I].Get(),FLinearColor(Brass),.38f,.55f,I==Heard ? 2.2f : I<P.Placed() ? .3f : 0.f);
    // The promenade: a lamp lights with every note of the closing phrase, and all ten stay lit once it has been played.
    Lit=PlayClock>=0.f ? Note+1 : P.Closed ? Fifty::Notes : 0;
    for (int K=0;K<Fifty::Notes;++K)
        CoastDockFinish(Globe[K].Get(),FLinearColor(K<Lit ? Gold : Cream),.3f,0.f,K<Lit ? (K==Note ? 4.f : 2.4f) : .08f);
    // Evening comes over the water as the lamps light, and the moon rises with the tenth.
    const FLinearColor Day(Sky),Late(Evening);
    CoastDockFinish(SkyWall.Get(),Day+(Late-Day)*(Lit/10.f),.9f);
    Moon->SetVisibility(Lit==Fifty::Notes);
    // The guitar's strings shine at every pluck.
    const float Since=Note>=0 ? PlayClock-Lead-Note*NoteGap : 0.f;
    CoastDockFinish(Strings.Get(),FLinearColor(Gold),.4f,.3f,Note>=0 ? .3f+3.f*FMath::Exp(-4.f*Since) : .3f);
}

int ACoastFiftyPostcard::SoundingNote() const
{
    if (PlayClock<Lead) return -1;
    return FMath::Min(Fifty::Notes-1,FMath::FloorToInt((PlayClock-Lead)/NoteGap));
}

void ACoastFiftyPostcard::StopPlaying()
{
    if (Voice) Voice->Stop();
    if (Cue) Cue->Stop();
    PlayClock=-1.f;ReplyClock=-1.f;
}

void ACoastFiftyPostcard::PlayClosing()
{
    // The authored closing phrase on guitar: nine plucked notes, then a soft full chord on the tenth.
    const float Last=Lead+NoteGap*(Fifty::Notes-1);
    FCoastBenchSynth Synth(Last+2.3f);
    for (int N=0;N<Fifty::Notes-1;++N) Pluck(Synth,Lead+N*NoteGap,Melody[N],.26f,1.5f);
    for (int V=0;V<5;++V) Pluck(Synth,Last+.035f*V,Chord[V],.12f,2.1f);
    // Under the last five notes the harbor reply answers, each cue in the Navigator's order.
    for (int K=0;K<Fifty::Cues;++K) CueSound(Synth,Lead+(Fifty::Steps+K)*NoteGap+.03f,Puzzle.Reply[K],.4f);
    Cue->Stop();Voice->Stop();Voice->SetSound(Synth.Wave(this));Voice->Play();
    PlayClock=0.f;PlayLength=Last+2.f;ReplyClock=-1.f;
}

void ACoastFiftyPostcard::Respond(Action A)
{
    const auto Kind=Fifty::CueFor(A);
    const bool Cued=Kind!=Fifty::ECue::None;
    // The fifth cue completes the reply, and the platform plays it through in the Navigator's order.
    const bool Through=Cued && Puzzle.Arranged();
    FCoastBenchSynth Synth(Through ? ReplyLead+ReplyGap*Fifty::Cues+.8f : 1.3f);
    switch (A)
    {
    case Action::Regroup: Synth.Clasp(0.f,330.f); break;
    case Action::Step:
        // Paper creases twice and the lamp behind the screen finds the new shape, a step higher each time.
        Synth.Tick(0.f,.5f);Synth.Tick(.1f,.35f);Synth.Clasp(.2f,196.f+33.f*Puzzle.Folded);
        Busy=.4f;HopClock=0.f;Hopper=0;
        break;
    case Action::StepBack: Synth.Tick(0.f,.45f);Busy=.3f;HopClock=0.f;Hopper=0; break;
    case Action::TakeBack: Synth.Tick(0.f,.45f);Busy=.45f;HopClock=0.f;Hopper=1; break;
    default:
        if (!Cued) return;
        Synth.Clasp(0.f,392.f);
        if (Through) for (int K=0;K<Fifty::Cues;++K) CueSound(Synth,ReplyLead+K*ReplyGap,Puzzle.Reply[K],1.f);
        else CueSound(Synth,.14f,Kind,1.f);
        Busy=Through ? ReplyLead+ReplyGap*Fifty::Cues+.25f : .5f;HopClock=0.f;Hopper=1;
        if (Through) ReplyClock=0.f;
        break;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
