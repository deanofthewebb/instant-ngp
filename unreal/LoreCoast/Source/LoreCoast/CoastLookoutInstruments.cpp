#include "CoastLookout.h"
#include "CoastDockFinish.h"
#include "CoastExplorerComponent.h"
#include "CoastQuayInstruments.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Sound/SoundWaveProcedural.h"
using LookView=FCoastLookoutWalk::EView;

void ACoastLookout::BuildInstruments()
{
    auto Dynamic=[this](USceneComponent* Parent)
    {
        auto* Piece=NewObject<UDynamicMeshComponent>(this);
        Piece->SetupAttachment(Parent);Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetCanEverAffectNavigation(false);Piece->RegisterComponent();return Piece;
    };
    Paper=NewObject<USceneComponent>(this);Paper->SetupAttachment(GetRootComponent());Paper->RegisterComponent();
    Hull=Dynamic(Paper);
    for(int I=0;I<2;++I) Flaps.Add(Dynamic(Paper));
    Recorder=Dynamic(GetRootComponent());
    CoastBuildQuayInstruments(this,Hull,Flaps,Recorder);
    Meter=NewObject<UStaticMeshComponent>(this);Meter->SetupAttachment(Recorder);
    Meter->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Meter->SetCollisionEnabled(ECollisionEnabled::NoCollision);Meter->SetRelativeLocation(FVector(0,1.1,2.31));
    CoastDockFinish(Meter,FLinearColor(FColor(79,217,157)),.55f,.04f,.8f);Meter->RegisterComponent();
    Paper->SetVisibility(false,true);Recorder->SetVisibility(false,true);bToolsBuilt=true;
}
bool ACoastLookout::StartInstrument(LookView Mark)
{
    // The navigator carries the recorder and the explorer carries the folded ferry.
    // Anonymous first-person play uses the shared objects at their respective views.
    const FName Role=bRoleVisible?Walker->ActiveRoleKey():NAME_None;
    if(Mark==LookView::HarborLight && (Role.IsNone() || Role==FName(TEXT("Sibling"))))
        Instrument=EInstrument::Recorder;
    else if(Mark==LookView::CabinBoat && (Role.IsNone() || Role==FName(TEXT("Explorer"))))
        Instrument=EInstrument::Fold;
    else return false;
    Held=FVector2D::ZeroVector;ToolAge=Steady=0;Heard=0;AfterKeep=-1.f;
    BeforeInsert=Lens->GetComponentLocation();Walker->SetVisibility(false);
    Paper->SetVisibility(Instrument==EInstrument::Fold,true);
    Recorder->SetVisibility(Instrument==EInstrument::Recorder,true);
    if (Instrument==EInstrument::Recorder)
    {
        Buoy->SetWorldLocation(Landmark(LookView::HarborLight));
        PlayCall();
    }
    UpdateCamera();PresentInstrument(0.f);return true;
}
void ACoastLookout::Stow()
{
    if (Instrument==EInstrument::Away) return;
    Buoy->Stop();Paper->SetVisibility(false,true);Recorder->SetVisibility(false,true);
    Instrument=EInstrument::Away;AfterKeep=-1.f;Walker->SetVisibility(bRoleVisible);
    Held=FVector2D::ZeroVector;UpdateCamera();
}
void ACoastLookout::PlayCall()
{
    // Two strikes ring from the light: a low bell followed by a higher answer.
    // Both audio and the recorder meter follow the angle between mic and source.
    constexpr int Rate=22050;constexpr float Length=1.95f;
    auto* Sound=NewObject<USoundWaveProcedural>(this);Sound->SetSampleRate(Rate);Sound->NumChannels=1;Sound->Duration=Length;
    TArray<int16> PCM;PCM.SetNumUninitialized(FMath::CeilToInt(Rate*Length));
    for(int I=0;I<PCM.Num();++I)
    {
        const double T=double(I)/Rate;
        auto Strike=[T](double Delay,double Hz)
        {
            const double A=T-Delay;if (A<0.) return 0.;
            return std::min(1.,A/.009)*std::exp(-A*4.9)*
                (std::sin(2.*UE_DOUBLE_PI*Hz*A)+.31*std::sin(2.*UE_DOUBLE_PI*Hz*2.39*A)+.13*std::sin(2.*UE_DOUBLE_PI*Hz*4.12*A));
        };
        PCM[I]=int16(8500.*(Strike(.26,293.66)+.82*Strike(.98,391.99)));
    }
    Sound->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
    Buoy->Stop();Buoy->SetSound(Sound);Buoy->Play();CallAge=0.f;
}
bool ACoastLookout::ThroughWindow() const
{
    // Both paper broadsides have two real apertures. Intersect the world-space
    // sight ray with the sloping front and rear sheets and require the same window.
    const auto Transform=Paper->GetComponentTransform();
    const FVector Start=Transform.InverseTransformPosition(Lens->GetComponentLocation());
    const FVector Delta=Transform.InverseTransformPosition(Landmark(LookView::CabinBoat))-Start;
    int Window=0;
    for(int Side:{-1,1})
    {
        const double Div=Delta.Y-Side*.65*Delta.Z;if (std::abs(Div)<1e-6) return false;
        const double T=(Side*(.65+.65*Start.Z)-Start.Y)/Div;if(T<=0. || T>=1.) return false;
        const auto P=Start+T*Delta;const int This=P.X<0.?-1:1;
        if (P.Z<3.16 || P.Z>6.73 || std::abs(P.X)<3.09 || std::abs(P.X)>6.91 || (Window && Window!=This)) return false;
        Window=This;
    }
    return true;
}
bool ACoastLookout::InstrumentReady() const {return Instrument==EInstrument::Fold?Steady>=.45f:Heard==3;}
void ACoastLookout::PresentInstrument(float Dt)
{
    if(Instrument==EInstrument::Away) return;
    ToolAge+=Dt;
    const auto Camera=Lens->GetComponentTransform();const float Raise=FMath::SmoothStep(0.f,.57f,ToolAge);
    if(Instrument==EInstrument::Fold)
    {
        // Center the near port window on the live sight line. Rotate its folding
        // sails down to reveal the view through the actual matching far port window.
        const FQuat Q=Camera.GetRotation()*FRotator(0,-90,0).Quaternion();
        const FVector At=Camera.TransformPosition(FVector(43.,0,-16.*(1.-Raise)))-Q.RotateVector(FVector(-5,0,4.94));
        Paper->SetWorldLocationAndRotation(At,Q);
        for(int I=0;I<Flaps.Num();++I) Flaps[I]->SetRelativeRotation(FRotator(0,0,(I?1.:-1.)*FMath::Lerp(13.f,84.f,Raise)));
        Steady=ToolAge>.55f && ThroughWindow()?Steady+Dt:0.f;
    }
    else
    {
        const auto Q=Camera.GetRotation()*FRotator(58,15,-6).Quaternion();
        Recorder->SetWorldLocationAndRotation(Camera.TransformPosition(FVector(28,7,-6.5-14.*(1.-Raise))),Q);
        const FVector Dir=(Landmark(LookView::HarborLight)-Lens->GetComponentLocation()).GetSafeNormal();
        const float Gain=FMath::Pow(FMath::Max(0.,FVector::DotProduct(Lens->GetForwardVector(),Dir)),22.);
        CallAge+=Dt;
        if(CallAge>2.65f && AfterKeep<0.f) PlayCall();
        const bool Low=CallAge>.26f && CallAge<.66f,High=CallAge>.98f && CallAge<1.44f;
        const float Level=(Low||High)?Gain:.02f;
        Buoy->SetVolumeMultiplier(.08f+.78f*Gain);
        Meter->SetRelativeScale3D(FVector(.002f+Level*.026f,.0024f,.00035f));
        if(Gain>.86f && Raise>.9f){if(Low) Heard|=1;if(High) Heard|=2;}
    }
    if(AfterKeep>=0.f){AfterKeep-=Dt;if(AfterKeep<=0.f) Stow();}
}
