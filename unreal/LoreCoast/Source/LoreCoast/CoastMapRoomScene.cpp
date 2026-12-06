#include "CoastMapRoom.h"
#include "CoastDockFinish.h"
#include "CoastQuayInstruments.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
using EStage = FCoastShadowPuzzle::EStage;
template<class T> T* RoomPart(AActor& Owner,USceneComponent* Parent,FName Name)
{
    auto* Part=NewObject<T>(&Owner,Name);
    Owner.AddInstanceComponent(Part);
    Part->SetupAttachment(Parent);
    Part->RegisterComponent();
    return Part;
}
UStaticMeshComponent* Shape(AActor& Owner,USceneComponent* Parent,FName Name,UStaticMesh* Art,FVector At)
{
    auto* Part=RoomPart<UStaticMeshComponent>(Owner,Parent,Name);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCanEverAffectNavigation(false);
    Part->SetStaticMesh(Art);
    Part->SetRelativeLocation(At);
    return Part;
}
UStaticMesh* Package(const FString& Directory,const FString& Name)
{
    return LoadObject<UStaticMesh>(nullptr,*(Directory+TEXT("/")+Name+TEXT(".")+Name));
}
constexpr double ScreenY=124,ScreenZ=157;
const FVector TargetLights[]={{55,ScreenY-1.5,149},{-54,ScreenY-1.5,169}};
}

void ACoastMapRoom::BuildTableau()
{
    auto* Root=GetRootComponent();
    const FString Art=TEXT("/Game/Coast/Materials/Props/MapRoom");
    Shape(*this,Root,TEXT("Chart archive"),Package(Art,TEXT("SM_CoastChartRoom")),{0,0,0});
    Reader=Shape(*this,Root,TEXT("Scanner"),Package(Art,TEXT("SM_CoastChartReader")),{60,-4,83});
    auto* CurvedLens=Shape(*this,Reader,TEXT("Curved optical glass"),Package(Art,TEXT("SM_CoastScannerGlass")),FVector::ZeroVector);
    CurvedLens->SetCastShadow(false);
    // The scanner stands beside the projector. It takes the room's fill light only,
    // so the beam that prints the ferry on the linen cannot wash out its blue enamel.
    Reader->SetLightingChannels(false,true,false);
    CurvedLens->SetLightingChannels(false,true,false);
    if (auto* LensMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Coast/Materials/Props/MapRoom/M_CoastScannerGlass.M_CoastScannerGlass")))
        Sightglass=CurvedLens->CreateDynamicMaterialInstance(0,LensMat);
    auto* Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    const FColor Brass(188,143,80),Ink(33,58,60),Opal(236,209,151),Leaf(48,100,93);
    auto Solid=[&](FName Name,UStaticMesh* Mesh,FVector At,FVector Size,FColor Color,float Metal=0.f)
    {
        auto* Part=Shape(*this,Root,Name,Mesh,At);Part->SetRelativeScale3D(Size/100.);
        CoastDockFinish(Part,FLinearColor(Color),.48f,Metal);return Part;
    };
    auto Line=[&](FVector A,FVector B,float Radius,FColor Tint)
    {
        auto* Part=Solid(NAME_None,Cylinder,(A+B)*.5,{2*Radius,2*Radius,(B-A).Size()},Tint,.42f);
        Part->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::UpVector,(B-A).GetSafeNormal()));
    };
    Cloth=Solid(TEXT("Linen"),Box,{0,ScreenY,ScreenZ},{205,1.1,104},{243,218,169});
    if (auto* Print=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Coast/Materials/Props/MapRoom/M_CoastChartPrint.M_CoastChartPrint")))
    {
        auto* Printed=Cloth->CreateDynamicMaterialInstance(0,Print);
        Printed->SetVectorParameterValue(TEXT("CenterCm"),FLinearColor(Cloth->GetComponentLocation()));
        Printed->SetVectorParameterValue(TEXT("ChartXAxis"),FLinearColor(GetActorForwardVector()));
    }
    Blind=Solid(TEXT("Roller blind"),Box,{0,ScreenY-4,ScreenZ},{205,3,104},Leaf);
    // One tactile socket per silhouette. The ferry has an open split bow,
    // the shell radiates from its hinge and the star closes five points.
    for (int i=0;i<3;++i)
    {
        const double X=55.-i*33.,Y=5.;
        Solid(NAME_None,Cylinder,{X,Y,83.6},{27,27,1.7},Brass,.65f);
        Solid(NAME_None,Cylinder,{X,Y,84.6},{24.2,24.2,1.5},Ink);
        auto Mark=[&](double A,double B,double C,double D){Line({X+A,Y+B,85.5},{X+C,Y+D,85.5},.6,Opal);};
        if (i==0)
        {
            for (int j=-2;j<=2;++j) Mark(0,-5,j*3.2,6-FMath::Abs(j)*1.3);
            Mark(-6.4,3.4,-3.2,5);Mark(-3.2,5,0,6);Mark(0,6,3.2,5);Mark(3.2,5,6.4,3.4);
        }
        else if (i==1)
        {
            Mark(-8,1,-4,-4);Mark(-4,-4,4,-4);Mark(4,-4,8,1);Mark(8,1,-8,1);
            Mark(-3,1,0,6);Mark(0,6,3,1);
        }
        else
        {
            for (int j=0;j<10;++j)
            {
                const double Angle=j*UE_PI/5,Next=Angle+UE_PI/5;
                const double R=j%2?3.2:7.5,T=j%2?7.5:3.2;
                Mark(R*FMath::Sin(Angle),R*FMath::Cos(Angle),T*FMath::Sin(Next),T*FMath::Cos(Next));
            }
        }
    }
    // The pull ring and paired weighted catches belong to the same shutter.
    Line({-82,52,182},{-82,52,160},.75,Brass);
    for (int j=0;j<24;++j)
    {
        const double A=j*UE_TWO_PI/24,B=(j+1)*UE_TWO_PI/24;
        Line({-82+6*FMath::Cos(A),52,154+6*FMath::Sin(A)},
             {-82+6*FMath::Cos(B),52,154+6*FMath::Sin(B)},.8,Brass);
    }
    for (int Pad=0;Pad<2;++Pad)
    {
        const double X=Pad ? -33. : -86.;
        Solid(NAME_None,Cylinder,{X,42,84},{30,30,2},Brass,.65f);
        PadLights.Add(Solid(NAME_None,Cylinder,{X,42,85.15},{27,27,1.3},Leaf));
        for (int I=0;I<(Pad?1:2);++I)
            Solid(NAME_None,Cylinder,{X+(Pad?0:I*7.-3.5),32.5,86},{3.5,3.5,.55},Opal);
    }
    for (const FVector& Point:TargetLights)
    {
        // Small lighthouse marks outside the projected film sit on the chart itself.
        Solid(NAME_None,Box,Point-FVector(0,0,5.6),{2.8,.55,8.6},Brass,.42f);
        auto* Glass=Solid(NAME_None,Sphere,Point,{4.8,1.4,4.8},Opal);
        BeaconLights.Add(Glass);
    }

    Fold=RoomPart<USceneComponent>(*this,Root,TEXT("Ferry in the beam"));
    auto* Hull=RoomPart<UDynamicMeshComponent>(*this,Fold,TEXT("Paper hull"));
    for (int Id=0;Id<2;++Id)
        Flaps.Add(RoomPart<UDynamicMeshComponent>(*this,Fold,Id?TEXT("Far sail"):TEXT("Near sail")));
    CoastBuildQuayInstruments(this,Hull,Flaps,nullptr);
    Fold->SetRelativeScale3D(FVector(.72));
    Flaps[0]->SetRelativeRotation(FRotator(0,0,24));
    Flaps[1]->SetRelativeRotation(FRotator(0,0,-24));
    auto Light=[&](FVector P,float Power,float Range,FColor Color,float Radius)
    {
        auto* L=RoomPart<UPointLightComponent>(*this,Root,NAME_None);
        L->SetRelativeLocation(P); L->IntensityUnits=ELightUnits::Lumens; L->SetIntensity(Power);
        L->SetAttenuationRadius(Range);L->SetLightColor(FLinearColor(Color));
        L->SetSourceRadius(Radius); L->SetCastShadows(false); L->SetLightingChannels(true,true,false); return L;
    };
    Lamp=Light({0,-37,104},1.8f,260.f,{255,221,174},5.f);
    Lamp->SetLightingChannels(true,false,false);
    Light({100,-85,200},15.f,430.f,{255,219,175},28.f);
    Light({-170,60,245},8.f,390.f,{169,216,236},34.f);
    auto* Shadow=RoomPart<UDynamicMeshComponent>(*this,Cloth,TEXT("Cast paper shadow"));
    Projection.Initialize(Lamp,Cloth,Shadow,Hull,Flaps);
    if (auto* InkPrint=Cast<UMaterialInstanceDynamic>(Shadow->GetMaterial(0)))
        InkPrint->SetVectorParameterValue(TEXT("Color"),FLinearColor(FColor(41,63,62)));
    SevenStage.Build(*this,Shadow);
}

void ACoastMapRoom::BuildCrew()
{
    for (int Id=0;Id<3;++Id)
    {
        auto* Cell=RoomPart<USceneComponent>(*this,GetRootComponent(),NAME_None);
        CrewCells.Add(Cell);
        for (bool Apart:{false,true})
        {
            const int Count=Apart ? (Id==2?1:2) : 3, Rank=Apart && Id==2 ? 0 : Id;
            const FString Who=Count==3?TEXT("Three"):Count==2?TEXT("Two"):TEXT("One");
            auto* Skin=RoomPart<USceneComponent>(*this,Cell,NAME_None);
            Skin->SetRelativeScale3D(FVector(.203));
            Skin->SetRelativeRotation(FRotator(0,180,0));
            (Apart?SplitCrew:JoinedCrew).Add(Skin);
            auto Add=[&](const FString& Suffix,FVector P=FVector::ZeroVector)
            {
                const FString Name=TEXT("SM_Coast")+Who+TEXT("_Dock_")+Suffix;
                Shape(*this,Skin,NAME_None,Package(TEXT("/Game/Coast/Characters/")+Who,Name),P);
            };
            Add(TEXT("Cell"));
            if (Rank>0 || Count==1) Add(FString::Printf(TEXT("Tier%d"),Rank));
            if (Rank==0) Add(TEXT("Feet"),{0,0,-40});
            if (Rank==(Count==3?1:0)) { Add(TEXT("ArmNeg")); Add(TEXT("ArmPos")); }
        }
    }
}

void ACoastMapRoom::AnimateCrew(float Dt)
{
    ReachTime=FMath::Max(0.f,ReachTime-Dt);
    const double Lift=ReachTime>0.f ? 19.*FMath::Sin(UE_PI*(.72-ReachTime)/.72) : 0.;
    for (int Id=0;Id<CrewCells.Num();++Id)
    {
        const bool Apart=Progress.Split,One=Id==2;
        const bool Seated=One?Progress.OneOnCatch:Progress.TwoOnCatch;
        const auto At=Apart ? FVector(One?-33:-86,Seated?42:6,96+(One?0:Id)*16.24) :
            FVector(-78,32,96+Id*16.24+Lift);
        auto* Cell=CrewCells[Id].Get();
        Cell->SetRelativeLocation(bPosePlaced? FMath::VInterpTo(Cell->GetRelativeLocation(),At,Dt,7.5f):At);
        JoinedCrew[Id]->SetVisibility(!Apart,true);
        SplitCrew[Id]->SetVisibility(Apart,true);
    }
    bPosePlaced=true;
}

void ACoastMapRoom::RenderState(float Dt)
{
    const bool Beam=Progress.Stage>=EStage::Beam, Sailing=Progress.Stage==EStage::Sailing;
    ShutterLift=Dt>0.f? FMath::FInterpConstantTo(ShutterLift,Beam?1.f:0.f,Dt,1.6f) : (!bPosePlaced && Beam?1.f:ShutterLift);
    Blind->SetRelativeScale3D(FVector(2.05,.03,FMath::Max(.025,1.04*(1.-ShutterLift))));
    Blind->SetRelativeLocation({0,ScreenY-4,ScreenZ+ShutterLift*52});
    const float GoalX=55.f-int(Progress.Port)*33.f;
    ReaderX=bPosePlaced ? FMath::FInterpTo(ReaderX,GoalX,Dt,9.f) : GoalX;
    Reader->SetRelativeLocation({ReaderX,24,83});
    if (Sightglass)
    {
        const float Scan=(InsertTime>=0.f && InsertTime<.6f) ? -0.13f+1.33f*(InsertTime/.6f) : -2.f;
        Sightglass->SetScalarParameterValue(TEXT("Sweep"),Scan);
        Sightglass->SetScalarParameterValue(TEXT("FerryMatch"),Progress.Port==FCoastShadowPuzzle::EPort::Ferry ? 1.f : 0.f);
    }
    for (const auto& Cell : CrewCells) Cell->SetVisibility(!SevenProgress.Active);
    if (SevenProgress.Active)
    {
        for (const auto& Crew : JoinedCrew) Crew->SetVisibility(false,true);
        for (const auto& Crew : SplitCrew) Crew->SetVisibility(false,true);
        if (SevenStage.Update(SevenProgress,*Fold,*Lamp,Projection,Dt)) WriteSevenSave();
        // Wide enough for Five's raised glove at the rail and for Two's feet above the touch panel.
        Aim({62,-250,178},{-3,44,124},60);
        return;
    }
    SevenStage.Show(false);
    AnimateCrew(Dt);
    // The marks are also physical depth readings. Feet depress their plates.
    for (int Id=0;Id<PadLights.Num();++Id)
        PadLights[Id]->SetRelativeLocation({Id?-33.:-86.,42,(Id?Progress.OneOnCatch:Progress.TwoOnCatch)?84.6:85.15});
    const FVector PaperAt=Sailing ? FVector(-Hand.X*24.,15.,117.3+Hand.Y*13.) : FVector(9,-14,83.5);
    Fold->SetRelativeLocationAndRotation(PaperAt,FRotator(0,Sailing?Hand.X*6.:12.,0));
    Projection.Update();
    // Compare actual projected geometry against the two brass lighthouse wicks.
    const FVector Center=GetActorTransform().InverseTransformPosition(Projection.CenterOnScreen());
    for (int I=0;I<2;++I)
    {
        const bool Near=Sailing && InsertTime<0.f && Projection.HasIntersection() &&
            FVector2D(Center.X-TargetLights[I].X,Center.Z-TargetLights[I].Z).SizeSquared()<105.;
        BeaconDwell[I]=Near?BeaconDwell[I]+Dt:0.f;
        if (BeaconDwell[I]>.16f && Progress.LightBeacon(I))
        {
            SoundInstrument(ESound::Beacon);
            WriteSave();
            UE_LOG(LogTemp,Display,TEXT("Shadow ferry reached beacon %d lights=%u"),I,Progress.Beacons);
        }
        const bool Lit=(Progress.Beacons&(1u<<I))!=0;
        if (auto* M=Cast<UMaterialInstanceDynamic>(BeaconLights[I]->GetMaterial(0)))
            M->SetScalarParameterValue(TEXT("Glow"),Lit?2.2f:0.f);
    }
    if (InsertTime>=0.f && InsertTime<.60f)
    {
        const FVector P=Reader->GetRelativeLocation();
        Aim(P+FVector(27,-49,38),P+FVector(2,-4,20),39);
    }
    else if (InsertTime>=.60f)
        Aim({7,-147,162},{0,ScreenY,158},43);
    else if (Sailing)
        Aim({11,-202,163},{0,102,155},49);
    else if (Beam)
        Aim({26,-244,170},{-14,58,127},55);
    else if (Progress.Stage==EStage::Scan)
        Aim({71,-207,185},{-3,27,114},58);
    else Aim({18,-245,169},{-13,48,126},58);
}
