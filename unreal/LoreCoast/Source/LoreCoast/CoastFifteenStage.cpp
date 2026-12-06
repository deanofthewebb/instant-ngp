#include "CoastFifteenHarbor.h"
#include "CoastBenchSynth.h"
#include "CoastDockFinish.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace CoastBench;
using Fifteen=FCoastFifteenPuzzle;
using Action=FCoastFifteenPuzzle::EAction;
using ENote=FCoastNinePuzzle::ESound;

namespace
{
constexpr double TableTop=72., ScreenY=55., PanelW=15., PanelH=46., TrayY=8., FiveY=33., CardY=84.;
constexpr float Beat=.46f;
const FVector CaseHome(0,55,TableTop), FifteenFloor(-45,70,TableTop), TenWait(-24,78,TableTop), FiveWait(-66,72,TableTop),
    TenScreen(90,88,TableTop);
constexpr double CartHome=60., CartAway=135., CartY=-19.;
const FColor Timber(184,134,90),DarkTimber(122,84,56),Brass(188,143,80),Teal(34,94,89),Stone(198,186,160),Felt(38,58,61),
    Gold(232,182,74),Slate(54,63,72),Sky(196,222,236),Water(52,128,168),Plaster(226,214,190),Paper(240,232,212),
    Navy(36,48,82),Steel(86,92,98),NineGrey(150,150,156),TenRed(224,38,43);
const FLinearColor FiveCyan(FColor(40,172,202));

double PanelX(int I) { return 157.5-PanelW*I; }
double SlotX(int K) { return -80.-Cell*K; }
double CardX(int C) { return -92.-31.*C; }
// Fifteen's columns: the two white columns on the left (+X, screen left), Five's cyan column on the right.
FVector LocalFifteen(int Id) { return FVector((1-Id%3)*80.*Scale,0,(76.+80.*(Id/3))*Scale); }
FVector LocalTen(int K) { return FVector((K%2 ? -40. : 40.)*Scale,0,(76.+80.*(K/2))*Scale); }
FVector LocalFive(int K) { return FVector(0,0,(78.+80.*K)*Scale); }
// Ten's cell K and Five's cell K inside Fifteen.
int TenCell(int K) { return (K/2)*3+K%2; }
int FiveCell(int K) { return K*3+2; }
}

void ACoastFifteenHarbor::Build()
{
    auto* Root=GetRootComponent();
    auto* Cube=BasicShape(TEXT("Cube"));auto* Tube=BasicShape(TEXT("Cylinder"));auto* Ball=BasicShape(TEXT("Sphere"));
    auto Box=[&](USceneComponent* P,FVector At,FVector Size,FColor Color,float Metal=0.f,float Rough=.56f)
    {
        return CoastBench::Solid(*this,P,Cube,At,Size,Color,Metal,Rough);
    };
    auto Scene=[&](USceneComponent* P,FVector At)
    {
        auto* C=Part<USceneComponent>(*this,P);C->SetRelativeLocation(At);return C;
    };
    // The quay workshop: a stone floor, a plaster wall with a long window over the harbor, and the workbench.
    Box(Root,{0,40,-5},{760,420,10},Stone);
    Box(Root,{0,160,40},{760,14,80},Plaster);
    Box(Root,{0,160,290},{760,14,100},Plaster);
    for (double X:{-305.,305.}) Box(Root,{X,160,165},{150,14,150},Plaster);
    Box(Root,{0,200,200},{460,4,60},Sky);
    Box(Root,{0,198,166},{460,4,10},Stone);
    Box(Root,{0,196,130},{460,4,64},Water);
    for (double X:{-160.,-40.,80.,190.}) Box(Root,{X,190,150},{30,3,1.5},FColor(222,240,246));
    Box(Root,{0,151,240},{466,8,8},Teal,.1f,.4f);
    Box(Root,{0,151,90},{466,8,8},Teal,.1f,.4f);
    for (double X:{-229.,-77.,77.,229.}) Box(Root,{X,151,165},{8,8,150},Teal,.1f,.4f);
    Box(Root,{0,35,TableTop-3},{440,150,6},Timber,0.f,.5f);
    Box(Root,{0,-40,TableTop-8},{440,4,10},DarkTimber);
    for (double X:{-205.,205.}) for (double Y:{-30.,100.})
        Box(Root,{X,Y,(TableTop-6.)*.5},{8,8,TableTop-6.},DarkTimber);

    // The ten-panel travel screen: paper panels on a zigzag, the paper ferry's shadow painted across them.
    for (int I=0;I<10;++I)
    {
        Leaf[I]=Scene(Root,FVector(PanelX(I),ScreenY,TableTop));
        auto* L=Leaf[I].Get();
        Box(L,{0,0,PanelH*.5},{PanelW-.6,1.5,PanelH},Paper,0.f,.7f);
        Box(L,{PanelW*.5-.3,0,PanelH*.5},{.9,2.2,PanelH},Brass,.55f,.35f);
        Box(L,{0,-.9,6},{PanelW-.6,.3,3},Water,0.f,.5f);
        if (I>=2 && I<=7) Box(L,{0,-1.,12},{PanelW-.6,.4,7},Navy);
        if (I==1 || I==8) Box(L,{I==1 ? 3. : -3.,-1.,14},{PanelW*.55,.4,5},Navy);
        if (I==4 || I==5)
        {
            Box(L,{0,-1.,24},{PanelW-.6,.4,13},Navy);
            Box(L,{0,-1.3,24},{6,.4,6},Paper,0.f,.7f);
        }
        if (I==5) Box(L,{-2,-1.,36},{2,.4,12},Navy);
        if (I==7) Box(L,{0,-1.,38},{5,.4,5},Gold,.2f,.4f);
    }
    // The case: teal sides with brass corners, open at the top until the last pair is in.
    Case=Scene(Root,CaseHome);
    auto* C=Case.Get();
    Box(C,{0,0,1.5},{22,18,3},Teal,.1f,.45f);
    Box(C,{0,-8.5,25},{22,1,50},Teal,.1f,.45f);
    Box(C,{0,8.5,25},{22,1,50},Teal,.1f,.45f);
    for (double X:{-10.5,10.5}) Box(C,{X,0,25},{1,18,50},Teal,.1f,.45f);
    for (double X:{-11.,11.}) for (double Y:{-9.,9.}) Box(C,{X,Y,25},{2,2,50},Brass,.55f,.35f);
    Box(C,{0,-9.4,30},{6,.6,4},Brass,.55f,.35f);
    Lid=Scene(C,{0,9,50});
    Box(Lid.Get(),{0,-9,1},{22,18,2},Teal,.1f,.45f);
    Box(Lid.Get(),{0,-9,2.3},{8,3,1.5},Brass,.55f,.35f);

    // The five-slot sound tray, its pulse lamps, and the rack of saved phrase cards.
    Box(Root,{SlotX(2),TrayY,TableTop+1},{5*Cell+12,20,2},Felt);
    Tray.Build(*this,Root,{SlotX(0),TrayY,TableTop},{-Cell,0,0});
    for (int K=0;K<5;++K)
        Lamp[K]=CoastBench::Solid(*this,Root,Ball,{SlotX(K),-41.,TableTop-7},{5.5,3,5.5},Slate,0.f,.3f);
    Box(Root,{CardX(1),CardY+4,TableTop+24},{104,14,3},DarkTimber);
    for (double X:{CardX(0)+18.,CardX(2)-18.}) Box(Root,{X,CardY+4,TableTop+12},{4,4,24},DarkTimber);
    for (int Card_=0;Card_<3;++Card_)
    {
        Card[Card_]=Scene(Root,FVector(CardX(Card_),CardY,TableTop+35));
        auto* K=Card[Card_].Get();
        CardFrame[Card_]=Box(K,{0,.6,0},{28,1,19},Card_==0 ? NineGrey : TenRed,.1f,.45f);
        Box(K,{0,-.2,0},{25,1,16},Paper,0.f,.7f);
        for (int S=0;S<5;++S)
            CardPip[Card_][S]=CoastBench::Solid(*this,K,Ball,{-9.6+4.8*S,-1.,0},{3.6,1.6,3.6},Slate,0.f,.35f);
    }

    // The quay cart on its little rails along the front of the bench.
    for (double Y:{CartY-7.,CartY+7.}) Box(Root,{(CartHome+CartAway)*.5-6.,Y,TableTop+.8},{CartAway-CartHome+70.,1.6,1.6},Steel,.7f,.38f);
    Cart=Scene(Root,FVector(CartHome,CartY,TableTop));
    auto* Car=Cart.Get();
    Box(Car,{0,0,8},{46,22,6},FColor(64,110,92),.1f,.5f);
    for (double X:{-16.,16.}) for (double Y:{-9.,9.})
        CoastBench::Solid(*this,Car,Tube,{X,Y,4},{8,3,8},Steel,.6f,.4f)->SetRelativeRotation(FRotator(0,0,90));
    CoastBench::Rod(*this,Car,{24,0,10},{34,0,24},1.2,DarkTimber);
    CoastBench::Rod(*this,Car,{34,-6,24},{34,6,24},1.2,DarkTimber);

    auto Light=[&](FVector At,float Lumens,FColor Tint,float Radius)
    {
        auto* L=Part<UPointLightComponent>(*this,Root);L->SetRelativeLocation(At);
        L->IntensityUnits=ELightUnits::Lumens;L->SetIntensity(Lumens);L->SetAttenuationRadius(700.f);
        L->SetLightColor(Tint);L->SetSourceRadius(Radius);L->SetCastShadows(false);
    };
    Light({0,-120,280},120.f,FColor(255,228,192),50.f);
    Light({-200,-120,190},40.f,FColor(196,222,240),60.f);
    Light({200,-120,190},40.f,FColor(196,222,240),60.f);
    (void)Ball;
}

void ACoastFifteenHarbor::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    auto* FiveCellMesh=Model(TEXT("Five"),TEXT("Study01_Cell"));
    for (int Id=0;Id<15;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Scale));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh,bool Centered)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,Mesh && Centered ? -Mesh->GetBoundingBox().GetCenter() : FVector::ZeroVector);
        };
        FifteenSkin[Id]=Body(Model(TEXT("Fifteen"),FString::Printf(TEXT("Cell%02d"),Id+1)),false);
        if (Fifteen::GroupForCell(Id,true)==10)
            TenSkin[Id]=Body(Model(TEXT("Ten"),FString::Printf(TEXT("Cell%02d"),Fifteen::IndexInGroup(Id)+1)),false);
        else FiveSkin[Id]=Body(FiveCellMesh,true);
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* F=Shape(*this,Root,Mesh,FVector::ZeroVector);
        F->SetRelativeScale3D(FVector(Scale));F->SetRelativeRotation(Facing);return F;
    };
    FifteenFace=Face(Model(TEXT("Fifteen"),TEXT("Features")));
    TenFace=Face(Model(TEXT("Ten"),TEXT("Features")));
    Standing[0]=Face(Model(TEXT("Five"),TEXT("Study01_StationaryFeatures")));
    Standing[1]=Face(Model(TEXT("Five"),TEXT("Study01_RaisedGlove")));
    Lying=Face(Model(TEXT("Five"),TEXT("CaseBrace")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Fifteen's workbench needs the prepared Fifteen, Ten and Five packages."));
}

void ACoastFifteenHarbor::PoseCast(float Dt)
{
    const auto& P=Puzzle;
    const int Next=int(P.Split)|(int(P.AtScreen)<<1)|(int(P.AtTray)<<2);
    auto End=[&](int Id)
    {
        if (!P.Split) return FifteenFloor+LocalFifteen(Id);
        const int K=Fifteen::IndexInGroup(Id);
        if (Fifteen::GroupForCell(Id,true)==10) return (P.AtScreen ? TenScreen : TenWait)+LocalTen(K);
        if (P.AtTray) return FVector(SlotX(K),FiveY,TableTop+Cell*.5);
        return FiveWait+LocalFive(K);
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(P.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<15;++Id) From[Id]=First ? End(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.8f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!P.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for (int Id=0;Id<15;++Id)
    {
        const FVector To=End(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // Splitting, the cells fly apart; afterwards Ten and Five each travel as one countable block.
        if (!From[Id].Equals(To,.5) && T<1.f) At.Z+=FMath::Sin(PI*U)*(bTransition ? 14.+2.*(Id/3) : 16.);
        Units[Id]->SetRelativeLocation(At);
        FifteenSkin[Id]->SetVisibility(bJoined);
        if (TenSkin[Id].IsValid()) TenSkin[Id]->SetVisibility(!bJoined);
        if (FiveSkin[Id].IsValid()) FiveSkin[Id]->SetVisibility(!bJoined);
    }
    const bool Swapping=bTransition && T>.025f && T<.96f;
    FifteenFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-LocalFifteen(0));
    FifteenFace->SetVisibility(bJoined && !Swapping);
    TenFace->SetRelativeLocation(Units[TenCell(0)]->GetRelativeLocation()-LocalTen(0));
    TenFace->SetVisibility(!bJoined && !Swapping);
    // Five stands on her lowest cell; lying along the tray, her middle cell carries the face.
    const bool Lie=P.Split && P.AtTray;
    for (auto& Piece:Standing)
    {
        Piece->SetRelativeLocation(Units[FiveCell(0)]->GetRelativeLocation()-FVector(0,0,78.*Scale));
        Piece->SetVisibility(!bJoined && !Swapping && !Lie && T>.96f);
    }
    Lying->SetRelativeLocation(Units[FiveCell(2)]->GetRelativeLocation()-FVector(0,0,78.*Scale));
    Lying->SetVisibility(!bJoined && !Swapping && Lie && T>.96f);
}

void ACoastFifteenHarbor::Draw(float Dt)
{
    const auto& P=Puzzle;
    const bool First=Pose<0;
    PoseCast(Dt);
    // Panels fold in pairs from the case end: the last pair of the screen goes in first.
    for (int I=0;I<10;++I)
    {
        const float Goal=I>=10-2*P.Folded ? 1.f : 0.f;
        Fold[I]=First ? Goal : FMath::FInterpConstantTo(Fold[I],Goal,Dt,1.f/.55f);
    }
    LidShut=First ? (P.Cased() ? 1.f : 0.f) : FMath::FInterpConstantTo(LidShut,P.Cased() && Fold[0]>.99f ? 1.f : 0.f,Dt,2.f);
    CartRun=First ? (P.CartTaken ? 1.f : 0.f) : FMath::FInterpConstantTo(CartRun,P.CartTaken ? 1.f : 0.f,Dt,1.f/2.5f);
    const float Hop=FMath::SmoothStep(0.f,1.f,FMath::Clamp(CartRun/.25f,0.f,1.f));
    const float Roll=FMath::SmoothStep(0.f,1.f,FMath::Clamp((CartRun-.25f)/.75f,0.f,1.f));
    const FVector CartAt(FMath::Lerp(CartHome,CartAway,double(Roll)),CartY,TableTop);
    Cart->SetRelativeLocation(CartAt);
    FVector CaseAt=FMath::Lerp(CaseHome,CartAt+FVector(-6,0,11),double(Hop));
    CaseAt.Z+=FMath::Sin(PI*Hop)*24.;
    Case->SetRelativeLocation(CaseAt);
    Lid->SetRelativeRotation(FQuat(FVector::XAxisVector,FMath::DegreesToRadians(-100.f*(1.f-LidShut))));
    for (int I=0;I<10;++I)
    {
        const float F=FMath::SmoothStep(0.f,1.f,Fold[I]);
        const FVector Open(PanelX(I),ScreenY+(I%2 ? 1.2 : -1.2),TableTop);
        const FVector Stored=CaseAt+FVector(0,-6.75+1.5*(9-I),3);
        FVector At=FMath::Lerp(Open,Stored,double(F));
        At.Z+=FMath::Sin(PI*F)*(PanelH*.6);
        Leaf[I]->SetRelativeLocationAndRotation(At,FRotator(0,FMath::Lerp(I%2 ? 8.f : -8.f,0.f,F),0));
    }
    // The tray shows the phrase Five is checking, or the exhibit's packed phrase.
    const auto Shown=PlayClock>=0.f ? Sounding : P.Split && P.AtTray && P.Offered[P.Choice] ? P.Options[P.Choice] :
        P.Packed ? P.Phrase : FCoastFifteenPuzzle::FPhrase{};
    const int Now=SoundingSlot();
    Tray.Show(Shown,Now,P.Split && P.AtTray);
    for (int K=0;K<5;++K)
    {
        const ENote S=Shown[K];
        const FLinearColor Base=S==ENote::Rest ? FiveCyan*.35f : SoundColor(S);
        CoastDockFinish(Lamp[K].Get(),Base,.3f,0.f,Now==K ? (S==ENote::Rest ? .6f : 3.2f) : .18f);
    }
    for (int C=0;C<3;++C)
    {
        Card[C]->SetVisibility(P.Offered[C],true);
        const bool Chosen=P.Split && P.AtTray && P.Choice==C;
        const bool Riding=P.Packed && P.PackedFrom==C && CartRun>0.f;
        FVector At(CardX(C),CardY,TableTop+35+(Chosen ? 3. : 0.));
        if (Riding) At=FMath::Lerp(At,CartAt+FVector(-6,-13,22),double(Hop));
        Card[C]->SetRelativeLocation(At);
        const bool Gold_=Chosen || (P.Packed && P.PackedFrom==C);
        CoastDockFinish(CardFrame[C].Get(),FLinearColor(Gold_ ? Gold : C==0 ? NineGrey : TenRed),.45f,.1f,Chosen ? .9f : Gold_ ? .25f : 0.f);
        for (int S=0;S<5;++S)
        {
            const ENote N=P.Options[C][S];
            CoastDockFinish(CardPip[C][S].Get(),N==ENote::Rest ? FLinearColor(Slate) : SoundColor(N),.35f,0.f,0.f);
        }
    }
}

int ACoastFifteenHarbor::SoundingSlot() const
{
    if (PlayClock<0.f) return -1;
    const int B=FMath::FloorToInt(PlayClock/Beat);
    return B<FCoastNinePuzzle::Slots ? B : -1;
}

void ACoastFifteenHarbor::StopPlaying()
{
    if (Voice) Voice->Stop();
    if (Cue) Cue->Stop();
    PlayClock=-1.f;bFifteenPlaying=false;
}

void ACoastFifteenHarbor::Play(const FCoastFifteenPuzzle::FPhrase& Phrase,bool WithFifteen)
{
    const int Slots=FCoastNinePuzzle::Slots;
    FCoastBenchSynth Synth(Beat*Slots+(WithFifteen ? 1.4f : .7f));
    for (int B=0;B<Slots;++B) if (Phrase[B]!=ENote::Rest) Synth.Note(B*Beat,Phrase[B]);
    if (WithFifteen) Synth.Chime(Slots*Beat);
    Cue->Stop();Voice->Stop();Voice->SetSound(Synth.Wave(this));Voice->Play();
    Sounding=Phrase;PlayClock=0.f;PlayLength=Beat*Slots+.35f;bFifteenPlaying=WithFifteen;
}

void ACoastFifteenHarbor::Preview(Action A)
{
    FCoastBenchSynth Synth(A==Action::Cart ? 2.6f : .9f);
    switch (A)
    {
    case Action::Fold:
        // Two paper panels clap together and slide into the case; the last pair latches the lid.
        Synth.Clasp(0.f,247.f);Synth.Tick(.1f,.7f);
        if (Puzzle.Cased()) {Synth.Clasp(.5f,147.f);Synth.Tick(.62f,.95f);}
        break;
    case Action::Unfold: Synth.Tick(0.f,.6f);Synth.Clasp(.08f,196.f); break;
    case Action::PreviousPhrase: case Action::NextPhrase: Synth.Tick(0.f,.55f); break;
    case Action::TenToScreen: case Action::FiveToTray: Synth.Clasp(0.f,262.f); break;
    case Action::Regroup: Synth.Clasp(0.f,330.f); break;
    case Action::Pack: Synth.Clasp(0.f,392.f);Synth.Clasp(.12f,523.f); break;
    case Action::Cart:
        for (int K=0;K<14;++K) Synth.Tick(.5f+K*.13f,.6f);
        Synth.Add(.45f,2.f,[&](float T,int At){return .8f*Synth.Low[At]*FMath::Min(1.f,T/.25f)*FMath::Min(1.f,(2.f-T)/.4f);});
        break;
    default: return;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
