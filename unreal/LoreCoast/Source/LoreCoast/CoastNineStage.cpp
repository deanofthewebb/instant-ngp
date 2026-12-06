#include "CoastNineBench.h"
#include "CoastDockFinish.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Math/RandomStream.h"
#include "Sound/SoundWaveProcedural.h"

using Nine=FCoastNinePuzzle;
using ENote=FCoastNinePuzzle::ESound;

namespace
{
// Toy scale shared with the crew at the map room; one 80 cm cell is 21.6 cm here.
constexpr double Scale=.27, Cell=80.*Scale, TableTop=72., TrayY=8., FiveY=33.;
constexpr double WheelX=104., WheelY=30., WheelHub=TableTop+124.*Scale, WheelRadius=11.;
constexpr float Beat=.46f;
const FColor Timber(184,134,90),DarkTimber(122,84,56),Brass(188,143,80),Teal(34,94,89),Stone(198,186,160),
    Felt(38,58,61),Rope(171,137,92),Sea(64,152,196),Foam(206,232,240),Gold(232,182,74),Slate(54,63,72);
const FLinearColor CountGreen(FColor(100,216,29)),FiveCyan(FColor(92,207,234));

double SlotX(int K) { return (2-K)*Cell; }
FVector LocalNine(int Id) { return FVector((1-Id%3)*80.*Scale,0,(76.+80.*(Id/3))*Scale); }
FVector LocalFour(int K) { return FVector((K%2 ? -40. : 40.)*Scale,0,(76.+80.*(K/2))*Scale); }

template<class T> T* Part(AActor& A,USceneComponent* Parent)
{
    T* C=NewObject<T>(&A);A.AddInstanceComponent(C);C->SetupAttachment(Parent);C->RegisterComponent();return C;
}
UStaticMeshComponent* Shape(AActor& A,USceneComponent* Parent,UStaticMesh* Mesh,FVector Position)
{
    auto* C=Part<UStaticMeshComponent>(A,Parent);C->SetStaticMesh(Mesh);C->SetRelativeLocation(Position);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCanEverAffectNavigation(false);return C;
}
UStaticMesh* Model(const TCHAR* Role,const FString& Suffix)
{
    const FString Name=FString::Printf(TEXT("SM_Coast%s_%s"),Role,*Suffix);
    return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Coast/Characters/%s/%s.%s"),Role,*Name,*Name));
}
FLinearColor SoundColor(ENote S)
{
    switch (S)
    {
    case ENote::Knock: return FLinearColor(FColor(236,150,62));
    case ENote::Slap: return FLinearColor(FColor(76,170,232));
    case ENote::Reply: return FLinearColor(FColor(244,204,88));
    default: return FLinearColor(FColor(40,46,50));
    }
}
}

void ACoastNineBench::Build()
{
    auto* Root=GetRootComponent();
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Tube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Horn=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone"));
    auto Solid=[&](USceneComponent* P,UStaticMesh* M,FVector At,FVector Size,FColor Color,float Metal=0.f,float Rough=.56f)
    {
        auto* C=Shape(*this,P,M,At);C->SetRelativeScale3D(Size/100.);
        CoastDockFinish(C,FLinearColor(Color),Rough,Metal);return C;
    };
    auto Rod=[&](USceneComponent* P,FVector A,FVector B,double Radius,FColor Color)
    {
        auto* C=Solid(P,Tube,(A+B)*.5,{2.*Radius,2.*Radius,(B-A).Size()},Color,.5f,.42f);
        C->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::UpVector,(B-A).GetSafeNormal()));return C;
    };

    // A sheltered listening booth: timber deck, slatted back wall, two cheeks and a fascia.
    Solid(Root,Cube,{0,20,-5},{560,300,10},Stone);
    Solid(Root,Cube,{0,102,150},{560,14,300},DarkTimber);
    for (int I=0;I<23;++I)
        Solid(Root,Cube,{-264.+I*24.,94,150},{15,4,296},Timber,0.f,.62f);
    for (double X:{-272.,272.})
        Solid(Root,Cube,{X,30,150},{16,150,300},DarkTimber);
    Solid(Root,Cube,{0,40,292},{560,130,16},Teal);
    Solid(Root,Cube,{0,-24,276},{560,10,26},Brass,.45f,.4f);
    // Three brass listening horns along the wall, their bells turned to the bench.
    for (int I=0;I<3;++I)
    {
        const double X=-120.+I*120.,Z=196.+(I==1?16.:0.);
        auto* Bell=Solid(Root,Horn,{X,74,Z},{46,46,58},Brass,.62f,.34f);
        Bell->SetRelativeRotation(FRotator(-90.+(I-1)*8.,0,0));
        Rod(Root,{X,94,Z},{X,84,Z},3.,Brass);
    }
    auto Light=[&](FVector At,float Lumens,FColor Tint,float Radius)
    {
        auto* L=Part<UPointLightComponent>(*this,Root);L->SetRelativeLocation(At);
        L->IntensityUnits=ELightUnits::Lumens;L->SetIntensity(Lumens);L->SetAttenuationRadius(620.f);
        L->SetLightColor(Tint);L->SetSourceRadius(Radius);L->SetCastShadows(false);
    };
    // A warm key over the bench and a cool fill from the harbor side keep both cell colors readable.
    Light({30,-70,240},80.f,FColor(255,224,186),40.f);
    Light({-170,-150,170},34.f,FColor(196,222,240),60.f);

    // The listening bench and its phrase tray, one brass cup for each of Five's cells.
    Solid(Root,Cube,{0,28,TableTop-3},{320,72,6},Timber,0.f,.5f);
    Solid(Root,Cube,{0,-7,TableTop-7},{320,4,10},DarkTimber);
    for (double X:{-150.,150.}) for (double Y:{2.,56.})
        Solid(Root,Cube,{X,Y,(TableTop-6.)*.5},{7,7,TableTop-6.},DarkTimber);
    Solid(Root,Cube,{0,TrayY,TableTop+1},{5*Cell+12,20,2},Felt);
    for (int K=0;K<5;++K)
    {
        Cup[K]=Solid(Root,Tube,{SlotX(K),TrayY,TableTop+2.5},{15,15,3},Brass,.55f,.38f);
        auto* Holder=Part<USceneComponent>(*this,Root);Holder->SetRelativeLocation({SlotX(K),TrayY,TableTop+4});
        // Rope knock: a timber block in a coil of rope.
        auto* Knock=Solid(Holder,Cube,{0,0,4.5},{10,8,9},Timber);
        Solid(Knock,Tube,{0,0,-35},{130,150,18},Rope);
        // Water slap: a drop over a splash.
        auto* Slap=Solid(Holder,Ball,{0,0,5.5},{9,9,11},Sea,.05f,.2f);
        Solid(Slap,Tube,{0,0,-45},{150,150,10},Foam);
        // Ferry reply: a small brass horn, its bell up.
        auto* Reply=Solid(Holder,Horn,{0,0,6},{8,8,12},Gold,.6f,.32f);
        Reply->SetRelativeRotation(FRotator(180,0,0));
        Solid(Reply,Ball,{0,0,52},{40,40,40},Gold,.6f,.32f);
        Token[K][0]=Knock;Token[K][1]=Slap;Token[K][2]=Reply;
    }
    Marker=Solid(Root,Horn,{0,TrayY,TableTop+24},{6,6,8},Gold,.4f,.3f);
    Marker->SetRelativeRotation(FRotator(180,0,0));

    // The pulse strip on the bench front: four count-in lamps by the wheel, then one per slot.
    for (int B=0;B<Nine::Beats;++B)
    {
        const double X=B<Nine::CountIn ? 104.-12.*B : SlotX(B-Nine::CountIn);
        Lamp[B]=Solid(Root,Ball,{X,-9.5,TableTop-7},{5.5,3,5.5},Slate,0.f,.3f);
    }

    // Four's pulse wheel: four spokes on a post at the end of the bench.
    Rod(Root,{WheelX,WheelY+6,TableTop},{WheelX,WheelY+6,WheelHub},1.8,Teal);
    Solid(Root,Tube,{WheelX,WheelY+6,TableTop+2},{22,22,4},Brass,.5f,.4f);
    Wheel=Part<USceneComponent>(*this,Root);Wheel->SetRelativeLocation({WheelX,WheelY,WheelHub});
    for (int J=0;J<16;++J)
    {
        const double A=J*2*PI/16.,B=(J+1)*2*PI/16.;
        const FVector End(WheelRadius*FMath::Cos(A),0,WheelRadius*FMath::Sin(A));
        Rod(Wheel.Get(),End,{WheelRadius*FMath::Cos(B),0,WheelRadius*FMath::Sin(B)},.8,Brass);
        if (J%4==0)
        {
            Rod(Wheel.Get(),FVector::ZeroVector,End,.7,Teal);
            Solid(Wheel.Get(),Ball,End*1.18,{3.4,3.4,3.4},FColor(100,216,29),0.f,.4f);
        }
    }
    Solid(Wheel.Get(),Ball,FVector::ZeroVector,{5,5,5},Brass,.6f,.3f);
    // The crew works on the bench top: Four at the wheel end, Nine and the waiting friends at the other.
    WheelFloor={WheelX,WheelY,TableTop};
    FourFloor={WheelX+111.*Scale,WheelY+18.*Scale,TableTop};
    FiveFloor={-128.,30.,TableTop};FourIdle={-84.,30.,TableTop};NineFloor={-102.,30.,TableTop};
}

void ACoastNineBench::BuildCast()
{
    auto* Root=GetRootComponent();
    float Yaw=180.f;
    if (auto* Known=Model(TEXT("Two"),TEXT("Dock_SignalFace")))
        Yaw=FMath::GridSnap(-90.-Known->GetBoundingBox().GetCenter().Rotation().Yaw,90.);
    Facing=FRotator(0,Yaw,0).Quaternion();
    auto* FiveCell=Model(TEXT("Five"),TEXT("Study01_Cell"));
    auto* FourCell=Model(TEXT("Four"),TEXT("CanopyCell"));
    for (int Id=0;Id<9;++Id)
    {
        Units[Id]=Part<USceneComponent>(*this,Root);
        Units[Id]->SetRelativeScale3D(FVector(Scale));Units[Id]->SetRelativeRotation(Facing);
        auto Body=[&](UStaticMesh* Mesh)
        {
            bArt &= Mesh!=nullptr;
            return Shape(*this,Units[Id].Get(),Mesh,Mesh ? -Mesh->GetBoundingBox().GetCenter() : FVector::ZeroVector);
        };
        NineSkin[Id]=Body(Model(TEXT("Nine"),FString::Printf(TEXT("Cell%02d"),Id+1)));
        SplitSkin[Id]=Body(Nine::InFour(Id) ? FourCell : FiveCell);
    }
    auto Face=[&](UStaticMesh* Mesh)
    {
        bArt &= Mesh!=nullptr;
        auto* C=Shape(*this,Root,Mesh,FVector::ZeroVector);
        C->SetRelativeScale3D(FVector(Scale));C->SetRelativeRotation(Facing);return C;
    };
    NineFace=Face(Model(TEXT("Nine"),TEXT("Features")));
    FiveStanding[0]=Face(Model(TEXT("Five"),TEXT("Study01_StationaryFeatures")));
    FiveStanding[1]=Face(Model(TEXT("Five"),TEXT("Study01_RaisedGlove")));
    FiveLying=Face(Model(TEXT("Five"),TEXT("CaseBrace")));
    FourFace=Face(Model(TEXT("Four"),TEXT("CanopyFeatures")));
    if (!bArt) UE_LOG(LogTemp,Error,TEXT("Nine's listening bench needs the prepared Nine, Five and Four packages."));
}

void ACoastNineBench::PoseCast(float Dt)
{
    const int Next=int(Puzzle.Split)|(int(Puzzle.FiveOnTray)<<1)|(int(Puzzle.FourOnWheel)<<2);
    auto End=[&](int Id)
    {
        if (!Puzzle.Split) return NineFloor+LocalNine(Id);
        const int K=Nine::IndexInGroup(Id);
        if (Nine::InFour(Id)) return (Puzzle.FourOnWheel ? FourFloor : FourIdle)+LocalFour(K);
        if (Puzzle.FiveOnTray) return FVector(SlotX(K),FiveY,TableTop+Cell*.5);
        return FiveFloor+FVector(0,0,(78.+80.*(4-K))*Scale);
    };
    if (Pose!=Next)
    {
        const bool First=Pose<0;
        bTransition=!First && (int(Puzzle.Split)!=(Pose&1));
        Pose=Next;CastTime=First ? 1.f : 0.f;
        for (int Id=0;Id<9;++Id) From[Id]=First ? End(Id) : Units[Id]->GetRelativeLocation();
    }
    CastTime+=Dt;
    const float T=FMath::Clamp(CastTime/.8f,0.f,1.f);
    const float U=FMath::SmoothStep(0.f,1.f,T);
    bJoined=!Puzzle.Split;
    if (bTransition && T<.49f) bJoined=!bJoined;
    for (int Id=0;Id<9;++Id)
    {
        const FVector To=End(Id);
        FVector At=FMath::Lerp(From[Id],To,U);
        // Each group travels as one countable shape; cells lift clear of the bench edge.
        if (!From[Id].Equals(To,.5)) At.Z+=FMath::Sin(PI*U)*(Nine::InFour(Id) ? 10. : 16.);
        // While Nine plays, the square breathes with each counted beat.
        if (bJoined && bNinePlaying && PlayClock>=0.f)
            At.Z+=1.6*FMath::Max(0.f,FMath::Sin(2.f*PI*PlayClock/Beat));
        Units[Id]->SetRelativeLocation(At);
        NineSkin[Id]->SetVisibility(bJoined);SplitSkin[Id]->SetVisibility(!bJoined);
    }
    const bool Settled=T<.025f || T>.96f;
    NineFace->SetRelativeLocation(Units[0]->GetRelativeLocation()-LocalNine(0));
    NineFace->SetVisibility(Settled && bJoined);
    // Four's lower-left cell is Nine's center cell (4).
    FourFace->SetRelativeLocation(Units[4]->GetRelativeLocation()-LocalFour(0));
    FourFace->SetVisibility(Settled && !bJoined);
    // Five's floor sits below her lowest standing cell (2), or under her middle lying cell (0).
    const bool Lying=Puzzle.FiveOnTray;
    for (auto& Piece:FiveStanding)
    {
        Piece->SetRelativeLocation(Units[2]->GetRelativeLocation()-FVector(0,0,78.*Scale));
        Piece->SetVisibility(Settled && !bJoined && !Lying);
    }
    FiveLying->SetRelativeLocation(Units[0]->GetRelativeLocation()-FVector(0,0,78.*Scale));
    FiveLying->SetVisibility(Settled && !bJoined && Lying);
}

void ACoastNineBench::Draw(float Dt)
{
    PoseCast(Dt);
    const int Now=SoundingBeat();
    // Four turns the wheel a quarter for every counted pulse.
    const float Goal=PlayClock>=0.f ? 90.f*FMath::Min(4.f,PlayClock/Beat) : 0.f;
    WheelAngle=PlayClock>=0.f ? Goal : FMath::FInterpTo(WheelAngle,0.f,Dt,3.f);
    Wheel->SetRelativeRotation(FRotator(-WheelAngle,0,0));
    const auto& Shown=PlayClock>=0.f ? Sounding : Puzzle.Draft;
    for (int K=0;K<5;++K)
    {
        const int Kind=int(Shown[K])-1;
        const bool Up=Now==Nine::CountIn+K;
        for (int I=0;I<3;++I)
        {
            Token[K][I]->SetVisibility(Kind==I,true);
            if (Kind==I) Token[K][I]->SetRelativeLocation(FVector(0,0,(I==0?4.5:I==1?5.5:6.)+(Up?3.5:0.)));
        }
        CoastDockFinish(Cup[K].Get(),FLinearColor(Brass),.38f,.55f,
            (Puzzle.Split && Puzzle.FiveOnTray) || Up ? (Up ? 1.6f : .18f) : 0.f);
    }
    for (int B=0;B<Nine::Beats;++B)
    {
        const bool Count=B<Nine::CountIn;
        const ENote S=Count ? ENote::Rest : Shown[B-Nine::CountIn];
        const bool Lit=Now==B;
        const bool Station=Count ? (Puzzle.FourOnWheel || bJoined) : (Puzzle.FiveOnTray || bJoined);
        const FLinearColor Base=Count ? CountGreen : (S==ENote::Rest ? FiveCyan*.35f : SoundColor(S));
        CoastDockFinish(Lamp[B].Get(),Station ? Base : FLinearColor(Slate),.3f,0.f,
            Lit ? (S==ENote::Rest && !Count ? .6f : 3.2f) : (Station ? .22f : 0.f));
    }
    const bool Choosing=Puzzle.Split && Puzzle.FiveOnTray && PlayClock<0.f;
    Marker->SetVisibility(Choosing);
    if (Choosing)
        Marker->SetRelativeLocation({SlotX(Puzzle.Cursor),TrayY,TableTop+26+1.5*FMath::Sin(GetWorld()->GetTimeSeconds()*4.)});
}

int ACoastNineBench::SoundingBeat() const
{
    if (PlayClock<0.f) return -1;
    const int B=FMath::FloorToInt(PlayClock/Beat);
    return B<Nine::Beats ? B : -1;
}

void ACoastNineBench::StopPlaying()
{
    if (Voice) Voice->Stop();
    if (Cue) Cue->Stop();
    PlayClock=-1.f;bNinePlaying=false;
}

namespace
{
// The bench's sounds, synthesized at 24 kHz into one mono buffer.
struct FBenchSynth
{
    static constexpr int Rate=24000;
    TArray<float> Mix,Low;
    explicit FBenchSynth(float Seconds)
    {
        const int Total=FMath::CeilToInt(Rate*Seconds);
        Mix.SetNumZeroed(Total);Low.SetNumUninitialized(Total);
        FRandomStream Noise(91);float Filtered=0.f;
        for (int I=0;I<Total;++I) {Filtered+=.18f*(Noise.FRandRange(-1.f,1.f)-Filtered);Low[I]=Filtered;}
    }
    template<class F> void Add(float Start,float Length,F&& Synth)
    {
        const int First=FMath::RoundToInt(Start*Rate),Count=FMath::RoundToInt(Length*Rate);
        for (int I=0;I<Count && First+I<Mix.Num();++I) Mix[First+I]+=Synth(float(I)/Rate,First+I);
    }
    // A wooden pawl clicks over a spoke.
    void Tick(float Start,float Gain=1.f)
    {
        Add(Start,.09f,[&](float T,int At)
        {
            return Gain*(.5f*FMath::Exp(-T*85.f)*(.55f*FMath::Sin(2*PI*1750*T)+.3f*FMath::Sin(2*PI*2630*T))+
                1.2f*Low[At]*FMath::Exp(-T*260.f));
        });
    }
    // A felt pad settles: the sound of choosing a rest, or a friend taking a station.
    void Clasp(float Start,float Pitch)
    {
        Add(Start,.18f,[&](float T,int At)
        {
            return FMath::Exp(-T*34.f)*(.26f*FMath::Sin(2*PI*Pitch*T)+.8f*Low[At]*FMath::Exp(-T*60.f));
        });
    }
    void Note(float Start,ENote Kind)
    {
        switch (Kind)
        {
        case ENote::Knock:
            Add(Start,.32f,[&](float T,int At)
            {
                // Rope-wrapped timber struck once against a bollard.
                return FMath::Exp(-T*24.f)*(.62f*FMath::Sin(2*PI*142*T)+.22f*FMath::Sin(2*PI*356*T))+
                    1.4f*Low[At]*FMath::Exp(-T*75.f);
            });
            break;
        case ENote::Slap:
            Add(Start,.42f,[&](float T,int At)
            {
                // A small wave meets the quay wall: a short burst of water and a low thump.
                const float Env=FMath::Min(1.f,T/.004f)*FMath::Exp(-T*13.f);
                return 2.4f*Env*Low[At]*(.6f+.4f*FMath::Sin(2*PI*9.f*T))+.28f*FMath::Sin(2*PI*78*T)*FMath::Exp(-T*20.f);
            });
            break;
        case ENote::Reply:
        {
            float Phase[2]={0.f,0.f};
            Add(Start,.44f,[&](float T,int At)
            {
                // The ferry's twin reeds, shortened to one beat.
                const float Breath=(1.f-FMath::Exp(-T/.04f))*FMath::Exp(-FMath::Max(0.f,T-.28f)/.055f);
                float Sum=0.f;
                const float Hz[2]={191.f,240.4f};
                for (int V=0;V<2;++V)
                {
                    Phase[V]+=2*PI*Hz[V]*(.985f+.015f*Breath)/Rate;
                    const float P=Phase[V];
                    Sum+=(V?.61f:1.f)*(FMath::Sin(P)+.48f*FMath::Sin(2*P+.14f)+.26f*FMath::Sin(3*P)+.12f*FMath::Sin(5*P));
                }
                return .42f*FMath::Tanh(.75f*Sum+.12f*Low[At])*Breath;
            });
            break;
        }
        default: Clasp(Start,96.f); break;
        }
    }
    // Nine closes the phrase with a soft two-note chime.
    void Chime(float Start)
    {
        Add(Start,1.3f,[&](float T,int)
        {
            return .16f*FMath::Exp(-T*3.2f)*(FMath::Sin(2*PI*523.25f*T)+.7f*FMath::Sin(2*PI*783.99f*T));
        });
    }
    USoundWaveProcedural* Wave(UObject* Outer) const
    {
        TArray<int16> PCM;PCM.SetNumUninitialized(Mix.Num());
        for (int I=0;I<Mix.Num();++I) PCM[I]=int16(FMath::Clamp(Mix[I],-.95f,.95f)*30000.f);
        auto* Sound=NewObject<USoundWaveProcedural>(Outer);
        Sound->SetSampleRate(Rate);Sound->NumChannels=1;Sound->Duration=float(Mix.Num())/Rate;
        Sound->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
        return Sound;
    }
};
}

void ACoastNineBench::Play(const FCoastNinePuzzle::FPhrase& Phrase,bool WithNine)
{
    FBenchSynth Synth(Beat*Nine::Beats+(WithNine ? 1.4f : .7f));
    for (int B=0;B<Nine::CountIn;++B) Synth.Tick(B*Beat);
    for (int K=0;K<5;++K)
        if (Phrase[K]!=ENote::Rest) Synth.Note((Nine::CountIn+K)*Beat,Phrase[K]);
    if (WithNine) Synth.Chime(Nine::Beats*Beat);
    Cue->Stop();Voice->Stop();Voice->SetSound(Synth.Wave(this));Voice->Play();
    Sounding=Phrase;PlayClock=0.f;PlayLength=Beat*Nine::Beats+.35f;bNinePlaying=WithNine;
}

void ACoastNineBench::Preview(FCoastNinePuzzle::EAction Action)
{
    using A=FCoastNinePuzzle::EAction;
    FBenchSynth Synth(.5f);
    switch (Action)
    {
    case A::Knock: case A::Slap: case A::Reply: case A::Rest: Synth.Note(0.f,FCoastNinePuzzle::SoundFor(Action)); break;
    case A::Previous: case A::Next: Synth.Tick(0.f,.55f); break;
    case A::FourToWheel: Synth.Tick(0.f); Synth.Tick(.11f,.7f); break;
    case A::FiveToTray: case A::Regroup: Synth.Clasp(0.f,Action==A::Regroup ? 330.f : 262.f); break;
    case A::Keep: Synth.Clasp(0.f,392.f); Synth.Clasp(.12f,523.f); break;
    default: return;
    }
    Cue->Stop();Cue->SetSound(Synth.Wave(this));Cue->Play();
}
