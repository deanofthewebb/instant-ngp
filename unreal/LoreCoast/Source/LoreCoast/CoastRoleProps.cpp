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
enum ESurface { Ivory, Blue, Ink, Brass, SeaGlass, Timber, Red, Aluminum, RecordingLed, PaperUnderside,
    Rubber, Graphite, DisplayGlass, DisplayInk, DisplayGhost, RecordButton, FurRoot, FurPile, FurTip };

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
    static FVector2D RoundedCorner(int I, double X, double Y, double Radius)
    {
        const int Corner = (I / 5) % 4;
        const double Angle = (Corner + (I % 5) / 4.) * UE_HALF_PI;
        const double CX = Corner == 0 || Corner == 3 ? X - Radius : Radius - X;
        const double CY = Corner < 2 ? Y - Radius : Radius - Y;
        return {CX + Radius * FMath::Cos(Angle), CY + Radius * FMath::Sin(Angle)};
    }
    void Case(FVector Centre, double X, double Y, double Height, double Radius, ESurface Surface)
    {
        const double Bevel = FMath::Min(Height * .35, Radius * .3);
        for (int I = 0; I < 20; ++I)
        {
            const FVector2D A = RoundedCorner(I, X, Y, Radius), B = RoundedCorner(I+1, X, Y, Radius);
            const FVector2D C = RoundedCorner(I, X-Bevel, Y-Bevel, Radius-Bevel), D = RoundedCorner(I+1, X-Bevel, Y-Bevel, Radius-Bevel);
            Quad(Centre+FVector(C,0),Centre+FVector(D,0),Centre+FVector(B,Bevel),Centre+FVector(A,Bevel),Surface);
            Quad(Centre+FVector(A,Bevel),Centre+FVector(B,Bevel),Centre+FVector(B,Height-Bevel),Centre+FVector(A,Height-Bevel),Surface);
            Quad(Centre+FVector(A,Height-Bevel),Centre+FVector(B,Height-Bevel),Centre+FVector(D,Height),Centre+FVector(C,Height),Surface);
            Face(Centre+FVector(0,0,Height),Centre+FVector(C,Height),Centre+FVector(D,Height),Surface);
            Face(Centre,Centre+FVector(D,0),Centre+FVector(C,0),Surface);
        }
    }
    void Bezel(FVector Centre, double X, double Y, double Lip, ESurface Surface)
    {
        for (int I = 0; I < 20; ++I)
        {
            const FVector2D A = RoundedCorner(I,X,Y,.25), B = RoundedCorner(I+1,X,Y,.25);
            const FVector2D C = RoundedCorner(I,X-Lip,Y-Lip,.13), D = RoundedCorner(I+1,X-Lip,Y-Lip,.13);
            Quad(Centre+FVector(A,0),Centre+FVector(B,0),Centre+FVector(B,.13),Centre+FVector(A,.13),Surface);
            Quad(Centre+FVector(A,.13),Centre+FVector(B,.13),Centre+FVector(D,.11),Centre+FVector(C,.11),Surface);
            Quad(Centre+FVector(C,.11),Centre+FVector(D,.11),Centre+FVector(D,0),Centre+FVector(C,0),Surface);
        }
    }
    // A wool pile has a soft rounded silhouette with short fibres leaning away from the collar.
    void Windscreen()
    {
        constexpr int Sides=32, Rows=18;
        const FVector Centre(0,5.25,1.37), Radii(2.65,1.84,1.48);
        auto SurfacePoint=[&](const FVector& N)
        {
            const double Grain = .039*FMath::Sin(14*N.X+3*N.Z)*FMath::Sin(19*N.Z-7*N.Y)
                + .020*FMath::Sin(33*N.Y+12*N.Z);
            return Centre+N*Radii*(1.+Grain);
        };
        auto Ring=[&](int I,int J)
        {
            const double A=2.*PI*I/Sides, B=PI*J/Rows;
            return FVector(FMath::Cos(A)*FMath::Sin(B),FMath::Sin(A)*FMath::Sin(B),FMath::Cos(B));
        };
        auto SkinTriangle=[&](FVector A,FVector B,FVector C)
        {
            const FVector PA=SurfacePoint(A), PB=SurfacePoint(B), PC=SurfacePoint(C);
            const int V0=Mesh.AppendVertex(PA),V1=Mesh.AppendVertex(PC),V2=Mesh.AppendVertex(PB);
            const FVector3f N0((A/Radii).GetSafeNormal()),N1((C/Radii).GetSafeNormal()),N2((B/Radii).GetSafeNormal());
            Mesh.SetVertexNormal(V0,N0); Mesh.SetVertexNormal(V1,N1); Mesh.SetVertexNormal(V2,N2);
            const int T=Mesh.AppendTriangle(V0,V1,V2); auto* Normals=Mesh.Attributes()->PrimaryNormals();
            Normals->SetTriangle(T, UE::Geometry::FIndex3i(Normals->AppendElement(N0),Normals->AppendElement(N1),Normals->AppendElement(N2)));
            Mesh.Attributes()->GetMaterialID()->SetValue(T,static_cast<int32>(FurRoot));
        };
        for(int J=0; J<Rows; ++J) for(int I=0; I<Sides; ++I)
        {
            const FVector A=Ring(I,J),B=Ring(I,J+1),C=Ring(I+1,J+1),D=Ring(I+1,J);
            if(J!=Rows-1) SkinTriangle(A,B,C);
            if(J!=0) SkinTriangle(A,C,D);
        }
        FRandomStream Grain(48617);
        constexpr int Fibres=610;
        for(int I=0; I<Fibres; ++I)
        {
            const double Z=1.-2.*(I+.5)/Fibres, A=2.39996322973*I, R=FMath::Sqrt(1.-Z*Z);
            const FVector N(R*FMath::Cos(A),R*FMath::Sin(A),Z);
            const FVector Normal=(N/Radii).GetSafeNormal();
            const FVector Direction(.27*FMath::Sin(7*N.Y+N.X),.96,.25*N.Z);
            const FVector Lean=(Direction-Normal*FVector::DotProduct(Direction,Normal)).GetSafeNormal();
            const FVector W=FVector::CrossProduct(Normal,Lean)*Grain.FRandRange(.035f,.074f);
            const FVector P=SurfacePoint(N)-Normal*.025;
            const FVector Mid=P+Normal*.10+Lean*.12;
            const FVector Tip=P+Normal*Grain.FRandRange(.13f,.22f)+Lean*Grain.FRandRange(.24f,.43f);
            const float Shade=Grain.FRand();
            const ESurface Fibre=Shade<.39f ? FurRoot : Shade<.88f ? FurPile : FurTip;
            Quad(P-W,P+W,Mid+W*.56,Mid-W*.56,Fibre);
            Face(Mid-W*.56,Mid+W*.56,Tip,Fibre);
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
        FColor(181,190,192), FColor(238,47,43), FColor(132,115,100),
        FColor(42,43,45), FColor(66,69,71), FColor(99,123,116), FColor(32,50,46),
        FColor(82,104,96), FColor(172,41,41), FColor(74,77,80), FColor(101,104,106), FColor(137,139,138)};
    const float Roughness[]={.66f,.66f,.66f,.32f,.66f,.66f,.66f,.66f,.66f,.66f,
        .82f,.59f,.34f,.40f,.40f,.57f,.98f,.96f,.95f};
    static_assert(UE_ARRAY_COUNT(Roughness)==UE_ARRAY_COUNT(Colors));
    TArray<UMaterialInterface*> Palette;
    for (int I = 0; I < UE_ARRAY_COUNT(Colors); ++I)
    {
        auto* Mat = Base ? UMaterialInstanceDynamic::Create(Base,Owner) : nullptr;
        if (Mat)
        {
            Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor(Colors[I]));
            Mat->SetScalarParameterValue(TEXT("Roughness"), Roughness[I]);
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
    if (!Handset && !Recorder && !Bands) return;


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
    // Centimetres. The mic fur, grip case and display stack fit in a hand at the walking camera scale.
    Device.Case({0,0,0},2.83,4.70,1.94,.58,Rubber);
    Device.Case({0,0,1.70},2.72,4.56,.40,.50,Graphite);
    Device.Case({0,0,1.96},2.64,4.47,.22,.46,Rubber);
    Device.Case({0,1.70,2.18},2.14,1.24,.065,.18,DisplayGlass);
    Device.Bezel({0,1.70,2.18},2.25,1.35,.17,Graphite);
    for (int Channel=0; Channel<2; ++Channel)
    {
        const double Y=1.13+Channel*.61;
        for (int Bar=0; Bar<9; ++Bar)
        {
            const double X=-1.64+Bar*.35;
            const bool Lit=Bar<6-Channel*2;
            Device.Box({X,Y,2.255},{.25,.29,.018},Lit ? DisplayInk : DisplayGhost);
        }
    }
    Device.Box({-1.07,2.44,2.255},{1.46,.12,.018},DisplayInk);
    Device.Box({1.30,2.42,2.255},{.52,.14,.018},DisplayInk);
    Device.Tube({0,-1.31,2.17},{0,-1.31,2.28},.83,Graphite,24);
    Device.Tube({0,-1.31,2.28},{0,-1.31,2.43},.58,RecordButton,24);
    Device.Tube({1.70,3.58,2.18},{1.70,3.58,2.26},.115,RecordingLed,12);
    Device.Case({-2.76,-.90,.63},.19,.89,.36,.11,Graphite);
    for (int Row=0;Row<2;++Row) for (int Col=0;Col<5;++Col)
    {
        const FVector P((Col-2)*.38,-3.44+.34*Row,2.178);
        Device.Tube(P,P+FVector(0,0,.012),.105,Ink,8);
    }
    Device.Case({0,4.29,.50},1.61,.65,1.34,.34,Graphite);
    Device.Windscreen();
    const FVector Cord[]={{2.32,-4.27,.80},{2.61,-4.82,.66},{2.71,-5.66,.41},
        {2.48,-6.32,.33},{2.08,-6.46,.35},{1.86,-6.00,.41},{2.00,-5.03,.58},{2.32,-4.27,.80}};
    for (int I=1;I<UE_ARRAY_COUNT(Cord);++I) Device.Tube(Cord[I-1],Cord[I],.085,Ink,6);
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
