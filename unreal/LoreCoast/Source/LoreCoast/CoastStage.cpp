#include "CoastStage.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureCube.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
const FName StageTag(TEXT("CoastTerminalPart"));

enum class EFinish : uint8
{
    Terrazzo,
    Sandstone,
    Stucco,
    Ceramic,
    SeaGlass,
    Glazing,
    Bronze,
    Enamel,
    Grille,
    Timber,
    Water,
    LightGlass,
    RailPaint,
    Curb,
    Horizon,
    HorizonFar,
    Sky,
    Count
};
enum class EShape : uint8
{
    Box,
    Cylinder
};

struct FSurface
{
    FColor Color;
    float Roughness;
    float Metal;
    float Glow;
    const TCHAR *Material;
};
const FSurface Palette[] = {{FColor(141, 146, 141), .23f, 0, 0, TEXT("M_CoastTerrazzo")},
                            {FColor(192, 166, 139), .72f, 0, 0, TEXT("M_CoastSandstone")},
                            {FColor(226, 210, 176), .81f, 0, 0, TEXT("M_CoastFinish")},
                            {FColor(53, 126, 122), .27f, .04f, 0, TEXT("M_CoastFinish")},
                            {FColor(145, 201, 182), .41f, .02f, 0, TEXT("M_CoastFinish")},
                            {FColor(37, 75, 86), .19f, .33f, 0, TEXT("M_CoastFinish")},
                            {FColor(177, 122, 64), .31f, .77f, 0, TEXT("M_CoastFinish")},
                            {FColor(183, 78, 58), .36f, .14f, 0, TEXT("M_CoastFinish")},
                            {FColor(32, 51, 57), .52f, .24f, 0, TEXT("M_CoastFinish")},
                            {FColor(116, 85, 65), .64f, 0, 0, TEXT("M_CoastFinish")},
                            {FColor(43, 95, 104), .20f, .15f, 0, TEXT("M_CoastWater")},
                            {FColor(255, 203, 133), .33f, .03f, 2.8f, TEXT("M_CoastFinish")},
                            {FColor(77, 100, 98), .48f, .18f, 0, TEXT("M_CoastFinish")},
                            {FColor(177, 168, 142), .67f, 0, 0, TEXT("M_CoastFinish")},
                            {FColor(56, 87, 89), .96f, 0, 0, TEXT("M_CoastFinish")},
                            {FColor(92, 128, 138), .98f, 0, 0, TEXT("M_CoastFinish")},
                            {FColor(114, 147, 162), 1.f, 0, 0, TEXT("M_CoastSky")}};
static_assert(UE_ARRAY_COUNT(Palette) == static_cast<int32>(EFinish::Count));

// Accumulate local transforms first, then register one mesh component per finish,
// shape and collision class. Individual slats, reveals and voussoirs are instances.
struct FStageGeometry
{
    struct FBatch
    {
        EShape Shape;
        EFinish Finish;
        bool bSolid;
        TArray<FTransform> Transforms;
    };
    TArray<FBatch> Batches;

    void Piece(EShape Shape, EFinish Finish, FVector At, FVector Size, FRotator Rotation = FRotator::ZeroRotator,
               bool bSolid = false)
    {
        FBatch *Batch = Batches.FindByPredicate(
            [=](const FBatch &B) { return B.Shape == Shape && B.Finish == Finish && B.bSolid == bSolid; });
        if (!Batch)
        {
            Batch = &Batches.Add_GetRef(FBatch{Shape, Finish, bSolid, {}});
        }
        Batch->Transforms.Emplace(Rotation, At, Size / 100.0);
    }
    void Box(EFinish F, FVector P, FVector S, bool Solid = false)
    {
        Piece(EShape::Box, F, P, S, FRotator::ZeroRotator, Solid);
    }
    void Drum(EFinish F, FVector P, FVector S)
    {
        Piece(EShape::Cylinder, F, P, S);
    }
    void Bar(EFinish F, FVector A, FVector B, float Width, float Depth)
    {
        const FVector Span = B - A;
        Piece(EShape::Box, F, (A + B) * .5, FVector(Width, Depth, Span.Size()),
              FRotationMatrix::MakeFromZ(Span.GetSafeNormal()).Rotator());
    }
    // A box with fully rounded ends in plan, the defining horizontal canopy line.
    void Canopy(EFinish F, float X, float Y, float Z, float Width, float Depth, float Height)
    {
        const float HalfStraight = (Width - Depth) * .5f;
        Box(F, {X, Y, Z}, {Width - Depth, Depth, Height});
        for (float S : {-1.f, 1.f})
            Drum(F, {X + S * HalfStraight, Y, Z}, {Depth, Depth, Height});
    }
};

using F = EFinish;

// Landward passenger hall. The timber ceiling rises toward the harbor, with a
// clear central aisle. All load-bearing piers and furniture sit outside it.
void BuildPassengerHall(FStageGeometry &G)
{
    // Butt the approach slab up to the existing apron at Y=-470, at the same level.
    G.Box(F::Terrazzo, {0, -1555, -12}, {1820, 2170, 24}, true);
    for (float Side : {-1.f, 1.f})
    {
        G.Box(F::Sandstone, {Side * 900, -1555, -36}, {20, 2170, 72}, true);
        // Long inset aggregate strips lead from the forecourt to the unlit lantern.
        G.Box(F::Sandstone, {Side * 250, -1555, .12}, {18, 2170, .24});
        G.Box(F::Bronze, {Side * 238, -1555, .2}, {2.2, 2170, .4});
    }
    for (int32 Joint = 0; Joint < 10; ++Joint)
        G.Box(F::Curb, {0, -535 - 225.f * Joint, .08}, {1770, 1.6, .16});

    // An asymmetric gull-wing section has a low landward eave and slender,
    // upturned tips. Each transverse strip follows the same continuous roof.
    auto RoofHeight = [](float X)
    {
        const float T = X / 860.f;
        return 420.f + 86.f * T * T + 19.f * T;
    };
    constexpr int32 RoofBays = 28;
    const float BayWidth = 1720.f / RoofBays;
    for (int32 I = 0; I < RoofBays; ++I)
    {
        const float X0 = -860.f + I * BayWidth, X1 = X0 + BayWidth;
        const float Z0 = RoofHeight(X0), Z1 = RoofHeight(X1);
        const float X = .5f * (X0 + X1), Z = .5f * (Z0 + Z1);
        const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(Z1 - Z0, BayWidth));
        const float Span = FMath::Sqrt(BayWidth * BayWidth + FMath::Square(Z1 - Z0));
        // In plan the forecourt edge sweeps forward at the asymmetric west wing.
        const float Front = -1730.f - 185.f * FMath::Square((860.f - X) / 1720.f);
        const float Back = -920.f + 82.f * FMath::Square(X / 860.f);
        const float Mid = (Front + Back) * .5f;
        const FRotator Tilt(Pitch, 0, 0);
        G.Piece(EShape::Box, F::Stucco, {X, Mid, Z}, {Span + .5f, Back - Front, 20}, Tilt);
        G.Piece(EShape::Box, F::Ceramic, {X, Front, Z + 3}, {Span + .5f, 9, 18}, Tilt);
        G.Piece(EShape::Box, F::Bronze, {X, Front - 4, Z - 6}, {Span + .5f, 4, 3}, Tilt);
        // Battens read at grazing angles in the shade without twenty-eight unique meshes.
        for (float Offset : {-.25f, .25f})
            G.Box(F::Timber, {X + Offset * BayWidth, Mid, Z - 15}, {7, Back - Front - 20, 11});
    }
    for (float Side : {-1.f, 1.f})
    {
        for (float Y : {-1650.f, -1320.f, -1000.f})
        {
            const float X = Side * 490.f;
            G.Drum(F::Sandstone, {X, Y, 11}, {49, 49, 22});
            G.Drum(F::SeaGlass, {X, Y, 164}, {29, 29, 300});
            for (float Wing : {-1.f, 1.f})
            {
                const float TopX = X + Wing * 118;
                G.Bar(F::SeaGlass, {X, Y, 301}, {TopX, Y, RoofHeight(TopX) - 13}, 17, 21);
            }
        }
        // A recessed waiting bay, with slatted back and seat on two stone shoes.
        const float SeatX = Side * 615;
        for (float Y : {-1475.f, -1185.f})
        {
            for (float End : {-77.f, 77.f})
                G.Box(F::Sandstone, {SeatX, Y + End, 20}, {45, 13, 40}, true);
            for (int32 Slat = 0; Slat < 4; ++Slat)
                G.Box(F::Timber, {SeatX + Side * (Slat * 10 - 15), Y, 43}, {8, 184, 6});
            for (float End : {-69.f, 69.f})
                G.Bar(F::Bronze, {SeatX + Side * 15, Y + End, 37}, {SeatX + Side * 27, Y + End, 86}, 4, 4);
            for (float Z : {62.f, 73.f, 84.f})
                G.Box(F::Timber, {SeatX + Side * (20 + (Z - 62) * .18), Y, Z}, {5, 184, 8});
        }
    }
    // Clerestory and glazing behind the waiting bay stop below the roof so the
    // shadow gap remains visible. The seaward side stays open to the water.
    for (int32 Pane = 0; Pane < 5; ++Pane)
    {
        const float Y = -1585 + 125.f * Pane;
        G.Box(F::Sandstone, {-752, Y, 36}, {20, 125, 72}, true);
        G.Box(F::Glazing, {-754, Y, 183}, {8, 121, 219});
        G.Box(F::Bronze, {-746, Y - 62, 185}, {12, 5, 230});
        G.Box(F::Bronze, {-746, Y, 250}, {12, 125, 4});
    }
    // Seawall stanchions frame the side view without crossing the player aisle.
    for (int32 I = 0; I <= 12; ++I)
    {
        const float Y = -2580 + 169.f * I;
        G.Drum(F::RailPaint, {877, Y, 52}, {8, 8, 104});
        if (I < 12)
            for (float Z : {57.f, 103.f})
                G.Bar(F::RailPaint, {877, Y, Z}, {877, Y + 169, Z}, 4, 4);
    }
}

void BuildPromenade(FStageGeometry &G)
{
    // East seawall ends at X=535. The central promenade stays flush for wheels and feet.
    G.Box(F::Terrazzo, {-190, 90, -12}, {1450, 1120, 24}, true);
    G.Box(F::Sandstone, {525, 90, -47}, {22, 1120, 91}, true);
    G.Box(F::Curb, {525, 90, -2}, {26, 1120, 9});
    for (float X : {-132.f, 132.f})
        G.Box(F::Bronze, {X, 130, .18}, {2.5, 1000, .36});
    for (int32 N = -3; N <= 4; ++N)
    {
        G.Box(F::Curb, {-190, N * 135.f, .13}, {1400, 1.5, .26});
    }
    // Drain just outside the landward route, with slotted bronze covers.
    G.Box(F::Grille, {292, 175, -.7}, {17, 690, 2});
    for (int32 N = 0; N < 33; ++N)
        G.Box(F::Bronze, {292, -155 + N * 20.f, .25}, {15, 2, .5});
    for (int32 I = 0; I < 7; ++I)
    {
        const float Y = -390 + I * 160.f;
        G.Drum(F::RailPaint, {513, Y, 29}, {9, 9, 58});
        G.Drum(F::Bronze, {513, Y, 59}, {10, 10, 3});
        if (I < 6)
            G.Bar(F::RailPaint, {513, Y, 50}, {513, Y + 160, 50}, 3.5, 3.5);
    }
}

void BuildArcade(FStageGeometry &G)
{
    const float Front = 330;
    // Four recessed ticket windows, protected by the low seaward canopy.
    G.Box(F::Stucco, {-357, 506, 108}, {376, 126, 216}, true);
    G.Box(F::Ceramic, {-357, 440, 26}, {380, 8, 52});
    G.Box(F::Sandstone, {-357, 433, 56}, {385, 21, 8});
    for (int32 I = 0; I < 4; ++I)
    {
        const float X = -500 + I * 95.f;
        G.Box(F::Grille, {X, 439, 127}, {84, 12, 124});
        G.Box(F::Glazing, {X, 431, 137}, {73, 6, 85});
        G.Box(F::Bronze, {X, 424, 134}, {3.5, 4, 85});
        G.Box(F::Bronze, {X, 424, 154}, {72, 4, 3});
        G.Box(F::Sandstone, {X, 415, 90}, {83, 35, 9});
    }
    // Five piers and a segmented, constant-thickness elliptical arch between them.
    // The opening remains empty below the soffit; each stone meets the next at the keystone.
    const float First = -604, Bay = 172, Spring = 147, Rise = 61;
    for (int32 I = 0; I <= 4; ++I)
    {
        const float X = First + I * Bay;
        G.Box(F::Sandstone, {X, Front, Spring * .5f}, {23, 36, Spring}, true);
        G.Box(F::Ceramic, {X, Front - 19, 40}, {19, 3.4, 64});
        G.Box(F::Sandstone, {X, Front, Spring}, {36, 42, 9});
        if (I == 4)
            continue;
        const float Center = X + Bay * .5f;
        for (int32 J = 0; J < 18; ++J)
        {
            auto Edge = [=](int32 K) {
                const double T = PI * K / 18.0;
                return FVector(Center + (Bay * .5f - 8) * FMath::Cos(T), Front, Spring + Rise * FMath::Sin(T));
            };
            const FVector A = Edge(J), B = Edge(J + 1), D = B - A;
            // Tangent in the X/Z plane; Y always follows the depth of the arcade.
            G.Piece(EShape::Box, F::Sandstone, (A + B) * .5, {D.Size() + .8, 36, 13},
                    FRotator(FMath::RadiansToDegrees(FMath::Atan2(D.Z, D.X)), 0, 0));
            // Infill the curved spandrel up to the level canopy beam.
            const float Top = 218;
            const float Bottom = (A.Z + B.Z) * .5f + 3;
            G.Box(F::Stucco, {(A.X + B.X) * .5f, Front + 5, (Bottom + Top) * .5f},
                  {FMath::Abs(A.X - B.X) + .6, 28, Top - Bottom});
        }
    }
    G.Canopy(F::Stucco, -255, 392, 223, 888, 218, 26);
    G.Canopy(F::SeaGlass, -255, 392, 237, 894, 224, 5);
    G.Canopy(F::Ceramic, -255, 392, 230, 891, 221, 2.5);
    G.Canopy(F::Sandstone, -258, 468, 254, 694, 164, 26);
    G.Canopy(F::SeaGlass, -258, 468, 269, 698, 168, 6);
    for (float X : {-519.f, -347.f, -175.f, -3.f})
    {
        G.Drum(F::Bronze, {X, 352, 209}, {24, 24, 7});
        G.Drum(F::LightGlass, {X, 352, 204}, {18, 18, 4});
    }
    // Raised speed lines turn the corner into the lower ticket-office wing.
    for (float Z : {169.f, 181.f, 193.f})
        G.Box(F::SeaGlass, {-357, 440, Z}, {383, 7, 4});
}

void BuildTideTower(FStageGeometry &G)
{
    const float X = -385, Y = 526;
    G.Box(F::Stucco, {X, Y, 335}, {135, 109, 185}, true);
    G.Box(F::Sandstone, {X, Y, 431}, {141, 114, 10});
    G.Box(F::Stucco, {X, Y + 3, 455}, {106, 89, 42});
    G.Box(F::SeaGlass, {X, Y + 3, 477}, {112, 94, 6});
    G.Box(F::Stucco, {X, Y + 7, 490}, {71, 68, 22});
    G.Box(F::Bronze, {X, Y + 7, 504}, {77, 73, 4});
    for (float Side : {-1.f, 1.f})
    {
        G.Box(F::SeaGlass, {X + Side * 52, Y - 57, 347}, {8, 10, 154});
        G.Box(F::Sandstone, {X + Side * 62, Y - 55, 332}, {4, 7, 122});
    }
    // Enamel tide dial, weathered brass rim, quarter marks and a vermilion pointer.
    const FRotator Face(0, 0, 90);
    G.Piece(EShape::Cylinder, F::Bronze, {X, Y - 56, 363}, {84, 84, 9}, Face);
    G.Piece(EShape::Cylinder, F::Glazing, {X, Y - 62, 363}, {74, 74, 5}, Face);
    for (int32 I = 0; I < 12; ++I)
    {
        const double T = I * PI / 6;
        G.Piece(EShape::Box, F::Sandstone, {X + 31 * FMath::Sin(T), Y - 65, 363 + 31 * FMath::Cos(T)},
                {I % 3 == 0 ? 2.9 : 1.6, 2.3, I % 3 == 0 ? 8.0 : 4.3},
                FRotator(-FMath::RadiansToDegrees(T), 0, 0));
    }
    G.Bar(F::Enamel, {X - 6, Y - 67, 358}, {X + 20, Y - 67, 382}, 4, 4);
    G.Piece(EShape::Cylinder, F::Bronze, {X, Y - 68, 363}, {7, 7, 4}, Face);
    for (int32 I = 0; I < 5; ++I)
        G.Box(F::Grille, {X, Y - 56, 284 + I * 5.f}, {48, 6, 2.6});
}

void BuildHarbor(FStageGeometry &G)
{
    // Planter rims sit outside the puzzle footprint. Their salt-tolerant palms are
    // two instances of an original mesh, prepared with the surface scans.
    for (const FVector &Center : {FVector(-541, 214, 0), FVector(395, 478, 0)})
    {
        G.Drum(F::Sandstone, Center + FVector(0, 0, 12), {100, 100, 24});
        G.Drum(F::Timber, Center + FVector(0, 0, 24), {85, 85, 3});
    }
    G.Box(F::Water, {35, 640, -54}, {11500, 10540, 4});
    for (float Y : {325.f, 690.f})
    {
        G.Box(F::Timber, {785, Y, -15}, {498, 55, 12});
        for (int32 K = 0; K < 5; ++K)
        {
            const float X = 561 + K * 108.f;
            G.Drum(F::Timber, {X, Y + 25, -28}, {13, 13, 77});
            G.Drum(F::RailPaint, {X, Y + 25, 7}, {17, 17, 7});
        }
    }
    // Low working launch: stepped chine, a rub rail, wheelhouse, windshield and roof.
    G.Canopy(F::Grille, 802, 485, -35, 309, 84, 21);
    G.Canopy(F::Stucco, 802, 485, -20, 323, 91, 16);
    G.Canopy(F::Enamel, 802, 485, -11, 324, 92, 3);
    G.Box(F::Timber, {800, 485, -7}, {240, 67, 5});
    G.Box(F::Stucco, {819, 485, 10}, {110, 64, 30});
    G.Box(F::Glazing, {819, 485, 44}, {100, 57, 38});
    for (float X : {768.f, 814.f, 870.f})
        G.Box(F::Stucco, {X, 485, 44}, {4, 61, 39});
    G.Canopy(F::Stucco, 819, 485, 65, 135, 80, 7);
    G.Bar(F::Bronze, {819, 485, 68}, {819, 485, 112}, 3, 3);

    // The silhouette is layered across the water at two distances. Instance groups
    // share a finish; the far wharf deliberately stays darker than the playable pier.
    for (int32 I = 0; I < 16; ++I)
    {
        const float X = -2460 + I * 317.f;
        const float H = 62.f + 31.f * ((I * 7) % 5);
        G.Box(F::HorizonFar, {X, 2480, H / 2 - 55}, {145 + float((I * 29) % 106), 135, H});
        G.Box(F::HorizonFar, {X + 13, 2480, H - 46}, {88, 99, 19});
    }
    // Extend the existing wharf west to meet the passenger boarding opening.
    G.Box(F::Horizon, {-965, 1850, 13}, {1180, 45, 31});
    for (int32 I = 0; I < 12; ++I)
        G.Box(F::Horizon, {-1510 + I * 100.f, 1850, -21}, {11, 23, 43});
    for (float X : {-1080.f, -724.f})
    {
        G.Bar(F::Horizon, {X, 1850, 22}, {X, 1850, 181}, 8, 8);
        G.Bar(F::Horizon, {X, 1850, 172}, {X + 87, 1850, 94}, 5, 5);
    }
    // The two-sided sky samples the same directional environment as the skylight.
    G.Box(F::Sky, {0, 0, 0}, {40000, 40000, 40000});
}
} // namespace

ACoastStage::ACoastStage()
{
    PrimaryActorTick.bCanEverTick = false;
    auto *Scene = CreateDefaultSubobject<USceneComponent>(TEXT("TerminalOrigin"));
    Scene->SetMobility(EComponentMobility::Static);
    SetRootComponent(Scene);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    UnitBox = Box.Object;
    UnitCylinder = Cylinder.Object;
    PreviewMaterial = Material.Object;

    auto *Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("DuskKey"));
    Sun->SetupAttachment(Scene);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetRelativeRotation(FRotator(-28, 49, 0));
    Sun->SetLightColor(FLinearColor(FColor(255, 212, 172)));
    Sun->SetIntensity(2.8f);
    Sun->SetLightSourceAngle(1.4f);
    Sun->DynamicShadowDistanceMovableLight = 1600;
    Sun->DynamicShadowCascades = 1;

    auto *Sky = CreateDefaultSubobject<USkyLightComponent>(TEXT("HarborSky"));
    Sky->SetupAttachment(Scene);
    Sky->SetMobility(EComponentMobility::Movable);
    Sky->SourceType = SLS_SpecifiedCubemap;
    Sky->SetLowerHemisphereColor(FLinearColor(.12f, .105f, .095f));
    Sky->SetIntensity(1.1f);
    Sky->SetCastShadows(false);

    BoardingLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FerryBoardingDoorLight"));
    BoardingLight->SetupAttachment(Scene);
    BoardingLight->SetMobility(EComponentMobility::Movable);
    BoardingLight->SetLightColor(FLinearColor(FColor(255, 205, 141)));
    BoardingLight->IntensityUnits = ELightUnits::Lumens;
    BoardingLight->SetIntensity(0.f);
    BoardingLight->SetAttenuationRadius(320.f);
    BoardingLight->SetCastShadows(false);

    // Only two small unshadowed point lights cover the four opal fixtures.
    for (int32 I = 0; I < 2; ++I)
    {
        auto *Lamp = CreateDefaultSubobject<UPointLightComponent>(I == 0 ? TEXT("TicketCounterPractical")
                                                                         : TEXT("ArcadePractical"));
        Lamp->SetupAttachment(Scene);
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetRelativeLocation(FVector(-435 + 344 * I, 345, 197));
        Lamp->SetLightColor(FLinearColor(FColor(255, 194, 128)));
        Lamp->IntensityUnits = ELightUnits::Lumens;
        Lamp->SetIntensity(470);
        Lamp->SetAttenuationRadius(218);
        Lamp->SetCastShadows(false);
    }
}

void ACoastStage::OnConstruction(const FTransform &Transform)
{
    Super::OnConstruction(Transform);
    BuildStage();
}

void ACoastStage::BeginPlay()
{
    Super::BeginPlay();
    if (auto* Sky = FindComponentByClass<USkyLightComponent>())
        if (auto* Environment = LoadObject<UTextureCube>(
                nullptr, TEXT("/Game/Coast/Materials/Sky/HarborDusk.HarborDusk")))
            Sky->SetCubemap(Environment);
    // A cooked map may omit construction-script instances. Spawned actors generally
    // already have their batches by this point.
    if (GetComponentsByTag(UInstancedStaticMeshComponent::StaticClass(), StageTag).IsEmpty())
        BuildStage();
    FerryHorn = LoadObject<USoundWave>(nullptr, TEXT("/Game/Coast/Audio/S_FerryAnswer.S_FerryAnswer"));
    FerryAttenuation = NewObject<USoundAttenuation>(this);
    FerryAttenuation->Attenuation.bAttenuate = true;
    FerryAttenuation->Attenuation.bSpatialize = true;
    FerryAttenuation->Attenuation.AttenuationShapeExtents = FVector(850, 0, 0);
    FerryAttenuation->Attenuation.FalloffDistance = 4100.f;
}

void ACoastStage::BuildStage()
{
    WaitingFerry = nullptr;
    BoardingGlass = nullptr;
    for (UActorComponent *Old : GetComponentsByTag(UStaticMeshComponent::StaticClass(), StageTag))
        Old->DestroyComponent();
    if (!UnitBox || !UnitCylinder || !PreviewMaterial)
        return;
    FStageGeometry Geometry;
    BuildPassengerHall(Geometry);
    BuildPromenade(Geometry);
    BuildArcade(Geometry);
    BuildTideTower(Geometry);
    BuildHarbor(Geometry);

    TMap<EFinish, UMaterialInstanceDynamic *> Finishes;
    for (const FStageGeometry::FBatch &Batch : Geometry.Batches)
    {
        const FSurface &Surface = Palette[static_cast<int32>(Batch.Finish)];
        UMaterialInstanceDynamic *&Finish = Finishes.FindOrAdd(Batch.Finish);
        if (!Finish)
        {
            const FString Package = FString(TEXT("/Game/Coast/Materials/")) + Surface.Material;
            UMaterialInterface *Master = nullptr;
            if (FPackageName::DoesPackageExist(Package))
                Master = LoadObject<UMaterialInterface>(nullptr, *(Package + TEXT(".") + Surface.Material));
            Finish = UMaterialInstanceDynamic::Create(Master ? Master : PreviewMaterial.Get(), this);
            Finish->SetVectorParameterValue(TEXT("Color"), FLinearColor(Surface.Color));
            Finish->SetScalarParameterValue(TEXT("Roughness"), Surface.Roughness);
            Finish->SetScalarParameterValue(TEXT("Metallic"), Surface.Metal);
            Finish->SetScalarParameterValue(TEXT("Glow"), Surface.Glow);
        }
        auto *Instances = NewObject<UInstancedStaticMeshComponent>(this);
        Instances->CreationMethod = EComponentCreationMethod::UserConstructionScript;
        Instances->ComponentTags.Add(StageTag);
        Instances->SetupAttachment(GetRootComponent());
        Instances->SetMobility(EComponentMobility::Static);
        Instances->SetStaticMesh(Batch.Shape == EShape::Box ? UnitBox.Get() : UnitCylinder.Get());
        Instances->SetMaterial(0, Finish);
        Instances->SetCollisionProfileName(Batch.bSolid ? TEXT("BlockAll") : TEXT("NoCollision"));
        Instances->SetCanEverAffectNavigation(Batch.bSolid);
        Instances->SetCastShadow(Batch.Finish != F::Sky && Batch.Finish != F::Water &&
                                 Batch.Finish != F::HorizonFar);
        Instances->AddInstances(Batch.Transforms, false, false, false);
        Instances->RegisterComponent();
    }

    // Review One at player eye height under the open edge of the passenger hall.
    // The three puzzle cells farther up the pier have independent unit identities.
    const TCHAR *OnePackage = TEXT("/Game/Coast/Characters/One/SM_CoastOne_Face03");
    if (FPackageName::DoesPackageExist(OnePackage))
    {
        UStaticMesh *OneMesh = LoadObject<UStaticMesh>(
            nullptr, TEXT("/Game/Coast/Characters/One/SM_CoastOne_Face03.SM_CoastOne_Face03"));
        if (OneMesh)
        {
            auto *One = NewObject<UStaticMeshComponent>(this);
            One->CreationMethod = EComponentCreationMethod::UserConstructionScript;
            One->ComponentTags.Add(StageTag);
            One->SetupAttachment(GetRootComponent());
            One->SetMobility(EComponentMobility::Static);
            One->SetStaticMesh(OneMesh);
            One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            One->SetCanEverAffectNavigation(false);
            // The cell and limbs are symmetric in plan. Eye relief shifts the
            // authored mesh's bounds center towards its face. This also
            // accounts for the Interchange coordinate conversion at import.
            const FVector Center = OneMesh->GetBoundingBox().GetCenter();
            const double FaceYaw = FMath::RadiansToDegrees(FMath::Atan2(Center.Y, Center.X));
            One->SetRelativeLocationAndRotation(FVector(-314, -1000, 0), FRotator(0, -70.0 - FaceYaw, 0));
            One->RegisterComponent();
        }
    }

    const TCHAR *FerryPackage = TEXT("/Game/Coast/Materials/Props/Ferry/SM_CoastFerry");
    if (FPackageName::DoesPackageExist(FerryPackage))
    {
        UStaticMesh *FerryMesh = LoadObject<UStaticMesh>(
            nullptr, TEXT("/Game/Coast/Materials/Props/Ferry/SM_CoastFerry.SM_CoastFerry"));
        if (FerryMesh)
        {
            auto *Ferry = NewObject<UStaticMeshComponent>(this);
            Ferry->CreationMethod = EComponentCreationMethod::UserConstructionScript;
            Ferry->ComponentTags.Add(StageTag);
            Ferry->SetupAttachment(GetRootComponent());
            Ferry->SetMobility(EComponentMobility::Static);
            Ferry->SetStaticMesh(FerryMesh);
            Ferry->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Ferry->SetCanEverAffectNavigation(false);
            // The waterline pivot is 25 cm aft of the bounds midpoint. Resolve
            // the imported longitudinal axis and berth bow-west, stern gate at the wharf.
            const FBox Bounds = FerryMesh->GetBoundingBox();
            const FVector Size = Bounds.GetSize();
            const FVector Center = Bounds.GetCenter();
            const double ImportedBowYaw = Size.X > Size.Y ? (Center.X > 0 ? 0.0 : 180.0)
                                                          : (Center.Y > 0 ? 90.0 : -90.0);
            Ferry->SetRelativeLocationAndRotation(FVector(-1960, 1532, -52), FRotator(0, 180.0 - ImportedBowYaw, 0));
            Ferry->RegisterComponent();
            WaitingFerry = Ferry;

            // Under the projecting eave over the actual aft, water-facing boarding door.
            const FVector LampPosition = Ferry->GetRelativeLocation() + FVector(451, -207, 302);
            auto* Lens = NewObject<UStaticMeshComponent>(this);
            Lens->CreationMethod = EComponentCreationMethod::UserConstructionScript;
            Lens->ComponentTags.Add(StageTag);
            Lens->SetupAttachment(GetRootComponent());
            Lens->SetStaticMesh(UnitBox);
            Lens->SetRelativeLocation(LampPosition);
            Lens->SetRelativeScale3D(FVector(.33, .07, .085));
            Lens->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Lens->SetCastShadow(false);
            auto* Glass = LoadObject<UMaterialInterface>(
                nullptr, TEXT("/Game/Coast/Materials/M_CoastFinish.M_CoastFinish"));
            BoardingGlass = UMaterialInstanceDynamic::Create(Glass ? Glass : PreviewMaterial.Get(), this);
            Lens->SetMaterial(0, BoardingGlass);
            Lens->RegisterComponent();
            BoardingLight->SetRelativeLocation(LampPosition + FVector(0, -9, -8));
            SetBoardingLamp(0);
        }
    }

    const TCHAR *PalmPackage = TEXT("/Game/Coast/Materials/Props/SM_CoastPalm");
    if (FPackageName::DoesPackageExist(PalmPackage))
    {
        UStaticMesh *PalmMesh =
            LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Coast/Materials/Props/SM_CoastPalm.SM_CoastPalm"));
        UMaterialInterface *PalmMaterial =
            LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Coast/Materials/M_CoastPalm.M_CoastPalm"));
        if (PalmMesh && PalmMaterial)
        {
            auto *Trees = NewObject<UInstancedStaticMeshComponent>(this);
            Trees->CreationMethod = EComponentCreationMethod::UserConstructionScript;
            Trees->ComponentTags.Add(StageTag);
            Trees->SetupAttachment(GetRootComponent());
            Trees->SetMobility(EComponentMobility::Static);
            Trees->SetStaticMesh(PalmMesh);
            for (int32 Slot = 0; Slot < PalmMesh->GetStaticMaterials().Num(); ++Slot)
                Trees->SetMaterial(Slot, PalmMaterial);
            Trees->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Trees->SetCanEverAffectNavigation(false);
            Trees->AddInstance(FTransform(FRotator(0, 17, 0), FVector(-541, 214, 25), FVector(.89)));
            Trees->AddInstance(FTransform(FRotator(0, 133, 0), FVector(395, 478, 25), FVector(1.05)));
            Trees->RegisterComponent();
        }
    }
}

bool ACoastStage::HasWaitingFerry() const
{
    return WaitingFerry && WaitingFerry->IsRegistered() && BoardingGlass && FerryHorn;
}

FVector ACoastStage::FerryPosition() const
{
    return WaitingFerry->GetComponentLocation();
}

void ACoastStage::SetBoardingLamp(float Level)
{
    if (!BoardingGlass) return;
    const auto Warm = FLinearColor(FColor(255, 207, 142));
    BoardingGlass->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(FLinearColor(.16f,.18f,.17f), Warm, Level));
    BoardingGlass->SetScalarParameterValue(TEXT("Glow"), 3.2f * Level);
    BoardingLight->SetIntensity(520.f * Level);
}

UAudioComponent* ACoastStage::SoundFerryHorn()
{
    return UGameplayStatics::SpawnSoundAtLocation(this, FerryHorn, FerryPosition() + FVector(-305, 0, 320),
        FRotator::ZeroRotator, .68f, 1.f, 0.f, FerryAttenuation);
}
