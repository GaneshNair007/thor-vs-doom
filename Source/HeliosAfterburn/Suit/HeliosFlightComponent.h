#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/HeliosTypes.h"
#include "Core/HeliosAeroAtmosphereSubsystem.h"
#include "HeliosFlightComponent.generated.h"

class UHeliosSuitDataAsset;
class UHeliosThrusterArrayComponent;
class UHeliosSuitSystemsComponent;
class UHeliosCollisionAssistComponent;
class UPrimitiveComponent;
struct FBodyInstance;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHeliosModeChanged, EHeliosFlightMode, NewMode);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHeliosSonicBoom, float, MachNumber);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHeliosImpact, float, NormalSpeedMS, bool, bEnteredCrashSlide);

/** Immutable copy of SuitData parameters used inside fixed-step physics (no UObject reads). */
struct FHeliosFlightParamsSnapshot
{
	float SuitMassKg = 210.0f;
	float CdA_Precision = 0.92f;
	float CdA_Cruise = 0.28f;
	float CdA_Overdrive = 0.22f;
	float PrecisionMaxSpeedMS = 38.0f;
	float CruiseTargetAccelN = 16500.0f;
	float OverdriveMaxThrustN = 26000.0f;
	float CruiseEntryHoldSec = 0.35f;
	float CruiseExitSpeedMS = 28.0f;
	float OverdriveMinEnergyRatio = 0.25f;
	float OverdriveExitEnergyRatio = 0.05f;
	float OverdriveMaxEntryHeatRatio = 0.85f;
	float QuickDodgeImpulseNS = 4200.0f;
	float Kp_Precision = 1450.0f;
	float Kd_Precision = 320.0f;
	float Kp_Cruise = 1150.0f;
	float Kd_Cruise = 260.0f;
	float Kp_Overdrive = 820.0f;
	float Kd_Overdrive = 220.0f;
	float Ki_Attitude = 45.0f;
	float HoverVerticalKp = 4200.0f;
	float HoverVerticalKd = 1450.0f;
};

/**
 * Core 6-DOF quaternion flight controller executing deterministically inside Chaos
 * substepping via FCalculateCustomPhysics. Uses SI units internally and converts to
 * UE cm / kg / s strictly at the FBodyInstance boundary.
 *
 * Thread safety: OnCustomPhysics reads only mutex-guarded value snapshots (no UObject
 * or UWorld queries on the physics step).
 */
UCLASS(ClassGroup = (Helios), meta = (BlueprintSpawnableComponent))
class HELIOSAFTERBURN_API UHeliosFlightComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHeliosFlightComponent();

	void BindSimulationDependencies(
		UPrimitiveComponent* InBodyPrimitive,
		const UHeliosSuitDataAsset* InSuitData,
		UHeliosThrusterArrayComponent* InThrusters,
		UHeliosSuitSystemsComponent* InSystems,
		UHeliosCollisionAssistComponent* InCollisionAssist);

	void SetFlightInput(const FHeliosFlightInputState& InInput);
	void QueueQuickDodge(const FVector& WorldDirection);

	UFUNCTION(BlueprintCallable, Category = "Helios|Flight")
	void CycleAssistLevel();

	UFUNCTION(BlueprintCallable, Category = "Helios|Flight")
	void SetAssistLevel(EHeliosAssistLevel NewLevel);

	UFUNCTION(BlueprintCallable, Category = "Helios|Flight")
	void NotifyTeleported(EHeliosFlightMode ResetMode = EHeliosFlightMode::Precision);

	/** Called by the owning Pawn's hit callback to classify glance-off vs. CrashSlide impacts. */
	void HandlePhysicsHit(const FVector& HitNormalWorld, float NormalSpeedMS, const FVector& ImpactPointWorld);

	/** Refreshes thread-safe snapshots on Game Thread and queues custom physics for this frame. */
	void QueueCustomPhysicsStep(float GameDeltaTime);

	UFUNCTION(BlueprintPure, Category = "Helios|Flight")
	FHeliosFlightTelemetry GetLatestTelemetry() const;

	UFUNCTION(BlueprintPure, Category = "Helios|Flight")
	EHeliosFlightMode GetFlightMode() const;

	/** Exposed pure shortest-arc quaternion error helper for automation testing. */
	static FVector ComputeAttitudeErrorVector(const FQuat& Current, const FQuat& Target);

	UPROPERTY(BlueprintAssignable, Category = "Helios|Flight")
	FOnHeliosModeChanged OnModeChanged;

	UPROPERTY(BlueprintAssignable, Category = "Helios|Flight")
	FOnHeliosSonicBoom OnSonicBoomTriggered;

	UPROPERTY(BlueprintAssignable, Category = "Helios|Flight")
	FOnHeliosImpact OnSuitImpact;

private:
	void OnCustomPhysics(float FixedDt, FBodyInstance* BodyInst);

	void UpdateFlightModeStateMachine(float FixedDt, float SpeedMS, const FHeliosFlightInputState& Input, const FHeliosCollisionProbeResult& Probe);
	FQuat ComputeTargetAttitude(const FQuat& CurrentQ, const FHeliosFlightInputState& Input, EHeliosAssistLevel Assist, float FixedDt);
	FVector ComputeDesiredForceBody(const FQuat& CurrentQ, double CurrentAltM, const FVector& VelMS, const FHeliosFlightInputState& Input, EHeliosAssistLevel Assist, const FHeliosCollisionProbeResult& Probe);
	FVector EvaluateAttitudePID(const FVector& ErrorWorldRad, const FVector& AngVelWorldRadS, EHeliosAssistLevel Assist, float FixedDt);
	float ComputePostureCdA() const;

	mutable FCriticalSection SimMutex;

	UPROPERTY(Transient)
	UPrimitiveComponent* BodyPrimitive = nullptr;

	UPROPERTY(Transient)
	UHeliosThrusterArrayComponent* ThrusterArray = nullptr;

	UPROPERTY(Transient)
	UHeliosSuitSystemsComponent* SystemsComp = nullptr;

	UPROPERTY(Transient)
	UHeliosCollisionAssistComponent* CollisionAssist = nullptr;

	UPROPERTY(Transient)
	UHeliosAeroAtmosphereSubsystem* AeroSubsystem = nullptr;

	FCalculateCustomPhysics CustomPhysicsDelegate;

	// Mutex-guarded value snapshots shared between Game Thread and Physics Step
	FHeliosFlightParamsSnapshot ParamsSnapshot;
	FHeliosAtmosphereModelSnapshot AtmoSnapshot;
	FHeliosCollisionProbeResult ProbeSnapshot;
	FHeliosFlightInputState InputState;
	FHeliosFlightTelemetry LatestTelemetry;

	EHeliosFlightMode CurrentMode = EHeliosFlightMode::Precision;
	EHeliosAssistLevel AssistLevel = EHeliosAssistLevel::Full;

	FVector AttitudeIntegralErr = FVector::ZeroVector;
	double HoverTargetAltitudeZ_M = 20.0;
	bool bHasHoverTarget = false;
	float ManualRollAngleAccumRad = 0.0f;

	float CruiseHoldTimerSec = 0.0f;
	float CrashSlideTimerSec = 0.0f;
	float ImpactDamageCooldownSec = 0.0f;
	bool bSonicBoomArmed = true;
	int32 FrameSubstepCounter = 0;

	// Deferred events marshalled back to Game Thread on next QueueCustomPhysicsStep
	bool bPendingSonicBoom = false;
	float PendingSonicBoomMach = 1.0f;
	EHeliosFlightMode LastBroadcastMode = EHeliosFlightMode::Precision;
};
