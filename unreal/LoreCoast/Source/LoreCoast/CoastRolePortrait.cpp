#include "CoastRoleSession.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CoastExplorerComponent.h"
#include "CoastGameMode.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Framework/Commands/InputChord.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

bool ACoastRoleSession::PoseWithRecorder(UCoastExplorerComponent& Performer, const FVector& ScreenRight)
{
    // The imported two-segment arm ends at the palm. Work on a separate portrait pose;
    // the playable mesh and its distance-driven gait retain their original bone transforms.
    const FName Arms[] = {TEXT("Arm_L"),TEXT("Arm_R")};
    const FName Forearms[] = {TEXT("Forearm_L"),TEXT("Forearm_R")};
    for (int I=0;I<2;++I)
        if (Performer.GetBoneIndex(Arms[I])==INDEX_NONE || Performer.GetBoneIndex(Forearms[I])==INDEX_NONE) return false;
    if (!ListeningPose)
    {
        ListeningPose=NewObject<UPoseableMeshComponent>(this);
        ListeningPose->SetupAttachment(GetRootComponent());
        ListeningPose->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        ListeningPose->SetCanEverAffectNavigation(false);
        ListeningPose->SetLightingChannels(false,true,false);
        ListeningPose->RegisterComponent();
    }
    ListeningPose->SetWorldTransform(Performer.GetComponentTransform());
    ListeningPose->SetSkinnedAssetAndUpdate(Performer.GetSkeletalMeshAsset());
    Performer.RefreshBoneTransforms();
    ListeningPose->CopyPoseFromSkeletalComponent(&Performer);
    ListeningPose->RefreshBoneTransforms();
    const auto Space=EBoneSpaces::ComponentSpace;
    const FVector First=ListeningPose->GetBoneLocationByName(Arms[0],EBoneSpaces::WorldSpace);
    const FVector Second=ListeningPose->GetBoneLocationByName(Arms[1],EBoneSpaces::WorldSpace);
    const int Side=FVector::DotProduct(First-Second,ScreenRight)<0. ? 0 : 1;
    const FName Arm=Arms[Side], Lower=Forearms[Side];
    const FVector Shoulder=ListeningPose->GetBoneLocationByName(Arm,Space);
    const FVector Elbow=ListeningPose->GetBoneLocationByName(Lower,Space);
    if (FVector::Distance(Shoulder,Elbow)<8.) { ListeningPose->SetVisibility(false); return false; }
    const double Out=FMath::Sign(Shoulder.X);
    const FVector UpperLine=FVector(-Out*.18,.43,-.89).GetSafeNormal();
    const FVector LowerLine=FVector(-Out*.65,.39,.65).GetSafeNormal();
    const FQuat UpperTurn=FQuat::FindBetweenNormals((Elbow-Shoulder).GetSafeNormal(),UpperLine);
    auto TurnBone=[&](FName Bone,const FQuat& Change)
    {
        FTransform T=ListeningPose->GetBoneTransformByName(Bone,Space);
        T.SetRotation((Change*T.GetRotation()).GetNormalized());
        ListeningPose->SetBoneTransformByName(Bone,T,Space);
        ListeningPose->RefreshBoneTransforms();
    };
    TurnBone(Arm,UpperTurn);
    const FVector RestForearm=FVector(Out*.02,.07,-1).GetSafeNormal();
    TurnBone(Lower,FQuat::FindBetweenNormals(UpperTurn.RotateVector(RestForearm),LowerLine));
    // Roll the wrist toward the outside rail. The fingers cradle the case's metal edge;
    // the front panel faces out so its meter and transport key stay legible.
    TurnBone(Lower,FQuat(LowerLine,FMath::DegreesToRadians(Out*51.)));
    const FVector PosedElbow=ListeningPose->GetBoneLocationByName(Lower,Space);
    const double UpperLength=FVector::Distance(Shoulder,Elbow);
    const FTransform Body=ListeningPose->GetComponentTransform();
    const FVector Up=FVector(-Out*.24,-.09,.97).GetSafeNormal();
    const FQuat DeviceBasis=FRotationMatrix::MakeFromYZ(Up,FVector(-Out*.13,.98,.09)).ToQuat();
    const FVector Right=DeviceBasis.GetAxisX(), Front=DeviceBasis.GetAxisZ();
    const FString Suffix=Side==0 ? TEXT("_L") : TEXT("_R");
    auto Joint=[&](const FString& Name) { return FName(*(Name+Suffix)); };
    auto Point=[&](FName Name) { return ListeningPose->GetBoneLocationByName(Name,Space); };
    const FName GripJoint=Joint(TEXT("Grip")), Wrist=Joint(TEXT("Wrist"));
    FVector Origin=PosedElbow+LowerLine*(UpperLength*1.10)+Front*1.6;
    if (ListeningPose->GetBoneIndex(Wrist)!=INDEX_NONE &&
        ListeningPose->GetBoneIndex(GripJoint)!=INDEX_NONE &&
        ListeningPose->GetBoneIndex(Joint(TEXT("Digit1")))!=INDEX_NONE &&
        ListeningPose->GetBoneIndex(Joint(TEXT("Digit4")))!=INDEX_NONE)
    {
        auto HandBasis=[&]()
        {
            const FVector Index=Point(Joint(TEXT("Digit1"))), Little=Point(Joint(TEXT("Digit4")));
            return FRotationMatrix::MakeFromXY(Little-Index,.5*(Index+Little)-Point(GripJoint)).ToQuat();
        };
        const double FarSide=FVector::DotProduct(Right,Shoulder)>0. ? -1. : 1.;
        const FQuat To=FRotationMatrix::MakeFromXY(-Up,FarSide*Right).ToQuat();
        // Most palm-up rotation happens along the forearm. The wrist supplies the
        // remaining flexion while the hand stays attached to its forearm silhouette.
        FQuat Swing,Twist;
        (To*HandBasis().Inverse()).ToSwingTwist(LowerLine,Swing,Twist);
        TurnBone(Lower,FQuat::Slerp(FQuat::Identity,Twist,.76));
        const FQuat WristTurn=To*HandBasis().Inverse();
        const double Angle=WristTurn.AngularDistance(FQuat::Identity);
        const double WristShare=FMath::Min(1.,FMath::DegreesToRadians(60.)/FMath::Max(Angle,.0001));
        TurnBone(Wrist,FQuat::Slerp(FQuat::Identity,WristTurn,WristShare));
        Origin=Point(GripJoint)+Right*(FarSide*.92)+Front*1.35+Up*1.3;
        // Preserve both phalanx lengths. Bend each finger around the long edge,
        // then lay the pad over the bezel, keeping the display visible.
        for (int I=1;I<=5;++I)
        {
            const bool Thumb=I==5;
            const FString Prefix=Thumb ? FString(TEXT("Thumb")) : FString::Printf(TEXT("Digit%d"),I);
            const FName Base=Joint(Prefix), Mid=Joint(Prefix+TEXT("Mid")), Tip=Joint(Prefix+TEXT("Tip"));
            if (ListeningPose->GetBoneIndex(Base)==INDEX_NONE || ListeningPose->GetBoneIndex(Mid)==INDEX_NONE ||
                ListeningPose->GetBoneIndex(Tip)==INDEX_NONE) continue;
            const double SideSign=Thumb ? -FarSide : FarSide;
            const FVector BasePoint=Point(Base);
            const double Height=FVector::DotProduct(BasePoint-Origin,Up);
            const FVector Edge=Origin+SideSign*Right*2.95+Up*Height+Front*.92;
            const FVector Pad=Origin+SideSign*Right*(Thumb ? .88 : 1.62)+Up*(Height-.20)+Front*2.55;
            TurnBone(Base,FQuat::FindBetweenNormals((Point(Mid)-BasePoint).GetSafeNormal(),
                (Edge-BasePoint).GetSafeNormal()));
            const FVector CurledMid=Point(Mid);
            TurnBone(Mid,FQuat::FindBetweenNormals((Point(Tip)-CurledMid).GetSafeNormal(),
                (Pad-CurledMid).GetSafeNormal()));
        }
    }
    Handset->SetWorldLocationAndRotation(Body.TransformPosition(Origin),Body.GetRotation()*DeviceBasis);
    Handset->SetLightingChannels(false,true,false);
    ListeningPose->SetVisibility(true);
    Performer.SetVisibility(false);
    return true;
}

void ACoastRoleSession::BeginPortrait(ECoastSibling Role, bool HoldForReview, double ReturnBy)
{
    if (!Driver.IsValid() || !Player.IsValid() || !UCoastExplorerComponent::IsRequested() ||
        DuringCut() || HandoffLeft > 0.f) return;
    if (InPortrait()) FinishPortrait();
    if (!Driver->GetViewTarget()) return;
    PortraitStarted = FPlatformTime::Seconds();
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bCameraReviewRunning) ReturnBy = PortraitStarted + 3.;
#endif
    if (!HoldForReview && PortraitStarted >= ReturnBy) return;

    const bool AtOpening = HoldForReview || !HasMetSibling();
    const bool AtBench = Role == ECoastSibling::Explorer;
    UCoastExplorerComponent* Subject = nullptr;
    FVector ToCamera;
    if (AtOpening)
    {
        if (!StagedPerformer)
        {
            StagedPerformer = NewObject<UCoastExplorerComponent>(this);
            StagedPerformer->SetupAttachment(GetRootComponent());
            StagedPerformer->RegisterComponent();
        }
        if (!StagedPerformer->LoadRole(RoleKey(Role))) return;
        Subject = StagedPerformer;
        // Marks on the aisle side of the slatted bench and the shore side of the chart desk.
        const FVector Mark = AtBench ? FVector(561, -1477, 0) : FVector(442, -237, 0);
        ToCamera = (AtBench ? FVector(.04, -1., 0) : FVector(-.12, -1., 0)).GetSafeNormal();
        const float Eyeline = AtBench ? 18.f : -10.f;
        Subject->SetWorldLocationAndRotation(Mark, FRotator(0, ToCamera.Rotation().Yaw + Eyeline - 90., 0));
        Subject->SetLightingChannels(false, true, false);
        Subject->SetVisibility(true);
        Subject->SetComponentTickEnabled(true);
    }
    else
    {
        // After meeting, a reply comes from the partner's real position along the pier.
        Subject = Role == Story.Lead ? Player->FindComponentByClass<UCoastExplorerComponent>() : Companion.Get();
        if (!Subject || !Subject->HasRole() || !Subject->IsVisible()) return;
        const FVector Facing = Subject->GetComponentQuat().GetAxisY();
        ToCamera = Facing.RotateAngleAxis(AtBench ? -19.f : 21.f, FVector::UpVector).GetSafeNormal2D();
    }

    PortraitView = Driver->GetViewTarget();
    PreviousLens = Lens->GetComponentTransform();
    PreviousFOV = Lens->FieldOfView;
    PreviousBoat = Boat->GetComponentTransform();
    bStagedPortrait = AtOpening;
    if (AtOpening && AtBench)
        Boat->SetWorldLocationAndRotation(FVector(613, -1459, 46.3), FRotator(0, 13, 0));
    PortraitRole = Role;
    bPortraitHeld = HoldForReview;
    PortraitDeadline = ReturnBy;

    // Imported roles share a grounded pivot and +Y forward. Frame each at its own eye level.
    const double Height = FMath::Clamp(Subject->GetSkeletalMeshAsset()->GetBounds().GetBox().Max.Z *
        Subject->GetComponentScale().Z, 80., 210.);
    const FVector Feet = Subject->GetComponentLocation();
    const FVector ScreenRight = FVector::CrossProduct(FVector::UpVector, -ToCamera);
    PortraitBob.Bind(nullptr);
    const bool HoldingRecorder = AtOpening && !AtBench && PoseWithRecorder(*Subject,ScreenRight);
    if (HoldingRecorder)
    {
        PortraitBob.Bind(Subject->GetSkeletalMeshAsset());
        if (PortraitBob.HeadIndex != INDEX_NONE)
        {
            const FName Head = Subject->GetBoneName(PortraitBob.HeadIndex);
            ListeningHead = ListeningPose->GetBoneTransformByName(Head, EBoneSpaces::ComponentSpace);
            ListeningHeadParent = ListeningPose->GetBoneTransformByName(Subject->GetParentBone(Head), EBoneSpaces::ComponentSpace);
            LastListeningAge = 0.;
            PortraitBob.Advance(0., 0.);
        }
    }
    const double Distance = AtBench ? (AtOpening ? 1.36 : 1.30) : .80;
    const double Framing = AtBench ? .68 : .825;
    PortraitForward = -ToCamera * (Height * .022);
    PortraitEye = Feet + ToCamera * (Height * Distance) + FVector::UpVector * (Height * (AtBench ? .83 : .93));
    PortraitAim = Feet + FVector::UpVector * (Height * Framing) - ScreenRight * (Height * (AtBench ? .115 : .065));
    if (AtOpening && !AtBench && !HoldingRecorder)
    {
        // A replacement rig may have different arm bones. Include its recorder on the desk.
        PortraitEye -= PortraitForward * 8.;
        PortraitAim.Z -= Height * .10;
    }
    if (!PortraitBounce)
    {
        PortraitBounce = NewObject<UPointLightComponent>(this);
        PortraitBounce->SetupAttachment(GetRootComponent());
        PortraitBounce->SetMobility(EComponentMobility::Movable);
        PortraitBounce->SetCastShadows(false);
        PortraitBounce->IntensityUnits = ELightUnits::Lumens;
        PortraitBounce->SetAttenuationRadius(218.f);
        PortraitBounce->SetSourceRadius(23.f);
        PortraitBounce->SetLightColor(FLinearColor(FColor(247, 239, 231)));
        PortraitBounce->SetSpecularScale(.025f);
        PortraitBounce->RegisterComponent();
    }
    // The staged face maps already carry the approved key and catchlights. A near-axis diffuse
    // bounce carries their colour without doubling the hard directional key or adding glare.
    PortraitBounce->SetLightingChannels(!AtOpening, AtOpening, false);
    float BounceLumens = AtOpening ? (AtBench ? 39.f : 40.f) : 18.f;
    // The mobile forward path makes the near-axis recorder light broader on skin.
    if (AtOpening && !AtBench && GetWorld()->GetFeatureLevel() == ERHIFeatureLevel::ES3_1)
        BounceLumens = 15.f;
    PortraitBounce->SetIntensity(BounceLumens);
    PortraitBounce->SetWorldLocation(Feet + FVector::UpVector * (Height * 1.01) +
        ToCamera * 92. - ScreenRight * 9.);
    PortraitBounce->SetVisibility(true);
    Lens->SetFieldOfView(52.f);
    Driver->SetViewTarget(this);
    UpdatePortrait();
    if (Driver->PlayerCameraManager) Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
}

void ACoastRoleSession::TurnTowardFerry(double Age)
{
    if (PortraitBob.HeadIndex == INDEX_NONE || !ListeningPose) return;
    // Hear the ferry, follow it, then glance back to the recorder. The actor
    // turns on the same real-time beat at both gameplay and review cameras.
    const double Yaw = 41. * FMath::SmoothStep(.12, .47, Age) -
        18. * FMath::SmoothStep(.73, 1.06, Age) - 23. * FMath::SmoothStep(1.38, 1.83, Age);
    const double Nod = 4. * FMath::SmoothStep(.80, 1.23, Age) - 4. * FMath::SmoothStep(1.60, 1.99, Age);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    const bool bRecordMotion = bCameraReviewRunning && FParse::Param(FCommandLine::Get(), TEXT("LoreCoastHairStudy")) &&
        FMath::FloorToInt(Age * 12.) > FMath::FloorToInt(LastListeningAge * 12.);
#endif
    PortraitBob.Advance(Yaw, Age - LastListeningAge);
    LastListeningAge = Age;
    FTransform Head = ListeningHead;
    const FQuat Look = FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw)) *
        FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-Nod));
    Head.SetRotation((Look * ListeningHead.GetRotation()).GetNormalized());
    TArray<FTransform>& Locals = ListeningPose->BoneSpaceTransforms;
    Locals[PortraitBob.HeadIndex] = Head.GetRelativeTransform(ListeningHeadParent);
    PortraitBob.Evaluate(Head, [&Locals](int32 Index, const FTransform& Link, const FTransform& Parent)
    {
        Locals[Index] = Link.GetRelativeTransform(Parent);
    });
    ListeningPose->MarkRefreshTransformDirty();
    ListeningPose->RefreshBoneTransforms();
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bRecordMotion)
    {
        // Read back a virtual hem point on each evaluated tip relative to the
        // moving head. Camera movement and a rigid head turn measure zero.
        const auto& Rig = StagedPerformer->GetSkeletalMeshAsset()->GetRefSkeleton();
        const auto& Bind = Rig.GetRefBonePose();
        auto HemOffset = [&](FName Name)
        {
            const int32 Tip = Rig.FindBoneIndex(Name);
            const FTransform& Root = Bind[Rig.GetParentIndex(Tip)];
            const FTransform TipInHead = Bind[Tip] * Root;
            const FVector Hem = TipInHead.GetLocation() + .8 * (TipInHead.GetLocation() - Root.GetLocation());
            const FTransform CurrentTip = ListeningPose->GetBoneTransformByName(Name, EBoneSpaces::ComponentSpace);
            return FVector::Distance(Head.TransformPosition(Hem),
                CurrentTip.TransformPosition(TipInHead.InverseTransformPosition(Hem)));
        };
        UE_LOG(LogTemp, Display, TEXT("Recorder turn age=%.3f yaw=%.3f hair_lag=%.3f hems_cm=%.3f,%.3f"),
            Age, Yaw, PortraitBob.Lag, HemOffset(TEXT("BobPosXTip")), HemOffset(TEXT("BobNegXTip")));
    }
#endif
}

void ACoastRoleSession::UpdatePortrait()
{
    double Alpha = 1.;
    if (!bPortraitHeld)
    {
        const double Now = FPlatformTime::Seconds();
        if (Now >= PortraitDeadline) { FinishPortrait(); return; }
        Alpha = (Now-PortraitStarted)/(PortraitDeadline-PortraitStarted);
    }
    TurnTowardFerry(FPlatformTime::Seconds() - PortraitStarted);
    const double Approach = FMath::SmoothStep(0., 1., Alpha);
    FVector Eye = PortraitEye + Approach * PortraitForward;
    FVector Aim = PortraitAim;
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bCameraReviewRunning && bStagedPortrait && StagedPerformer &&
        FParse::Param(FCommandLine::Get(), TEXT("LoreCoastProfileArc")))
    {
        // Pause at three-quarter, where the jaw is visible beside the hair,
        // then hold the side view for comparison with the model silhouette.
        const double Turn = .52 * FMath::SmoothStep(.08, .42, Alpha) +
            .48 * FMath::SmoothStep(.59, .88, Alpha);
        const FVector Pivot = StagedPerformer->GetComponentLocation();
        const FVector Offset = Eye - Pivot;
        const double Angle = PortraitRole == ECoastSibling::Navigator ? -100. : -72.;
        const bool bOppositeSide = FParse::Param(FCommandLine::Get(), TEXT("LoreCoastOtherProfile"));
        Eye = Pivot + Offset.RotateAngleAxis((bOppositeSide ? -Angle : Angle) * Turn, FVector::UpVector);
        Aim = FMath::Lerp(Aim, FVector(Pivot.X, Pivot.Y, Aim.Z + Offset.Z * .065), Turn);
    }
    else if (bCameraReviewRunning && bStagedPortrait && StagedPerformer && PortraitRole == ECoastSibling::Navigator &&
        FParse::Param(FCommandLine::Get(), TEXT("LoreCoastHairStudy")))
    {
        // Stay on the dock mark. Movement against the jaw now comes entirely
        // from the performer, with one consistent viewpoint through the turn.
        const FVector Pivot = StagedPerformer->GetComponentLocation();
        Eye = Pivot + (PortraitEye - Pivot).RotateAngleAxis(-24., FVector::UpVector);
        Aim = FVector(Pivot.X, Pivot.Y, PortraitAim.Z);
    }
#endif
    Lens->SetWorldLocationAndRotation(Eye, (Aim - Eye).Rotation());
}

void ACoastRoleSession::FinishPortrait()
{
    if (!InPortrait()) return;
    if (bStagedPortrait && StagedPerformer)
    {
        StagedPerformer->SetVisibility(false);
        StagedPerformer->SetComponentTickEnabled(false);
        Boat->SetWorldTransform(PreviousBoat);
        if (ListeningPose) ListeningPose->SetVisibility(false);
        Handset->SetRelativeLocationAndRotation(FVector(16, -4, 72.55), FRotator(0, -14, 0));
        Handset->SetLightingChannels(true, false, false);
    }
    if (PortraitBounce) PortraitBounce->SetVisibility(false);
    Lens->SetWorldTransform(PreviousLens);
    Lens->SetFieldOfView(PreviousFOV);
    if (Driver.IsValid())
    {
        Driver->SetViewTarget(PortraitView.Get());
        if (Driver->PlayerCameraManager) Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (!bPortraitHeld && FParse::Param(FCommandLine::Get(), TEXT("LoreCoastPortraitReview")))
        UE_LOG(LogTemp, Display, TEXT("Live role view restored %.3f wall seconds after input"),
            FPlatformTime::Seconds() - (PortraitDeadline - RadioInsertSeconds));
#endif
    PortraitBob.Bind(nullptr);
    PortraitView.Reset();
    bPortraitHeld = false;
    bStagedPortrait = false;
}

void ACoastRoleSession::BindPortraitReview()
{
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (!UCoastExplorerComponent::IsRequested() ||
        !FParse::Param(FCommandLine::Get(), TEXT("LoreCoastPortraitReview"))) return;
    for (const auto Role : {ECoastSibling::Explorer, ECoastSibling::Navigator})
    {
        const FKey Key = Role == ECoastSibling::Explorer ? EKeys::LeftBracket : EKeys::RightBracket;
        FInputKeyBinding Binding(FInputChord(Key), IE_Pressed);
        Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this, &ACoastRoleSession::BeginPortrait, Role, true, 0.);
        InputComponent->KeyBindings.Add(MoveTemp(Binding));
    }
#endif
}
