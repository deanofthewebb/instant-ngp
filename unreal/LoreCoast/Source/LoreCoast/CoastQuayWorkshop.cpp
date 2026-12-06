#include "CoastCrewDock.h"
#include "CoastDockFinish.h"
#include "CoastQuayInstruments.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundWaveProcedural.h"

#define LOCTEXT_NAMESPACE "CoastQuayWorkshop"
namespace
{
using FTake = FCoastQuayScore::FTake;
using EMaker = FCoastQuayScore::EMaker;
constexpr float NoteLength = .29f;
constexpr float MoveTime = .60f;
constexpr float PaperSettleSeconds = .40f;
constexpr float BenchFiveScale = .16f;
const FVector BenchFiveFeet(-22,1,.4);

template<class T>
T* QuayPart(AActor& Owner, USceneComponent* Parent, FName Name)
{
    T* Part=NewObject<T>(&Owner,Name);
    Part->SetupAttachment(Parent);
    Owner.AddInstanceComponent(Part);
    Part->RegisterComponent();
    return Part;
}

FVector CellAt(const FTake& Take,int Position)
{
    const int Group=Take.PhraseAt(Position);
    const double X=(4.*19.+(Take.Count()-1)*8.)*.5 - Position*19. - Group*8.;
    // The small arc keeps the far faces in sight and a visible gap between phrases.
    return FVector(X,-4.+.0013*X*X,9.0);
}

FVector BenchCellAt(const FTake& Take,int Position,bool HasFiveArt)
{
    if (HasFiveArt && Take.Count()==1)
        return BenchFiveFeet+FVector(0,0,(78.+80.*Position)*BenchFiveScale);
    return CellAt(Take,Position);
}

FLinearColor CellColor(int Id)
{
    const FColor Blues[]={{43,161,220},{49,171,226},{38,154,214},{46,165,221},{54,175,229}};
    return FLinearColor(Blues[Id]);
}
}

void ACoastCrewDock::LoadQuay()
{
    const FString Slot=SaveSlot+TEXT("_Quay01");
    if (!Crew.HasFive() || !UGameplayStatics::DoesSaveGameExist(Slot,0)) return;
    TArray<uint8> Bytes;
    FCoastQuayScore::FRecord Record{};
    if (UGameplayStatics::LoadDataFromSlot(Bytes,Slot,0) && Bytes.Num()==int32(Record.size()))
    {
        FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
        if (FCoastQuayScore::Decode(Record,Quay))
        {
            UE_LOG(LogTemp,Display,TEXT("Quay restore: bench=%d maker=%d cuts=%u kept=%u"),
                int(Quay.AtBench),int(Quay.Maker),unsigned(Quay.Draft.Cuts),unsigned(Quay.Saved));
            return;
        }
    }
    bQuayReadOnly=true;
    UE_LOG(LogTemp,Warning,TEXT("Quay workshop save is unreadable. Preserving original slot."));
}

void ACoastCrewDock::SaveQuay()
{
    if (bQuayReadOnly) return;
    const auto Data=Quay.Encode();
    TArray<uint8> Bytes;
    Bytes.Append(Data.data(),int32(Data.size()));
    bQuayWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,SaveSlot+TEXT("_Quay01"),0);
    if (bQuayWriteFailed) UE_LOG(LogTemp,Warning,TEXT("Quay workshop could not save this visit."));
}

void ACoastCrewDock::BuildQuay()
{
    if (QuaySet) return;
    DockFiveTransform=FiveFeatures->GetRelativeTransform();
    QuaySet=QuayPart<USceneComponent>(*this,GetRootComponent(),TEXT("QuayTheatre"));
    UStaticMesh* Cube=PassengerCube;
    auto* Wood = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Coast/Materials/M_CoastTimber.M_CoastTimber"));
    const FColor Timber(106,71,45), Brass(175,131,64), Paper(217,205,170);
    auto Box=[&](FName Name,FVector Position,FVector Size,FColor Color)
    {
        auto* Mesh=QuayPart<UStaticMeshComponent>(*this,QuaySet,Name);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetStaticMesh(Cube);
        Mesh->SetRelativeLocation(Position);
        Mesh->SetRelativeScale3D(Size/100.);
        if (Color == Timber && Wood)
            Mesh->SetMaterial(0, Wood);
        else if (Color == Brass)
            CoastDockFinish(Mesh, FLinearColor(Color), .38f, .69f);
        else
            CoastDockFinish(Mesh, FLinearColor(Color), .78f);
        return Mesh;
    };
    // The narrow finger pier carries a removable extension for the theatre.
    Box(TEXT("BenchPlatform"),{0,43,-2.0},{153,35,4},Timber);
    for (const int Side : {-1,1})
        Box(Side>0 ? TEXT("PortBearer") : TEXT("StarboardBearer"),{Side*60.,25,-5},{6,72,6},Timber);
    Box(TEXT("Worktop"),{0,44,15},{146,39,3},Timber);
    for (const int Side : {-1,1})
    {
        Box(Side>0 ? TEXT("PortLeg") : TEXT("StarboardLeg"),{Side*61.,44,7},{5,25,14},Timber);
        Box(Side>0 ? TEXT("PortRail") : TEXT("StarboardRail"),{Side*70.,60,39},{2.8,3,46},Brass);
    }
    auto* Screen=Box(TEXT("TheatreScreen"),{0,61,39},{137,1.2,44},Paper);
    Box(TEXT("TheatreSill"),{0,59.8,18.4},{139,3.2,3.6},Timber);
    Box(TEXT("TheatreHeader"),{0,60,62},{143,3,2.5},Timber);
    QuayPaper=QuayPart<USceneComponent>(*this,QuaySet,TEXT("PaperFerryAtBench"));
    auto* Hull=QuayPart<UDynamicMeshComponent>(*this,QuayPaper,TEXT("WorkshopHull"));
    for (int I=0; I<2; ++I)
    {
        auto* Fold=QuayPart<UDynamicMeshComponent>(*this,QuayPaper,I ? TEXT("WorkshopFarFold") : TEXT("WorkshopNearFold"));
        QuayFolds.Add(Fold);
    }
    auto* Device=QuayPart<UDynamicMeshComponent>(*this,QuaySet,TEXT("WorkshopRecorder"));
    CoastBuildQuayInstruments(this,Hull,QuayFolds,Device);
    Device->SetRelativeLocationAndRotation({-57,37,16.5},FRotator(0,-22,0));
    Device->SetRelativeScale3D(FVector(1.35));
    auto* Light=QuayPart<UPointLightComponent>(*this,QuaySet,TEXT("PaperTheatreLight"));
    // A footlight behind the line of performers sends the window pattern up
    // onto the cloth. Its aperture, ray origin and the projection agree.
    const FVector Footlight(12,5,17);
    Box(TEXT("FootlightStem"),Footlight-FVector(0,1.5,8.5),{2,2,17},Brass);
    Box(TEXT("FootlightCase"),Footlight-FVector(0,2.3,0),{5.2,4.2,4.4},Brass);
    auto* Aperture=Box(TEXT("FootlightLens"),Footlight,{3.9,.35,2.9},Paper);
    CoastDockFinish(Aperture,FLinearColor(FColor(255,215,151)),.32f,.05f,.45f);
    Light->SetRelativeLocation(Footlight);
    Light->IntensityUnits=ELightUnits::Lumens;
    Light->SetIntensity(39.f);
    Light->SetAttenuationRadius(128.f);
    Light->SetSourceRadius(3.f);
    Light->SetCastShadows(false);
    Light->SetLightColor(FLinearColor(FColor(255,232,180)));
    auto* Shadow=QuayPart<UDynamicMeshComponent>(*this,Screen,TEXT("PaperShadowOnLinen"));
    PaperProjection.Initialize(Light,Screen,Shadow,Hull,QuayFolds);
    QuayAudio=QuayPart<UAudioComponent>(*this,QuaySet,TEXT("PostcardPlayer"));
    QuayAudio->bAutoActivate=false;
    QuayAudio->SetVolumeMultiplier(.60f);
    QuayPulseLight=QuayPart<UPointLightComponent>(*this,QuaySet,TEXT("PlayingCellLight"));
    QuayPulseLight->IntensityUnits=ELightUnits::Lumens;
    QuayPulseLight->SetIntensity(30.f);
    QuayPulseLight->SetAttenuationRadius(28.f);
    QuayPulseLight->SetCastShadows(false);
    QuayPulseLight->SetLightColor(FLinearColor(FColor(181,232,255)));
    for (int I=0; I<5; ++I)
    {
        auto* Number=QuayPart<UTextRenderComponent>(*this,QuaySet,*FString::Printf(TEXT("Phrase%d"),I));
        Number->SetHorizontalAlignment(EHTA_Center);
        Number->SetRelativeRotation(FRotator(0,-90,0));
        Number->SetVerticalAlignment(EVRTA_TextCenter);
        Number->SetWorldSize(8.8f);
        QuayNumbers.Add(Number);

        auto* Plate=QuayPart<UStaticMeshComponent>(*this,QuaySet,*FString::Printf(TEXT("PhrasePlate%d"),I));
        Plate->SetStaticMesh(Cube);
        Plate->SetRelativeScale3D(FVector(.105f,.012f,.106f));
        Plate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Plate->SetCanEverAffectNavigation(false);
        CoastDockFinish(Plate,FLinearColor(FColor(24,43,49)),.66f,.08f);
        QuayNumberPlates.Add(Plate);
    }
}

void ACoastCrewDock::ToggleQuay()
{
    if (IsQuayWorkshopOpen())
    {
        StopQuay();
        Quay.AtBench=false;
        QuaySet->SetVisibility(false,true);
        FiveFeatures->SetRelativeTransform(DockFiveTransform);
        for (int I=0;I<5;++I)
        {
            Cells[I]->SetMaterial(0,nullptr);
            Cells[I]->SetStaticMesh(PassengerCube);
            Cells[I]->SetRelativeRotation(FRotator::ZeroRotator);
            Cells[I]->SetRelativeScale3D(FVector(.19f));
            CoastDockFinish(Cells[I], I<2 ? FLinearColor(.92f,.27f,.035f) : FLinearColor(1.f,.73f,.09f));
        }
        RefreshBoard(false);
    }
    else
    {
        Quay.AtBench=true;
        QuayNotice=FText::GetEmpty();
        RefreshBoard(false);
        RefreshQuay();
    }
    SaveQuay();
    UE_LOG(LogTemp,Display,TEXT("Quay bench %s; dock Five earned=%d"),
        Quay.AtBench ? TEXT("open") : TEXT("closed"),int(Crew.HasFive()));
}

void ACoastCrewDock::RefreshQuay(bool Animate)
{
    if (!IsQuayWorkshopOpen()) return;
    BuildQuay();
    QuaySet->SetVisibility(true,true);
    if (auto* Cam=FindComponentByClass<UCameraComponent>())
    {
        const FVector Eye(4,-218,113), Target(0,12,21);
        Cam->SetRelativeLocationAndRotation(Eye,(Target-Eye).Rotation());
        Cam->SetFieldOfView(57.f);
    }
    const FTake& Take=PulseIndex>=0 ? Playback : Quay.Draft;
    const bool Playing=PulseIndex>=0;
    const bool HasFiveArt=FiveCellMesh && FiveFeatures->GetStaticMesh();
    const bool Formed=HasFiveArt && Take.Count()==1;
    FiveFeatures->SetVisibility(Formed && !Animate, true);
    if (Formed)
    {
        FiveFeatures->SetRelativeLocationAndRotation(BenchFiveFeet,FiveFacing);
        FiveFeatures->SetRelativeScale3D(FVector(BenchFiveScale));
    }
    QuayTravel=Animate ? 0.f : 1.f;
    for (const auto& Num : Numerals) Num->SetVisibility(false);
    for (int G=0; G<5; ++G)
    {
        auto* Num=QuayNumbers[G].Get();
        const bool Visible = G<Take.Count() && !Animate && !Formed;
        Num->SetVisibility(Visible);
        QuayNumberPlates[G]->SetVisibility(Visible);
        if (G>=Take.Count()) continue;
        FVector Center=FVector::ZeroVector;
        for (int I=0; I<5; ++I) if (Take.PhraseAt(I)==G) Center+=CellAt(Take,I);
        Center/=Take.Length(G);
        const FVector PlateCenter=Center+FVector(0,6.,14.8);
        QuayNumberPlates[G]->SetRelativeLocation(PlateCenter);
        Num->SetRelativeLocation(PlateCenter+FVector(0,-.75,0));
        Num->SetText(FText::AsNumber(Take.Length(G)));
        Num->SetTextRenderColor((Playing ? Take.PhraseAt(PulseIndex)==G : Quay.Selected==G)
            ? FColor(255,218,104) : FColor(219,239,239));
    }
    for (int Pos=0; Pos<5; ++Pos)
    {
        const int Id=Take.Ids[Pos];
        auto* Cell=Cells[Id].Get();
        UStaticMesh* Body=HasFiveArt ? FiveCellMesh.Get() : PassengerCube.Get();
        if (Cell->GetStaticMesh()!=Body)
        {
            Cell->SetMaterial(0,nullptr);
            Cell->SetStaticMesh(Body);
        }
        if (Formed) Cell->SetMaterial(0,nullptr);
        Cell->SetRelativeRotation(HasFiveArt ? FiveFacing : FRotator::ZeroRotator);
        const float LooseScale = HasFiveArt ? 17.8f/80.f : .178f;
        Cell->SetRelativeScale3D(FVector(Formed ? BenchFiveScale : LooseScale));
        Cell->SetVisibility(true);
        QuayStarts[Id]=Cell->GetRelativeLocation();
        const bool IsNote=Playing && Pos==PulseIndex;
        if (!Animate) Cell->SetRelativeLocation(BenchCellAt(Take,Pos,HasFiveArt)+FVector(0,0,IsNote && !Formed ? 4.f : 0.f));
        if (!Formed) CoastDockFinish(Cell,IsNote ? FLinearColor(.78f,.88f,1.f) : CellColor(Id));
        // Keep all five playback lenses ahead of the cells, inside the pier edge.
        Lamps[Pos]->SetRelativeLocation(FVector(CellAt(Take,Pos).X,-21,1.f));
        Lamps[Pos]->SetRelativeScale3D(FVector(.115f,.115f,.018f));
        CoastDockFinish(Lamps[Pos], IsNote ? FLinearColor(1.f,.72f,.14f) :
            Playing && Pos<PulseIndex ? FLinearColor(.29f,.70f,.60f) : FLinearColor(.055f,.20f,.20f),
            .31f, .34f, IsNote ? .46f : 0.f);
    }
    PositionQuayPaper();
    QuayPulseLight->SetVisibility(Playing && Formed);
    if (Playing && Formed)
        QuayPulseLight->SetRelativeLocation(BenchCellAt(Take,PulseIndex,true)+FVector(5,-11,0));
}

void ACoastCrewDock::PositionQuayPaper()
{
    float Lift=0.f, Glide=0.f;
    if (Quay.Maker!=EMaker::Sound && (PulseIndex>=0 || PaperReturn>0.f))
    {
        // No movement during a phrase silence. The player can see the fold
        // rise over each note and glide laterally after the first phrase.
        const float Progress=PulseIndex>=0 ? PulseIndex+FMath::SmoothStep(0.f,1.f,FMath::Clamp(BeatClock/NoteLength,0.f,1.f)) : 5.f;
        const float Return=PulseIndex>=0 ? 1.f : FMath::SmoothStep(0.f,1.f,PaperReturn/PaperSettleSeconds);
        const float First=Playback.Length(0);
        Lift=FMath::Min(Progress,First)*Return;
        Glide=FMath::Max(0.f,Progress-First)*Return;
    }
    QuayPaper->SetRelativeLocationAndRotation({18.-4.6*Glide,36,16.6+2.9*Lift},FRotator(0,2,0));
    // The two hull windows remain open as the paper creases flex in the beam.
    const float Open=84.f+.65f*Lift-.30f*Glide;
    for (int I=0;I<QuayFolds.Num();++I) QuayFolds[I]->SetRelativeRotation(FRotator(0,0,I ? -Open : Open));
    PaperProjection.Update();
}

void ACoastCrewDock::PulseQuay()
{
    constexpr int Rate=24000, SamplesPerNote=4800;
    const double Frequencies[]={261.63,293.66,329.63,392.,440.};
    const double W=2.*PI*Frequencies[Playback.Ids[PulseIndex]];
    TArray<int16> Samples;
    Samples.SetNumUninitialized(SamplesPerNote);
    for (int I=0; I<Samples.Num(); ++I)
    {
        const double T=double(I)/Rate;
        const double Env=FMath::Min(1.,T/.008)*FMath::Exp(-22.*T)*
            FMath::Min(1.,(SamplesPerNote-I)/(Rate*.016));
        Samples[I]=int16(17000.*Env*(.80*FMath::Sin(W*T)+.20*FMath::Sin(2.01*W*T)));
    }
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Rate);
    Wave->NumChannels=1;
    Wave->Duration=float(SamplesPerNote)/Rate;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
    QuayAudio->Stop();
    QuayAudio->SetSound(Wave);
    QuayAudio->Play();
    RefreshQuay();
}

void ACoastCrewDock::StopQuay()
{
    if (QuayAudio) QuayAudio->Stop();
    PulseIndex=-1;
    BeatClock=0.f;
    PaperReturn=0.f;
    RefreshQuay();
}

void ACoastCrewDock::SuspendQuay()
{
    if (!IsQuayWorkshopOpen()) return;
    StopQuay();
    if (bQuayWriteFailed) SaveQuay();
}

void ACoastCrewDock::TickQuay(float Seconds)
{
    if (!InDock())
    {
        if (PulseIndex>=0 || (QuayAudio && QuayAudio->IsPlaying())) StopQuay();
        return;
    }
    if (QuayTravel<1.f)
    {
        QuayTravel=FMath::Min(1.f,QuayTravel+Seconds/MoveTime);
        const float T=FMath::SmoothStep(0.f,1.f,QuayTravel);
        for (int Pos=0;Pos<5;++Pos)
        {
            const int Id=Quay.Draft.Ids[Pos];
            const FVector A=QuayStarts[Id], B=BenchCellAt(Quay.Draft,Pos,FiveCellMesh && FiveFeatures->GetStaticMesh());
            FVector At=FMath::Lerp(A,B,T);
            // Reordered phrases pass in different depth lanes. Each ID stays visible.
            if (FMath::Abs(B.X-A.X)>16.)
            {
                const float Arc=FMath::Sin(PI*T);
                At.Y+=(B.X>A.X ? 15.f : -15.f)*Arc;
                At.Z+=8.f*Arc;
            }
            Cells[Id]->SetRelativeLocation(At);
        }
        if (QuayTravel>=1.f) RefreshQuay();
    }
    if (PulseIndex<0)
    {
        if (PaperReturn>0.f)
        {
            PaperReturn=FMath::Max(0.f,PaperReturn-Seconds);
            PositionQuayPaper();
        }
        return;
    }
    BeatClock+=Seconds;
    if (Quay.Maker!=EMaker::Sound) PositionQuayPaper();
    const bool Boundary=PulseIndex<4 && (Playback.Cuts & (1u<<PulseIndex));
    const float Interval=NoteLength+(Boundary ? .16f+.26f*Playback.Pause : 0.f);
    if (BeatClock<Interval) return;
    BeatClock=0.f;
    if (PulseIndex<4) { ++PulseIndex; PulseQuay(); return; }
    StopQuay();
    if (Quay.Maker!=EMaker::Sound)
    {
        PaperReturn=PaperSettleSeconds;
        PositionQuayPaper();
    }
    if (Quay.Maker!=EMaker::Paper)
    {
        if (auto* Reply=LoadObject<USoundWave>(nullptr,TEXT("/Game/Coast/Audio/S_FerryAnswer.S_FerryAnswer")))
        {
            QuayAudio->SetSound(Reply);
            QuayAudio->Play();
        }
        QuayNotice=LOCTEXT("Reply","Five pulses. The ferry answers.");
    }
    else QuayNotice=LOCTEXT("FoldBack","The ferry settles back on the workbench.");
}

#undef LOCTEXT_NAMESPACE
