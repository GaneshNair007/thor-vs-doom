#pragma once

#include "CoreMinimal.h"
#include "HeliosTypes.generated.h"

UENUM(BlueprintType)
enum class EHeliosFlightMode : uint8
{
	Grounded    UMETA(DisplayName = "Grounded"),
	Precision   UMETA(DisplayName = "Precision"),
	Cruise      UMETA(DisplayName = "Cruise"),
	Overdrive   UMETA(DisplayName = "Overdrive"),
	CrashSlide  UMETA(DisplayName = "Crash Slide")
};

UENUM(BlueprintType)
enum class EHeliosEmitterId : uint8
{
	LHand          UMETA(DisplayName = "Left Hand"),
	RHand          UMETA(DisplayName = "Right Hand"),
	LFoot          UMETA(DisplayName = "Left Foot"),
	RFoot          UMETA(DisplayName = "Right Foot"),
	DorsalBooster  UMETA(DisplayName = "Dorsal Booster"),
	MAX            UMETA(Hidden)
};

UENUM(BlueprintType)
enum class EHeliosAssistLevel : uint8
{
	Full   UMETA(DisplayName = "Full Assist"),
	Sport  UMETA(DisplayName = "Sport"),
	Manual UMETA(DisplayName = "Manual")
};

UENUM(BlueprintType)
enum class EHeliosSurfaceKind : uint8
{
	None     UMETA(DisplayName = "None"),
	Concrete UMETA(DisplayName = "Concrete"),
	Grass    UMETA(DisplayName = "Grass"),
	Water    UMETA(DisplayName = "Water"),
	Metal    UMETA(DisplayName = "Metal")
};

USTRUCT(BlueprintType)
struct FHeliosEmitterSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Emitter")
	EHeliosEmitterId Id = EHeliosEmitterId::LFoot;

	/** Offset from suit Center of Mass in local body space (meters: +X forward, +Y right, +Z up). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Emitter")
	FVector LocalOffsetMeters = FVector::ZeroVector;

	/** Default thrust direction in local body space (normalized). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Emitter")
	FVector NominalThrustDirBody = FVector::UpVector;

	/** Maximum thrust force in Newtons at 100% integrity. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Emitter", meta = (ClampMin = "10.0"))
	float MaxThrustN = 2200.0f;

	/** Power draw in normalized reactor units per kN of thrust. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Emitter", meta = (ClampMin = "0.0"))
	float PowerUnitsPerKN = 4.0f;

	/** Heat weight applied to nozzle collar temperature per unit throttle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Emitter", meta = (ClampMin = "0.0"))
	float NozzleHeatRateCPerS = 140.0f;
};

USTRUCT(BlueprintType)
struct FHeliosEmitterState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Emitter")
	EHeliosEmitterId Id = EHeliosEmitterId::LFoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Emitter")
	FVector LocalOffsetMeters = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Emitter")
	FVector CommandedForceBodyN = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Emitter")
	float Throttle = 0.0f;

	/** 0 = completely failed, 1 = pristine. Below 0.6 induces asymmetric drift & sputter. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Emitter")
	float Integrity = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Emitter")
	float NozzleTempC = 25.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Emitter")
	bool bMisfiring = false;
};

USTRUCT(BlueprintType)
struct FHeliosAtmosphereSample
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atmosphere")
	float TemperatureK = 288.15f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atmosphere")
	float AirDensityKgM3 = 1.225f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atmosphere")
	float PressurePa = 101325.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atmosphere")
	float RelativeHumidity = 0.55f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atmosphere")
	float SpeedOfSoundMS = 340.29f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atmosphere")
	FVector WindVelocityMS = FVector::ZeroVector;
};

USTRUCT(BlueprintType)
struct FHeliosFlightInputState
{
	GENERATED_BODY()

	/** X = forward/pitch (-1..1), Y = right/bank (-1..1). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	FVector2D MovePlanar = FVector2D::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	float AscendThrottle = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	float DescendBrake = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	float RollTrim = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	bool bCruiseRequested = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	bool bOverdriveHeld = false;

	/** World-space aim/camera facing basis used for camera-relative steering. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	FQuat ControlRotation = FQuat::Identity;

	/** One-shot directional dodge impulse vector in world space (consumed by physics step). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	FVector PendingDodgeDirWorld = FVector::ZeroVector;
};

USTRUCT(BlueprintType)
struct FHeliosCollisionProbeResult
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Collision")
	bool bForwardHit = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Collision")
	float ForwardHitDistanceM = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Collision")
	FVector ForwardHitNormal = FVector::UpVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Collision")
	FVector AvoidanceBiasWorld = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Collision")
	bool bGroundHit = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Collision")
	float AltitudeAGLMeters = 500.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Collision")
	FVector GroundLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Collision")
	FVector GroundNormal = FVector::UpVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Collision")
	EHeliosSurfaceKind GroundSurface = EHeliosSurfaceKind::None;
};

USTRUCT(BlueprintType)
struct FHeliosFlightTelemetry
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	EHeliosFlightMode Mode = EHeliosFlightMode::Grounded;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	EHeliosAssistLevel Assist = EHeliosAssistLevel::Full;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	FQuat Attitude = FQuat::Identity;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	FVector WorldPositionUE = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	FVector LinearVelocityMS = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	FVector AngularVelocityRadS = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	FVector NetTorqueBodyNm = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	float SpeedMS = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	float MachNumber = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	float DynamicPressurePa = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	float AltitudeAGLMeters = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	float AngleOfAttackDeg = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	float EnergyRatio = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	float HeatRatio = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	float NozzlePressureRatio = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	float DownwardThrustFactor = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	EHeliosSurfaceKind GroundSurface = EHeliosSurfaceKind::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	bool bVaporConeActive = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	bool bShockDiamondsActive = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	bool bThermalWarning = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	bool bThermalLockout = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	int32 PhysicsSubstepCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	FHeliosAtmosphereSample Atmosphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	TArray<FHeliosEmitterState> Emitters;
};
