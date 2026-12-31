#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/HeliosTypes.h"
#include "HeliosThrusterArrayComponent.generated.h"

class UHeliosSuitDataAsset;

/**
 * Manages the 5 independent suit emitters (L/R Hand, L/R Foot, Dorsal Booster),
 * their individual integrity/damage state, asymmetric damage-induced torque (delta r x F),
 * deterministic misfire stutter below 60% integrity, and AssistLevel auto-trim compensation.
 */
UCLASS(ClassGroup = (Helios), meta = (BlueprintSpawnableComponent))
class HELIOSAFTERBURN_API UHeliosThrusterArrayComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHeliosThrusterArrayComponent();

	void InitializeFromSuitData(const UHeliosSuitDataAsset* SuitData);

	/**
	 * Allocates desired body-space force & stabilizer torque across the 5 emitters.
	 * Uses a baseline-subtracted torque model so a pristine suit flies straight even in
	 * Manual mode (no phantom pitch flip from foot offset), while damaged emitters produce
	 * physically proportional roll/yaw/pitch drift torque.
	 */
	void SolveAndAccumulate(
		EHeliosFlightMode Mode,
		EHeliosAssistLevel AssistLevel,
		const FQuat& BodyAttitude,
		const FVector& DesiredForceBodyN,
		const FVector& DesiredTorqueBodyNm,
		float AmbientTempC,
		float PowerScale,
		float FixedDt,
		FVector& OutNetForceBodyN,
		FVector& OutNetTorqueBodyNm,
		float& OutPowerUnitsPerS,
		float& OutDownwardThrustFactor);

	UFUNCTION(BlueprintCallable, Category = "Helios|Thrusters")
	void InjectEmitterDamage(EHeliosEmitterId EmitterId, float DamageAmount);

	UFUNCTION(BlueprintCallable, Category = "Helios|Thrusters")
	void RepairAllEmitters();

	UFUNCTION(BlueprintPure, Category = "Helios|Thrusters")
	float GetEmitterIntegrity(EHeliosEmitterId EmitterId) const;

	UFUNCTION(BlueprintPure, Category = "Helios|Thrusters")
	TArray<FHeliosEmitterState> GetEmitterStates() const;

	/** Returns the emitter closest to a local-body-space point (meters). */
	EHeliosEmitterId FindClosestEmitter(const FVector& LocalPointMeters) const;

private:
	int32 FindEmitterIndexLocked(EHeliosEmitterId EmitterId) const;

	mutable FCriticalSection EmitterMutex;

	// Immutable spec copies so physics thread never chases UObject pointers
	TArray<FHeliosEmitterSpec> CachedSpecs;

	UPROPERTY(VisibleAnywhere, Category = "Helios|Thrusters")
	TArray<FHeliosEmitterState> EmitterStates;

	double SimTimeSec = 0.0;
};
