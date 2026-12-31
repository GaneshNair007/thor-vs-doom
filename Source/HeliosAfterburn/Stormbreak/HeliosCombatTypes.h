#pragma once

#include "CoreMinimal.h"
#include "HeliosCombatTypes.generated.h"

UENUM(BlueprintType)
enum class EHeliosHeroId : uint8
{
	IronHelios UMETA(DisplayName = "HELIOS / Iron Armour"),
	Doom       UMETA(DisplayName = "Doctor Doom"),
	Thor       UMETA(DisplayName = "Thor")
};

UENUM(BlueprintType)
enum class EHeliosDamageKind : uint8
{
	Kinetic   UMETA(DisplayName = "Kinetic / Melee"),
	Energy    UMETA(DisplayName = "Energy / Repulsor / Beam"),
	Arcane    UMETA(DisplayName = "Arcane / Latverian"),
	Lightning UMETA(DisplayName = "Lightning / Storm")
};

UENUM(BlueprintType)
enum class EHeliosAbilityPhase : uint8
{
	Idle,
	Windup,
	Active,
	Release,
	FollowThrough,
	Recovery
};

UENUM(BlueprintType)
enum class EHeliosMjolnirState : uint8
{
	InHand,
	Charging,
	FlyingOut,
	Embedded,
	Returning
};

UENUM(BlueprintType)
enum class EHeliosDoombotOrder : uint8
{
	Defend,
	Attack,
	Suppress,
	Retrieve,
	Assemble
};

UENUM(BlueprintType)
enum class EHeliosBossAIState : uint8
{
	Idle,
	Observe,
	Pursue,
	CloseAttack,
	RangedAttack,
	LightningTelegraph,
	LightningExecution,
	HammerThrow,
	HammerReturn,
	DefensiveResponse,
	AerialPursuit,
	Stagger,
	PhaseTransition,
	Ultimate,
	Defeated
};

UENUM(BlueprintType)
enum class EHeliosMissionStage : uint8
{
	Stage1_TheFall,
	Stage2_StormWarning,
	Stage3_SentinelProtocol,
	Stage4_TheLastCannon,
	Stage5_GodOfThunder,
	Stage6_FinalConfrontation,
	Victory,
	Defeat
};

USTRUCT(BlueprintType)
struct FHeliosAbilityDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName AbilityId = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) EHeliosDamageKind DamageKind = EHeliosDamageKind::Energy;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float EnergyCost = 10.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float CooldownSec = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float BaseDamage = 25.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float RangeMeters = 80.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float TotalDurationSec = 0.65f;

	// Normalized phase gates [0..1] inspired by AEGIS motion32.js
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float WindupEnd = 0.22f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float ActiveEnd = 0.45f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float ReleaseEnd = 0.62f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float FollowThroughEnd = 0.82f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float EnterBlendSec = 0.12f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float ReleaseBlendSec = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName MontageName = NAME_None;
};

USTRUCT(BlueprintType)
struct FHeliosMotionLayerSnapshot
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FName ActiveAction = NAME_None;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) EHeliosAbilityPhase PhaseEnum = EHeliosAbilityPhase::Idle;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) float NormalizedPhase = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) float UpperBodyBlendWeight = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) float AdditiveRecoil = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) float SpinePitchDeg = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) float SpineRollDeg = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) float CapeFlutterAngleDeg = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FVector AimTargetWorldUE = FVector::ZeroVector;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) bool bRightHandIKActive = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) bool bLeftHandIKActive = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) bool bIsFlying = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) float GroundSpeedRatio = 0.0f;
};

USTRUCT(BlueprintType)
struct FHeliosDoombotState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) int32 SlotIndex = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) bool bAlive = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) float Health = 100.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FVector LocationUE = FVector::ZeroVector;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) FVector TargetLocationUE = FVector::ZeroVector;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) float FireCooldownSec = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) EHeliosDoombotOrder CurrentOrder = EHeliosDoombotOrder::Defend;
};
