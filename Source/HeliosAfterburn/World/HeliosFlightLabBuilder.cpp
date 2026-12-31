#include "World/HeliosFlightLabBuilder.h"
#include "Core/HeliosAeroAtmosphereSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

AHeliosFlightLabBuilder::AHeliosFlightLabBuilder()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AHeliosFlightLabBuilder::BeginPlay()
{
	Super::BeginPlay();
	if (bBuildOnBeginPlay)
	{
		BuildGreyboxLab();
	}
}

UStaticMeshComponent* AHeliosFlightLabBuilder::SpawnBox(const FName& Name, const FVector& LocationUE, const FVector& ScaleUnits, UStaticMesh* CubeMesh)
{
	if (!CubeMesh)
	{
		return nullptr;
	}

	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, Name);
	if (!Comp)
	{
		return nullptr;
	}

	Comp->SetStaticMesh(CubeMesh);
	Comp->SetCollisionProfileName(TEXT("BlockAll"));
	Comp->SetMobility(EComponentMobility::Static);
	Comp->SetupAttachment(RootComponent);
	Comp->SetRelativeLocation(LocationUE);
	Comp->SetRelativeScale3D(ScaleUnits);
	Comp->RegisterComponent();
	return Comp;
}

void AHeliosFlightLabBuilder::RegisterTestAtmosphereZones()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UHeliosAeroAtmosphereSubsystem* Aero = World->GetSubsystem<UHeliosAeroAtmosphereSubsystem>();
	if (!Aero)
	{
		return;
	}

	Aero->SetSeaLevelConditions(288.15f, 101325.0f, 0.45f, FVector(4.0, 1.5, 0.0));

	// Dry Band (100m - 500m AGL): Vapor cone MUST stay OFF even at Mach 1.0
	FHeliosAtmosphereZone DryBand;
	DryBand.ZoneId = TEXT("FlightLab_DryBand");
	DryBand.Bounds = FBox(FVector(25000.0, -60000.0, 10000.0), FVector(240000.0, 60000.0, 50000.0));
	DryBand.bOverrideHumidity = true;
	DryBand.HumidityOverride = 0.20f;
	DryBand.bOverrideTemperature = true;
	DryBand.TemperatureKOverride = 301.5f;
	Aero->RegisterAtmosphereZone(DryBand);

	// Humid Cloud Deck (900m - 1500m AGL): Vapor cone MUST trigger in 0.95 <= M <= 1.06
	FHeliosAtmosphereZone HumidDeck;
	HumidDeck.ZoneId = TEXT("FlightLab_HumidCloudDeck");
	HumidDeck.Bounds = FBox(FVector(25000.0, -60000.0, 90000.0), FVector(240000.0, 60000.0, 150000.0));
	HumidDeck.bOverrideHumidity = true;
	HumidDeck.HumidityOverride = 0.85f;
	HumidDeck.bOverrideTemperature = true;
	HumidDeck.TemperatureKOverride = 278.0f;
	HumidDeck.ExtraWindVelocityMS = FVector(0.0, 6.0, 0.0);
	Aero->RegisterAtmosphereZone(HumidDeck);
}

void AHeliosFlightLabBuilder::BuildGreyboxLab()
{
	UStaticMesh* CubeMesh = Cast<UStaticMesh>(StaticLoadObject(UStaticMesh::StaticClass(), nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	if (!CubeMesh)
	{
		return;
	}

	// NOTE: /Engine/BasicShapes/Cube is 100 cm (1 m) per unit scale.
	// --- Zone A: Launch Pad, Downwash Basins & Altitude Poles ---
	SpawnBox(TEXT("Ground_Base_Concrete"), FVector(100000.0, 0.0, -200.0), FVector(3000.0, 3000.0, 4.0), CubeMesh);
	SpawnBox(TEXT("Pad_Launch_Metal"), FVector(0.0, 0.0, 20.0), FVector(30.0, 30.0, 0.4), CubeMesh);
	SpawnBox(TEXT("Basin_Water_Test"), FVector(0.0, 4500.0, 10.0), FVector(40.0, 40.0, 0.2), CubeMesh);
	SpawnBox(TEXT("Terrain_Grass_Test"), FVector(0.0, -4500.0, 10.0), FVector(40.0, 40.0, 0.2), CubeMesh);

	const double PoleHeightsM[] = { 5.0, 10.0, 20.0, 50.0 };
	for (int32 i = 0; i < 4; ++i)
	{
		const double H = PoleHeightsM[i];
		SpawnBox(*FString::Printf(TEXT("AltPole_%dm"), static_cast<int32>(H)),
			FVector(2200.0, -1400.0 + i * 900.0, H * 50.0),
			FVector(0.6, 0.6, H),
			CubeMesh);
	}

	// --- Zone B: Urban Canyon Slalom (towers 60-220 m, gaps 14 m / 22 m / 35 m) ---
	const double CanyonGapsM[] = { 35.0, 22.0, 14.0, 22.0, 35.0 };
	const double TowerHeightsM[] = { 90.0, 150.0, 220.0, 175.0, 120.0 };
	for (int32 i = 0; i < 5; ++i)
	{
		const double XPosUE = 18000.0 + i * 7000.0;
		const double HalfGapUE = CanyonGapsM[i] * 50.0;
		const double HeightM = TowerHeightsM[i];
		const double TowerWidthM = 24.0;
		const double OffsetY = HalfGapUE + TowerWidthM * 50.0;

		SpawnBox(*FString::Printf(TEXT("Canyon_Left_%d"), i), FVector(XPosUE, -OffsetY, HeightM * 50.0), FVector(TowerWidthM, TowerWidthM, HeightM), CubeMesh);
		SpawnBox(*FString::Printf(TEXT("Canyon_Right_%d"), i), FVector(XPosUE, OffsetY, HeightM * 50.0), FVector(TowerWidthM, TowerWidthM, HeightM), CubeMesh);
	}

	// Elevated overpass obstacle to verify vertical & horizontal clearance maneuvers
	SpawnBox(TEXT("Canyon_Overpass"), FVector(32000.0, 0.0, 8000.0), FVector(8.0, 90.0, 4.0), CubeMesh);

	// Stepped elevation decks for landing/takeoff testing
	SpawnBox(TEXT("Elevation_Deck_Low"), FVector(8000.0, 7000.0, 1500.0), FVector(35.0, 35.0, 30.0), CubeMesh);
	SpawnBox(TEXT("Elevation_Deck_Mid"), FVector(12500.0, 7000.0, 3500.0), FVector(35.0, 35.0, 70.0), CubeMesh);

	// --- Zone C: 1.8 km Mach Corridor Markers & 2,000 m Altitude Spire ---
	for (int32 i = 0; i < 10; ++i)
	{
		const double XPosUE = 50000.0 + i * 20000.0;
		SpawnBox(*FString::Printf(TEXT("MachGate_L_%d"), i), FVector(XPosUE, -3000.0, 2000.0), FVector(2.0, 2.0, 40.0), CubeMesh);
		SpawnBox(*FString::Printf(TEXT("MachGate_R_%d"), i), FVector(XPosUE, 3000.0, 2000.0), FVector(2.0, 2.0, 40.0), CubeMesh);
	}
	SpawnBox(TEXT("Altitude_Spire_2000m"), FVector(240000.0, -12000.0, 100000.0), FVector(16.0, 16.0, 2000.0), CubeMesh);

	RegisterTestAtmosphereZones();
}
