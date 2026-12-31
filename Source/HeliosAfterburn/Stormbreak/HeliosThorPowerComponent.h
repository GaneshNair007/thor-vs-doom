#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Stormbreak/HeliosCombatTypes.h"
#include "HeliosThorPowerComponent.generated.h"

class UHeliosCombatComponent;
class UHeliosCharacterAnimationComponent;
class UHeliosAbilityDataAsset;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnHeliosThorAbilityEvent, FName, AbilityId, FVector, OriginWorld, FVector, TargetWorld);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHeliosMjolnirStateChanged, EHeliosMjolnirState, NewState);

/**
 * Implements all 8 Thor abilities cleanly decoupled from VFX:
 * Mjolnir Throw & Return path to hand socket, Telegraphed Sky Lightning Strike,
 * Chain Lightning, Storm Field, Thunderclap, Mjolnir Guard, Lightning Dash, God of Thunder Ultimate.
 */
UCLASS(ClassGroup = (Helios), meta = (BlueprintSpawnableComponent))
class HELIOSAFTERBURN_API UHeliosThorPowerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHeliosThorPowerComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void InitializeDependencies(
		UHeliosCombatComponent* InCombat,
		UHeliosCharacterAnimationComponent* InAnim,
		UHeliosAbilityDataAsset* InAbilities);

	UFUNCTION(BlueprintCallable, Category = "Helios|Thor")
	bool ThrowMjolnir(const FVector& HandOriginWorld, const FVector& DirectionWorld);

	UFUNCTION(BlueprintCallable, Category = "Helios|Thor")
	void RecallMjolnir();

	UFUNCTION(BlueprintCallable, Category = "Helios|Thor")
	bool CastLightningStrike(const FVector& TargetGroundWorld, float TelegraphSec = 0.85f);

	UFUNCTION(BlueprintCallable, Category = "Helios|Thor")
	bool CastChainLightning(const TArray<AActor*>& CandidateTargets);

	UFUNCTION(BlueprintCallable, Category = "Helios|Thor")
	bool ActivateStormField(float DurationSec = 6.0f);

	UFUNCTION(BlueprintCallable, Category = "Helios|Thor")
	bool ExecuteThunderclap(float RadiusMeters = 28.0f);

	UFUNCTION(BlueprintCallable, Category = "Helios|Thor")
	bool SetMjolnirGuard(bool bActive);

	UFUNCTION(BlueprintCallable, Category = "Helios|Thor")
	bool ExecuteLightningDash(const FVector& DirectionWorld);

	UFUNCTION(BlueprintCallable, Category = "Helios|Thor")
	bool ActivateGodOfThunderUltimate(const FVector& TargetLocationWorld);

	UFUNCTION(BlueprintPure, Category = "Helios|Thor")
	EHeliosMjolnirState GetMjolnirState() const { return MjolnirState; }

	UFUNCTION(BlueprintPure, Category = "Helios|Thor")
	FVector GetMjolnirLocationWorld() const { return MjolnirLocationUE; }

	UFUNCTION(BlueprintPure, Category = "Helios|Thor")
	float GetCooldownRemaining(FName AbilityId) const;

	UPROPERTY(BlueprintAssignable, Category = "Helios|Thor")
	FOnHeliosThorAbilityEvent OnAbilityExecuted;

	UPROPERTY(BlueprintAssignable, Category = "Helios|Thor")
	FOnHeliosMjolnirStateChanged OnMjolnirStateChanged;

private:
	bool CanUse(FName AbilityId, FHeliosAbilityDefinition& OutDef) const;
	void StartCooldown(const FHeliosAbilityDefinition& Def);
	void SetMjolnirState(EHeliosMjolnirState NewState);

	UPROPERTY(Transient) UHeliosCombatComponent* Combat = nullptr;
	UPROPERTY(Transient) UHeliosCharacterAnimationComponent* Anim = nullptr;
	UPROPERTY(Transient) UHeliosAbilityDataAsset* AbilityData = nullptr;

	TMap<FName, float> Cooldowns;
	EHeliosMjolnirState MjolnirState = EHeliosMjolnirState::InHand;
	FVector MjolnirLocationUE = FVector::ZeroVector;
	FVector MjolnirDirWorld = FVector::ForwardVector;
	float MjolnirTravelM = 0.0f;
	float StormFieldRemainingSec = 0.0f;
};
