#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HeliosSuitSystemsComponent.generated.h"

class UHeliosSuitDataAsset;

/**
 * Manages reactor baseline output, burst capacitor pool, convection-coupled
 * thermal loop, and Overdrive thermal lockout hysteresis.
 * Thread-safe via internal mutex for Chaos custom physics callbacks.
 */
UCLASS(ClassGroup = (Helios), meta = (BlueprintSpawnableComponent))
class HELIOSAFTERBURN_API UHeliosSuitSystemsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHeliosSuitSystemsComponent();

	void InitializeFromSuitData(const UHeliosSuitDataAsset* SuitData);

	void StepSystems(float PowerUnitsConsumedPerS, float AirDensityKgM3, float AirspeedMS, float AmbientTempK, float FixedDt);

	/** Attempts to spend burst energy (e.g., quick dodge). Returns false if insufficient. */
	UFUNCTION(BlueprintCallable, Category = "Helios|Systems")
	bool TryConsumeBurstEnergy(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Helios|Systems")
	void ResetSystems();

	UFUNCTION(BlueprintPure, Category = "Helios|Systems")
	float GetEnergyRatio() const;

	UFUNCTION(BlueprintPure, Category = "Helios|Systems")
	float GetHeatRatio() const;

	UFUNCTION(BlueprintPure, Category = "Helios|Systems")
	bool IsThermalWarning() const;

	UFUNCTION(BlueprintPure, Category = "Helios|Systems")
	bool IsThermalLockout() const;

	/** Returns 0..1 scaling factor available to thrusters based on capacitor reserve. */
	float GetAvailablePowerScale() const;

private:
	mutable FCriticalSection SysMutex;

	// Immutable parameter copies so physics callbacks never dereference UObject pointers
	float CapacitorMax = 100.0f;
	float ReactorRecharge = 28.0f;
	float HeatGainCoeff = 0.0062f;
	float CoolingBase = 0.12f;
	float CoolingAirspeed = 0.00055f;
	float LockoutDurationSec = 3.0f;

	UPROPERTY(VisibleAnywhere, Category = "Helios|Systems")
	float Capacitor = 100.0f;

	UPROPERTY(VisibleAnywhere, Category = "Helios|Systems")
	float HeatRatio = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "Helios|Systems")
	bool bThermalLockout = false;

	UPROPERTY(VisibleAnywhere, Category = "Helios|Systems")
	float LockoutTimerSec = 0.0f;
};
