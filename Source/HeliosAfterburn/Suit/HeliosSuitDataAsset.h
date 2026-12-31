#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/HeliosTypes.h"
#include "HeliosSuitDataAsset.generated.h"

/**
 * Data-driven physical & handling profile for an armoured suit configuration.
 * All units are SI (kg, m, s, N, N*m, Pa) unless explicitly noted.
 */
UCLASS(BlueprintType)
class HELIOSAFTERBURN_API UHeliosSuitDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UHeliosSuitDataAsset();

	// --- Mass & Aerodynamics ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mass & Aero", meta = (ClampMin = "50.0"))
	float SuitMassKg = 210.0f;

	/** Effective Cd * Area in upright Precision hover posture (m^2). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mass & Aero")
	float CdA_Precision = 0.92f;

	/** Effective Cd * Area in streamlined Cruise posture (m^2). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mass & Aero")
	float CdA_Cruise = 0.28f;

	/** Effective Cd * Area in Overdrive spear posture (m^2). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mass & Aero")
	float CdA_Overdrive = 0.22f;

	// --- Speed Targets & Mode Hysteresis ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flight Modes")
	float PrecisionMaxSpeedMS = 38.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flight Modes")
	float CruiseTargetAccelN = 16500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flight Modes")
	float OverdriveMaxThrustN = 26000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flight Modes")
	float CruiseEntryHoldSec = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flight Modes")
	float CruiseExitSpeedMS = 28.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flight Modes")
	float OverdriveMinEnergyRatio = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flight Modes")
	float OverdriveExitEnergyRatio = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flight Modes")
	float OverdriveMaxEntryHeatRatio = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flight Modes")
	float QuickDodgeImpulseNS = 4200.0f;

	// --- Quaternion Attitude PID Gains (N*m per rad, rad*s, rad/s) ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PID Gains")
	float Kp_Precision = 1450.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PID Gains")
	float Kd_Precision = 320.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PID Gains")
	float Kp_Cruise = 1150.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PID Gains")
	float Kd_Cruise = 260.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PID Gains")
	float Kp_Overdrive = 820.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PID Gains")
	float Kd_Overdrive = 220.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PID Gains")
	float Ki_Attitude = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PID Gains")
	float HoverVerticalKp = 4200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PID Gains")
	float HoverVerticalKd = 1450.0f;

	// --- Thermal & Capacitor Economy ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Systems")
	float CapacitorMaxUnits = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Systems")
	float ReactorRechargeUnitsPerS = 28.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Systems")
	float HeatGainPerUnitPower = 0.0085f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Systems")
	float ConvectiveCoolingBase = 0.21f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Systems")
	float ConvectiveCoolingAirspeedFactor = 0.00020f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Systems")
	float ThermalLockoutDurationSec = 3.0f;

	// --- Camera ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float FOV_Precision = 75.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float FOV_Cruise = 92.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float FOV_Overdrive = 112.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float RollBlend_Precision = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float RollBlend_Cruise = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float RollBlend_Overdrive = 0.75f;

	// --- Thruster Array Specs ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Emitters")
	TArray<FHeliosEmitterSpec> EmitterSpecs;
};
