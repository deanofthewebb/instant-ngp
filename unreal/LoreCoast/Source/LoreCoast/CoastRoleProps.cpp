#include "CoastRoleSession.h"
#include "CoastQuayInstruments.h"
#include "Components/AudioComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "DynamicMesh/DynamicMeshTriangleAttribute.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
using UE::Geometry::FDynamicMesh3;
enum ESurface { Ivory, Blue, Ink, Brass, SeaGlass, Timber, Red, Aluminum, RecordingLed, PaperUnderside };

struct FSheet
{
    FDynamicMesh3 Mesh;
    FSheet()
    {
        Mesh.EnableVertexNormals(FVector3f::UpVector);
        Mesh.EnableAttributes();
        Mesh.Attributes()->EnableMaterialID();
    }
    void Face(FVector A, FVector B, FVector C, ESurface Surface)
    {
        const FVector3f N = FVector3f(FVector::CrossProduct(C-A,B-A).GetSafeNormal());
        // Each side has an independent normal, like a hard crease in heavy drawing paper.
        for (int32 Side = 0; Side < 2; ++Side)
        {
            const int I = Mesh.AppendVertex(A), J = Mesh.AppendVertex(B), K = Mesh.AppendVertex(C);
            const FVector3f Normal = Side ? -N : N;
            for (int Vertex : {I,J,K}) Mesh.SetVertexNormal(Vertex,Normal);
            const int Tri = Side ? Mesh.AppendTriangle(I,K,J) : Mesh.AppendTriangle(I,J,K);
            auto* Normals = Mesh.Attributes()->PrimaryNormals();
            const int NA = Normals->AppendElement(Normal), NB = Normals->AppendElement(Normal), NC = Normals->AppendElement(Normal);
            Normals->SetTriangle(Tri,UE::Geometry::FIndex3i(NA,NB,NC));
            Mesh.Attributes()->GetMaterialID()->SetValue(Tri,static_cast<int32>(Surface));
        }
    }
    void Quad(FVector A,FVector B,FVector C,FVector D,ESurface Surface)
    {
        Face(A,B,C,Surface); Face(A,C,D,Surface);
    }
    void Box(FVector P,FVector Size,ESurface Surface, float Yaw=0)
    {
        FVector V[8];
        const FRotator Spin(0,Yaw,0);
        for (int I=0; I<8; ++I)
            V[I] = P + Spin.RotateVector(FVector((I&1)?.5:-.5,(I&2)?.5:-.5,(I&4)?.5:-.5)*Size);
        Quad(V[0],V[1],V[3],V[2],Surface); Quad(V[4],V[5],V[7],V[6],Surface);
        Quad(V[0],V[1],V[5],V[4],Surface); Quad(V[2],V[3],V[7],V[6],Surface);
        Quad(V[1],V[3],V[7],V[5],Surface); Quad(V[0],V[2],V[6],V[4],Surface);
    }
    void Tube(FVector A,FVector B,double Radius,ESurface Surface,int Sides=12)
    {
        const FVector Axis=(B-A).GetSafeNormal();
        FVector U,V;
        Axis.FindBestAxisVectors(U,V);
        auto Rim = [&](int I)
        {
            const double Angle=2.*PI*I/Sides;
            return Radius*(U*FMath::Cos(Angle)+V*FMath::Sin(Angle));
        };
        for (int I=0; I<Sides; ++I)
        {
            const FVector P=Rim(I), Q=Rim(I+1);
            Quad(A+P,A+Q,B+Q,B+P,Surface);
            Face(A,A+Q,A+P,Surface);
            Face(B,B+P,B+Q,Surface);
        }
    }
    void Case(double HalfWidth,double HalfLength,double Lower,double Upper,ESurface Surface)
    {
        const double X=HalfWidth,Y=HalfLength,C=.8;
        const FVector2D Rim[]={{-X+C,-Y},{X-C,-Y},{X,-Y+C},{X,Y-C},
            {X-C,Y},{-X+C,Y},{-X,Y-C},{-X,-Y+C}};
        for (int I=0; I<8; ++I)
        {
            const FVector2D P=Rim[I],Q=Rim[(I+1)%8];
            Quad(FVector(P,Lower),FVector(Q,Lower),FVector(Q,Upper),FVector(P,Upper),Surface);
            Face(FVector(0,0,Upper),FVector(P,Upper),FVector(Q,Upper),Surface);
            Face(FVector(0,0,Lower),FVector(Q,Lower),FVector(P,Lower),Surface);
        }
    }
    void Apply(UDynamicMeshComponent* Part, const TArray<UMaterialInterface*>& Palette)
    {
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->ConfigureMaterialSet(Palette);
        Part->SetMesh(MoveTemp(Mesh));
    }
};
}

void ACoastRoleSession::BuildPaperBoat()
{
    CoastBuildQuayInstruments(this,Hull,Flaps,Handset,Recorder,Bands);
}

void CoastBuildQuayInstruments(UObject* Owner, UDynamicMeshComponent* Hull,
    const TArray<TObjectPtr<UDynamicMeshComponent>>& Flaps, UDynamicMeshComponent* Handset,
    UDynamicMeshComponent* Recorder, UDynamicMeshComponent* Bands)
{
    auto* Base = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Coast/Materials/M_CoastFinish.M_CoastFinish"));
    if (!Base) Base = LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    const FColor Colors[] = {FColor(240,221,176),FColor(88,159,175),FColor(37,48,52),
        FColor(171,133,76),FColor(93,180,163),FColor(122,86,58),FColor(174,67,48),
        FColor(181,190,192), FColor(238,47,43), FColor(132,115,100)};
    TArray<UMaterialInterface*> Palette;
    for (int I = 0; I < UE_ARRAY_COUNT(Colors); ++I)
    {
        auto* Mat = Base ? UMaterialInstanceDynamic::Create(Base,Owner) : nullptr;
        if (Mat)
        {
            Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor(Colors[I]));
            Mat->SetScalarParameterValue(TEXT("Roughness"), I==Brass ? .32f : .66f);
            Mat->SetScalarParameterValue(TEXT("Metallic"), I==Brass || I==Aluminum ? .52f : .015f);
            if (I==RecordingLed) Mat->SetScalarParameterValue(TEXT("Glow"),1.7f);
        }
        Palette.Add(Mat);
    }

    FSheet Paper;
    for (double Side : {-1.,1.})
    {
        auto At = [Side](double X,double Z) { return FVector(X,Side*(.65+Z*.65),Z); };
        auto Strip = [&](double X0,double X1,double Z0,double Z1,ESurface Color)
        { Paper.Quad(At(X0,Z0),At(X1,Z0),At(X1,Z1),At(X0,Z1),Color); };
        // Two genuinely cut-out windows in each broadside, with light passing through.
        Strip(-11.,11.,0.,1.1,Blue); Strip(-11.,11.,1.1,3.1,PaperUnderside);
        for (const FVector2D Beam : {FVector2D(-11,-7),FVector2D(-3,3),FVector2D(7,11)})
            Strip(Beam.X,Beam.Y,3.1,6.8,Ivory);
        Strip(-11.,11.,6.8,8.2,Ivory);
        for (double End : {-1.,1.})
        {
            const FVector Proa(End*23.,0,10.1);
            const FVector Crease = At(End*11.,3.1);
            Paper.Face(At(End*11.,0.),Crease,Proa,PaperUnderside);
            Paper.Face(Crease,At(End*11.,8.2),Proa,Ivory);
            Paper.Face(At(End*11.,8.2),FVector(End*13.7,0,5.5),Proa,Blue);
        }
    }
    Paper.Quad(FVector(-11,-.65,0),FVector(11,-.65,0),FVector(11,.65,0),FVector(-11,.65,0),PaperUnderside);
    Paper.Apply(Hull,Palette);
    for (int I=0; I<2; ++I)
    {
        FSheet Fold;
        const double Side = I==0 ? -1. : 1.;
        Fold.Face(FVector(-12,Side*.2,0),FVector(12,Side*.2,0),FVector(-1.5,Side*.85,14.5),I==0?Ivory:Blue);
        Fold.Apply(Flaps[I],Palette);
    }

    // A working field-recorder prop and engraved chart rest on a quay lectern.
    if (Recorder)
    {
        FSheet Postcard;
        Postcard.Box({0,0,35},{6,5,70},Brass);
        Postcard.Box({0,0,71},{59,46,3},Timber);
        Postcard.Box({-6,3,72.6},{35,31,.28},Ivory);
        for (int I=0; I<3; ++I)
            Postcard.Box({-17.+9.*I,5.+2.*I,72.82},{1.2,13,.08},Blue);
        Postcard.Box({-8,12,72.82},{24,1,.08},Blue);
        Postcard.Box({-6,2,72.91},{3,2,.19},Red,28);
        Postcard.Tube({-25,18,72.6},{-25,18,95.5},.66,Brass);
        Postcard.Tube({-25,18,95.5},{-20,18,105},.66,Brass);
        Postcard.Tube({-20,18,105},{-12,14,106},.66,Brass);
        Postcard.Tube({-12,14,104},{-12,14,106},3.8,Brass,20);
        Postcard.Tube({-12,14,103.7},{-12,14,104},3.15,Ivory,20);
        Postcard.Apply(Recorder,Palette);
    }

    FSheet Device;
    Device.Case(3.9,7.6,0.,2.35,Ink);
    Device.Case(3.83,7.48,2.35,2.61,Aluminum);
    Device.Case(3.69,7.36,2.61,2.84,Ink);
    Device.Box({0,1.6,2.96},{5.7,4.3,.2},SeaGlass);
    for (int Channel=0;Channel<2;++Channel)
        for (int Bar=0;Bar<4-Channel;++Bar)
            Device.Box({-1.82+Bar*.78,1.25+Channel*.88,3.08},{.54,.41,.1},Ink);
    Device.Tube({0,-2.47,2.88},{0,-2.47,3.19},1.08,Aluminum,18);
    Device.Tube({0,-2.47,3.19},{0,-2.47,3.38},.72,RecordingLed,18);
    Device.Face({-2.79,-2.78,2.92},{-1.89,-2.39,2.92},{-2.79,-1.98,2.92},Ivory);
    Device.Box({2.28,-2.38,2.99},{.83,.83,.2},Ivory);
    for (int Slit=0;Slit<5;++Slit)
        Device.Box({(Slit-2)*.66,-5.62,2.89},{.24,1.48,.12},Aluminum);
    // Two crossed, angled capsules with open dark gaps between the protective ribs.
    for (double Side : {-1.,1.})
    {
        const FVector BasePoint(Side*2.22,5.85,1.6);
        const FVector Tip(-Side*1.65,12.5,3.8+Side*1.05);
        const FVector Axis=Tip-BasePoint;
        Device.Tube(BasePoint,BasePoint+Axis*.24,.82,Brass);
        Device.Tube(BasePoint+Axis*.22,Tip,.99,Ink,16);
        for (int Rib=0;Rib<=6;++Rib)
        {
            const double T=.29+.108*Rib;
            Device.Tube(BasePoint+Axis*T,BasePoint+Axis*(T+.032),1.10,Aluminum,16);
        }
        Device.Tube(Tip,Tip+Axis*.065,.96,Aluminum,16);
    }
    // Short woven wrist loop attached to the case. It travels with the portable recorder.
    const FVector Cord[]={{2.8,-7.1,1.2},{3.3,-8.2,.72},{3.7,-10.1,.42},
        {3.0,-11.9,.37},{1.8,-11.2,.37},{2.0,-9.3,.53},{2.8,-7.1,1.2}};
    for (int I=1;I<UE_ARRAY_COUNT(Cord);++I) Device.Tube(Cord[I-1],Cord[I],.17,Ink,6);
    Device.Apply(Handset,Palette);
    if (Bands)
    {
        FSheet Marks;
        for (double Z : {146.,160.,174.}) Marks.Box({0,0,Z},{10.4,10.4,3.6},Brass);
        Marks.Apply(Bands,Palette);
    }
}

void ACoastRoleSession::PlayHarbourSound(bool Water)
{
    constexpr int Rate = 24000;
    constexpr int Count = int(Rate*2.25);
    TArray<int16> Samples;
    Samples.SetNumUninitialized(Count);
    uint32 Seed = 845687;
    double Surf = 0.;
    for (int I=0; I<Count; ++I)
    {
        const double T = double(I)/Rate;
        Seed = Seed*1664525u+1013904223u;
        const double Noise = (double(Seed)/4294967295.)*2.-1.;
        Surf += .085*(Noise-Surf);
        double SignalValue = 0.;
        if (Water)
        {
            const double E = FMath::Square(FMath::Sin(PI*T/2.25));
            SignalValue = E*(.90*Surf+.08*Noise)*(1.+.25*FMath::Sin(11.*T));
        }
        else
        {
            for (double Start : {.06,.39,1.10})
            {
                const double D = T-Start;
                if (D < 0.) continue;
                const double Attack = FMath::Min(1., D/.004);
                SignalValue += Attack*(.45*FMath::Sin(2*PI*179.*D)*FMath::Exp(-20.*D)
                    +.19*FMath::Sin(2*PI*387.*D)*FMath::Exp(-38.*D)+.29*Noise*FMath::Exp(-90.*D));
            }
        }
        Samples[I] = int16(FMath::Clamp(SignalValue,-1.,1.)*27500.);
    }
    Bell->Stop();
    auto* Wave = NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Rate);
    Wave->NumChannels = 1;
    Wave->Duration = 2.25f;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
    Bell->SetSound(Wave);
    Bell->bOverrideAttenuation = true;
    Bell->AttenuationOverrides.bSpatialize = true;
    Bell->AttenuationOverrides.AttenuationShapeExtents = FVector(220,0,0);
    Bell->AttenuationOverrides.FalloffDistance = 1600.f;
    Bell->SetWorldLocation(Water ? FVector(688,-180,-42) : FVector(513,-230,52));
    Bell->Play();
    ChimeTime = 0.f;
}
