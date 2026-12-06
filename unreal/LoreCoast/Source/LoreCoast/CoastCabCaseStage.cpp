#include "CoastCabCase.h"
#include "CoastDockFinish.h"
#include "CoastQuayInstruments.h"
#include "Camera/CameraComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace
{
constexpr double Scale = .22, CellWidth = 80.*Scale;
constexpr double TableTop = 39.;
FVector ShelterPoint(int Id) { return FVector((1-Id)*100.,20.,2.5); }
FVector MeetingPoint(int Id) { return FVector((1-Id)*44.,-45.,2.5); }
UStaticMesh* Character(const TCHAR* Role,const TCHAR* Part)
{
    const FString Stem=FString::Printf(TEXT("SM_Coast%s_%s"),Role,Part);
    const FString Asset=FString::Printf(TEXT("/Game/Coast/Characters/%s/%s.%s"),Role,*Stem,*Stem);
    return LoadObject<UStaticMesh>(nullptr,*Asset);
}
}

void ACoastCabCase::BuildStage()
{
    auto* Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Tube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto Scene=[this](USceneComponent* Parent,FVector At)
    {
        auto* Part=NewObject<USceneComponent>(this);
        AddInstanceComponent(Part); Part->SetupAttachment(Parent); Part->SetRelativeLocation(At);
        Part->RegisterComponent();return Part;
    };
    auto Art=[this](USceneComponent* Parent,UStaticMesh* Mesh,FVector At,double Size)
    {
        auto* Part=NewObject<UStaticMeshComponent>(this);
        AddInstanceComponent(Part);Part->SetupAttachment(Parent);Part->SetStaticMesh(Mesh);
        Part->SetRelativeLocation(At);Part->SetRelativeScale3D(FVector(Size));
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetCanEverAffectNavigation(false);
        Part->RegisterComponent();return Part;
    };
    auto Hardware=[&](USceneComponent* Parent,UStaticMesh* Mesh,FVector At,FVector Size,
                      FColor Color,float Rough=.63f,float Metal=.05f)
    {
        auto* Part=Art(Parent,Mesh,At,1.);
        Part->SetRelativeScale3D(Size/100.);
        CoastDockFinish(Part,FLinearColor(Color),Rough,Metal);
        return Part;
    };
    const FColor Canvas(73,111,100),Edge(37,68,64),Brass(178,136,72),Wood(146,107,72);
    const FColor Chalk(234,224,195),Roof(50,102,103),Post(92,73,58);
    const TCHAR* Passenger[]={TEXT("C"),TEXT("A"),TEXT("B")};
    const FColor Line[]={FColor(224,173,76),FColor(183,75,65),FColor(84,127,149)};
    auto* Root=GetRootComponent();
    Hardware(Root,Box,{0,65,-9},{495,386,17},FColor(109,124,120));
    for (int I=0;I<18;++I)
        Hardware(Root,Box,{(I-8.5)*24,53,-.8},{23.4,315,2},I%3==0 ? FColor(161,130,98) : Wood);
    // A full-width landside turnout under the parked cab continues the shore planking.
    // Its nearest curb is flush at the accessible loading point.
    Hardware(Root,Box,{-110,470,-7.6},{960,590,15},FColor(73,79,78),.92f);
    for (int EdgeSide : {-1,1})
    {
        const double X=EdgeSide*212.;
        Hardware(Root,Box,{X,194,-.8},{305,34,2.8},FColor(173,162,140),.89f);
        Hardware(Root,Box,{X,213,.2},{305,4,2.4},FColor(204,182,135),.84f);
    }
    for (int Mark=-3; Mark<=3; ++Mark)
        Hardware(Root,Box,{Mark*106.,607,.10},{60,5,.18},FColor(210,191,137),.86f);
    Hardware(Root,Box,{-145,370,.12},{370,3,.18},FColor(219,193,119),.84f);
    for (double X : {-332.,42.})
        Hardware(Root,Box,{X,435,.12},{3,132,.18},FColor(219,193,119),.84f);
    // Edge posts and the continuous coping place the loading stand on the quay.
    Hardware(Root,Box,{-93,754,4},{980,22,10},FColor(145,139,124),.92f);
    for (int PostIndex=-3; PostIndex<=3; ++PostIndex)
    {
        const double X=PostIndex*141.;
        Hardware(Root,Tube,{X,752,23},{15,15,43},Roof,.44f,.26f);
        Hardware(Root,Tube,{X,752,44.8},{19,19,4},Brass,.43f,.41f);
    }
    Shelters=Scene(Root,FVector::ZeroVector);
    Table=Scene(Root,FVector::ZeroVector);
    for (int I=0;I<3;++I)
    {
        const FVector Origin=ShelterPoint(I);
        // Deep eaves, a glazed route tile, drip channels and a real bench under each roof.
        for (double Side : {-1.,1.})
        {
            Hardware(Shelters,Box,Origin+FVector(Side*33,32,39),{3.8,4.8,78},Post);
            Hardware(Shelters,Box,Origin+FVector(Side*33,32,4),{6.4,7,8},Brass,.50f,.48f);
            auto* Knee=Hardware(Shelters,Box,Origin+FVector(Side*27,32,69),{2.8,3.8,19},Wood);
            Knee->SetRelativeRotation(FRotator(Side*39,0,0));
            Hardware(Shelters,Box,Origin+FVector(Side*22,25,7),{3,10,14},Post);
        }
        Hardware(Shelters,Box,Origin+FVector(0,18,76),{82,55,3.2},Roof);
        for (int Rib=-3;Rib<=3;++Rib)
            Hardware(Shelters,Box,Origin+FVector(Rib*10.9,18,77.8),{1.2,55,.9},Edge);
        Hardware(Shelters,Box,Origin+FVector(0,-8.5,73.8),{82,2.4,5.1},Line[I]);
        Hardware(Shelters,Box,Origin+FVector(0,-8.5,70.4),{82,2,1.3},Chalk);
        Hardware(Shelters,Box,Origin+FVector(0,28,15),{65,12,2.8},Wood);
        for (int Batten=0;Batten<2;++Batten)
            Hardware(Shelters,Box,Origin+FVector(0,32,22+Batten*6),{66,2.5,3.6},Roof);
        Hardware(Shelters,Box,Origin+FVector(27,27,51),{10,2.4,15},Chalk);
        for (int Stripe=0;Stripe<2;++Stripe)
            Hardware(Shelters,Box,Origin+FVector(27,25.5,48+Stripe*5),{6,1,1.4},Line[I]);
        auto* Letter=Scene(Shelters,Origin);
        Letters.Add(Letter);
        const FString Stem=FString(TEXT("SM_CoastShelter_"))+Passenger[I];
        const FString Path=FString::Printf(TEXT("/Game/Coast/Characters/Cab/%s.%s"),*Stem,*Stem);
        auto* CastArt=LoadObject<UStaticMesh>(nullptr,*Path);
        auto* Player=Art(Letter,CastArt,FVector::ZeroVector,.84);
        LetterArt.Add(Player);
        if (!CastArt) UE_LOG(LogTemp,Error,TEXT("Missing shelter character %s"),*Stem);
    }
    // The original case rides on the full-size taxi behind its matching open work tray.
    auto* Cab=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Coast/Materials/Props/Cab/SM_CoastCab.SM_CoastCab"));
    if (Cab)
    {
        auto* Parked=Art(Table,Cab,FVector(-158,510,0),1.);
        const auto B=Cab->GetBounds();
        const FVector Nose=B.BoxExtent.X>B.BoxExtent.Y ? FVector(FMath::Sign(B.Origin.X),0,0) : FVector(0,FMath::Sign(B.Origin.Y),0);
        Parked->SetRelativeRotation(FRotator(0,146-Nose.Rotation().Yaw,0));
    }
    for (double X : {-76.,76.})
        for (double Y : {-9.,54.}) Hardware(Table,Box,{X,Y,18},{5,5,36},Post);
    Hardware(Table,Box,{0,22,36},{168,76,6},Wood);
    auto* CaseShell=LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/Coast/Materials/Props/Cab/SM_CoastCourierCase.SM_CoastCourierCase"));
    Art(Table,CaseShell,{0,0,TableTop},1.);
    for (int I=0;I<5;++I)
    {
        auto* Pad=Hardware(Table,Tube,{-44.+I*CellWidth,-8.,TableTop+1},{12,12,2},Brass,.35f,.55f);
        Pads.Add(Pad);
    }
    Lid=Scene(Table,{0,46,TableTop+19});
    auto* CaseLid=LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/Coast/Materials/Props/Cab/SM_CoastCourierLid.SM_CoastCourierLid"));
    Art(Lid,CaseLid,FVector::ZeroVector,1.);
    if (!CaseShell || !CaseLid) UE_LOG(LogTemp,Error,TEXT("The courier case source art needs preparation"));
    Latch=Hardware(Table,Box,{48,-.4,TableTop+12},{5.5,3,9},Brass,.35f,.61f);
    auto* Fold=NewObject<UDynamicMeshComponent>(this);
    AddInstanceComponent(Fold);Fold->SetupAttachment(Table);
    Fold->SetRelativeLocation({24,24,TableTop+9});Fold->SetRelativeScale3D(FVector(.94));Fold->RegisterComponent();
    TArray<TObjectPtr<UDynamicMeshComponent>> Flaps;
    for (int I=0;I<2;++I)
    {
        auto* Flap=NewObject<UDynamicMeshComponent>(this);AddInstanceComponent(Flap);
        Flap->SetupAttachment(Fold);Flap->SetRelativeLocation({0,0,2.5});
        Flap->SetRelativeRotation(FRotator(0,0,I ? 11 : -11));Flap->RegisterComponent();Flaps.Add(Flap);
    }
    CoastBuildQuayInstruments(this,Fold,Flaps,nullptr);
    SixCell=Character(TEXT("Six"),TEXT("Case_Cell"));
    FiveCell=Character(TEXT("Five"),TEXT("Study01_Cell"));
    OneCell=Character(TEXT("One"),TEXT("Dock_Cell"));
    OneFace=Art(Table,Character(TEXT("One"),TEXT("Face03_Features")),FVector::ZeroVector,Scale);
    if (const UStaticMesh* Face=OneFace->GetStaticMesh())
    {
        const FVector Front=Face->GetBoundingBox().GetCenter();
        Facing.Yaw=FMath::GridSnap(-90.-Front.Rotation().Yaw,90.);
    }
    for (auto& Player:LetterArt) Player->SetRelativeRotation(Facing);
    BracedFace=Art(Table,Character(TEXT("Five"),TEXT("CaseBrace")),FVector::ZeroVector,Scale);
    FiveFace=Scene(Table,FVector::ZeroVector);FiveFace->SetRelativeScale3D(FVector(Scale));
    Art(FiveFace,Character(TEXT("Five"),TEXT("Study01_StationaryFeatures")),FVector::ZeroVector,1.);
    Art(FiveFace,Character(TEXT("Five"),TEXT("Study01_RaisedGlove")),FVector::ZeroVector,1.);
    SixFace=Art(Table,Character(TEXT("Six"),TEXT("Case_Features")),FVector::ZeroVector,Scale);
    for (int Id=0;Id<6;++Id) Cells.Add(Art(Table,nullptr,FVector::ZeroVector,Scale));
    if (!SixCell || !SixFace->GetStaticMesh() || !OneCell || !FiveCell)
        UE_LOG(LogTemp,Error,TEXT("Paper case character art is missing; prepare the public cast packages."));
}

FVector ACoastCabCase::Destination(int Id) const
{
    if (State.IsJoined())
    {
        const int Column=Id<3?0:1, Tier=Id%3;
        return FVector(-13+Column*CellWidth,-15,TableTop+CellWidth*.5+Tier*CellWidth);
    }
    if (Id<5)
    {
        if (State.IsBraced()) return FVector(-44.+Id*CellWidth,-8.,TableTop+CellWidth*.5+2.);
        return FVector(-67,-8,TableTop+CellWidth*.5+Id*CellWidth);
    }
    return State.CanDrive() ? FVector(48,-14,TableTop+CellWidth*.5) : FVector(65,-12,TableTop+CellWidth*.5);
}

void ACoastCabCase::StartMove(bool Instant)
{
    for (int I=0;I<6;++I) FromCells[I]=ActualCells[I];
    for (int I=0;I<3;++I) FromLetters[I]=Letters[I]->GetRelativeLocation();
    FromLid=LidDegrees;FromTilt=TiltDegrees;bFromSix=bDisplayedSix;
    Motion=Instant?1.f:0.f;
    Pose(Motion);
}

void ACoastCabCase::Pose(float Alpha)
{
    const bool Gathering=State.Step==FCoastCabPacking::EStep::Shelters;
    if (Shelters->IsVisible()!=Gathering) Shelters->SetVisibility(Gathering,true);
    if (Table->IsVisible()==Gathering) Table->SetVisibility(!Gathering,true);
    for (int I=0;I<3;++I)
    {
        const FVector To=(State.Invited&(1u<<I)) ? MeetingPoint(I) : ShelterPoint(I);
        FVector P=FMath::Lerp(FromLetters[I],To,Alpha);
        if (!FromLetters[I].Equals(To)) P.Z+=4.*FMath::Sin(PI*Alpha);
        Letters[I]->SetRelativeLocation(P);
    }
    // At the table the frame keeps headroom for Five's numeral and raised glove when she stands.
    const FVector Eye=Gathering ? FVector(0,-330,102) : FVector(8,-312,170);
    const FVector Aim=Gathering ? FVector(0,0,41) : FVector(-5,7,80);
    Lens->SetRelativeLocationAndRotation(Eye,(Aim-Eye).Rotation());
    if (Gathering) return;

    TiltDegrees=FMath::Lerp(FromTilt,State.IsBraced()?90.f:0.f,Alpha);
    const FQuat Tilt(FVector::RightVector,FMath::DegreesToRadians(TiltDegrees));
    LidDegrees=FMath::Lerp(FromLid,State.IsRaised()?76.f:0.f,Alpha);
    Lid->SetRelativeRotation(FQuat(FVector::ForwardVector,-FMath::DegreesToRadians(LidDegrees)));
    Latch->SetRelativeRotation(FRotator(State.CanDrive() ? 0 : -43,0,0));
    bDisplayedSix=State.IsJoined() ? (bFromSix || Alpha>=.995f) : (bFromSix && Alpha<.012f);
    const FVector Zero=FMath::Lerp(FromCells[0],Destination(0),Alpha);
    for (int Id=0;Id<6;++Id)
    {
        FVector P=FMath::Lerp(FromCells[Id],Destination(Id),Alpha);
        if (Id<5 && !bFromSix && !State.IsJoined())
            P=Zero+Tilt.RotateVector({0,0,Id*CellWidth});
        else if (!FromCells[Id].Equals(Destination(Id)) && Id>0 && Alpha<1.f)
            P.Y-=FMath::Sin(PI*Alpha)*((Id%3)+1)*4.4;
        ActualCells[Id]=P;
        auto* Part=Cells[Id].Get();
        auto* Mesh=bDisplayedSix ? SixCell.Get() : Id==5 ? OneCell.Get() : FiveCell.Get();
        Part->SetStaticMesh(Mesh);
        const FQuat Rotation=(Id<5 && !bDisplayedSix ? Tilt : FQuat::Identity)*Facing.Quaternion();
        const FVector Offset=!bDisplayedSix && Id<5 ? FVector(0,0,78.*Scale) : FVector::ZeroVector;
        Part->SetRelativeLocationAndRotation(P-Rotation.RotateVector(Offset),Rotation);
    }
    const bool Transition=(bFromSix!=State.IsJoined()) && Alpha>.06f && Alpha<.985f;
    const FQuat FiveRotation=Tilt*Facing.Quaternion();
    FiveFace->SetRelativeLocationAndRotation(ActualCells[0]-Tilt.RotateVector({0,0,78.*Scale}),FiveRotation);
    OneFace->SetRelativeLocationAndRotation(ActualCells[5]-FVector(0,0,82.*Scale),Facing);
    SixFace->SetRelativeLocationAndRotation(ActualCells[0]+FVector(CellWidth*.5,0,-76.*Scale),Facing);
    const bool Bracing=TiltDegrees>57.f;
    BracedFace->SetRelativeLocationAndRotation(ActualCells[2]-FVector(0,0,78.*Scale),Facing);
    BracedFace->SetVisibility(!bDisplayedSix && !Transition && Bracing);
    FiveFace->SetVisibility(!bDisplayedSix && !Transition && !Bracing,true);
    OneFace->SetVisibility(!bDisplayedSix && !Transition);
    SixFace->SetVisibility(bDisplayedSix && !Transition);
    if (Alpha==1.f)
        for (auto& Pad : Pads)
            CoastDockFinish(Pad,FLinearColor(State.IsBraced()?FColor(255,203,98):FColor(178,136,72)),.38f,.54f,State.IsBraced()?.35f:0.f);
}
