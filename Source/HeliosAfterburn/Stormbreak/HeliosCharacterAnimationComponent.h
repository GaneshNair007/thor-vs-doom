#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Stormbreak/HeliosCombatTypes.h"
#include "HeliosCharacterAnimationComponent.generated.h"

/**
 * UE5 translation of AEGIS's motion32.js animation layering architecture:
 *  - Normalized action phase gates [Windup -> Active -> Release -> FollowThrough -> Recovery]
 *  - Smooth upper-body Layered Blend Per Bone weights (prevents mid-release pose snapping)
 *  - Additive recoil & spine torque reaction curves
 *  - Cloak/cape secondary motion driven by velocity & turn rate (Chaos Cloth fallback)
 *  - L_HeliosMotionLab preview stepping support
 */
UCLASS(ClassGroup = (Helios), meta = (BlueprintSpawnableComponent))
class HELIOSAFTERBURN_API UHeliosCharacterAnimationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHeliosCharacterAnimationComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Helios|Animation")
	void TriggerAction(const FHeliosAbilityDefinition& Def, bool bRightHand = true);

	UFUNCTION(BlueprintCallable, Category = "Helios|Animation")
	void ReleaseActiveAction();

	UFUNCTION(BlueprintCallable, Category = "Helios|Animation")
	void UpdateMotionState(const FVector& VelocityMS, float TurnRateDegS, bool bIsFlying, const FVector& AimTargetWorldUE);

	UFUNCTION(BlueprintCallable, Category = "Helios|Animation|MotionLab")
	void SetMotionLabPreview(bool bEnable, FName ActionName, float ManualNormalizedPhase);

	UFUNCTION(BlueprintPure, Category = "Helios|Animation")
	FHeliosMotionLayerSnapshot GetSnapshot() const { return Snapshot; }

	/** Pure phase evaluation helper used by automation continuity tests. */
	static EHeliosAbilityPhase ClassifyPhase(float NormalizedPhase, const FHeliosAbilityDefinition& Def);

private:
	FHeliosMotionLayerSnapshot Snapshot;
	FHeliosAbilityDefinition ActiveDef;
	float ActionElapsedSec = 0.0f;
	bool bActionPlaying = false;
	bool bUseRightHand = true;

	bool bPreviewMode = false;
	float PreviewPhase = 0.0f;

	FVector CachedVelocityMS = FVector::ZeroVector;
	float CachedTurnRateDegS = 0.0f;
};
