#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/HeliosTypes.h"
#include "HeliosAeroAtmosphereSubsystem.generated.h"

USTRUCT(BlueprintType)
struct FHeliosAtmosphereZone
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere")
	FName ZoneId = NAME_None;

	/** World-space bounds (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere")
	FBox Bounds = FBox(ForceInit);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere")
	bool bOverrideHumidity = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HumidityOverride = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere")
	bool bOverrideTemperature = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere")
	float TemperatureKOverride = 288.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere")
	FVector ExtraWindVelocityMS = FVector::ZeroVector;
};

/**
 * Pure value snapshot of atmospheric parameters & active zones.
 * Safe to copy on the Game Thread and read lock-free inside Chaos physics callbacks
 * without touching UObject or UWorld pointers.
 */
struct HELIOSAFTERBURN_API FHeliosAtmosphereModelSnapshot
{
	double SeaLevelZUE = 0.0;
	float SeaLevelTempK = 288.15f;
	float SeaLevelPressurePa = 101325.0f;
	float SeaLevelHumidity = 0.55f;
	FVector BaseWindMS = FVector::ZeroVector;
	TArray<FHeliosAtmosphereZone> Zones;

	FHeliosAtmosphereSample Evaluate(const FVector& WorldLocationUE) const;
};

/**
 * World-level ISA atmospheric model providing altitude-dependent temperature, pressure,
 * air density, speed of sound, humidity, and regional wind/weather zone overrides
 * (e.g., Stage 1 Dry Band vs. Humid Cloud Deck for vapor cone gating tests).
 */
UCLASS()
class HELIOSAFTERBURN_API UHeliosAeroAtmosphereSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Helios|Atmosphere")
	FHeliosAtmosphereSample SampleAtmosphere(const FVector& WorldLocationUE) const;

	/** Copies a thread-safe value snapshot for fixed-step physics callbacks. */
	FHeliosAtmosphereModelSnapshot CaptureSnapshot() const;

	UFUNCTION(BlueprintCallable, Category = "Helios|Atmosphere")
	void SetSeaLevelConditions(float InTempK, float InPressurePa, float InBaseHumidity, const FVector& InBaseWindMS);

	UFUNCTION(BlueprintCallable, Category = "Helios|Atmosphere")
	void RegisterAtmosphereZone(const FHeliosAtmosphereZone& Zone);

	UFUNCTION(BlueprintCallable, Category = "Helios|Atmosphere")
	void RemoveAtmosphereZone(FName ZoneId);

	UFUNCTION(BlueprintCallable, Category = "Helios|Atmosphere")
	void ClearAtmosphereZones();

	/** Altitude offset in UE cm corresponding to mean sea level (Z = 0 by default). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|Atmosphere")
	double SeaLevelZUE = 0.0;

private:
	mutable FCriticalSection DataMutex;
	float SeaLevelTempK = 288.15f;      // 15 C
	float SeaLevelPressurePa = 101325.0f;
	float SeaLevelHumidity = 0.55f;
	FVector BaseWindMS = FVector::ZeroVector;
	TArray<FHeliosAtmosphereZone> Zones;
};
