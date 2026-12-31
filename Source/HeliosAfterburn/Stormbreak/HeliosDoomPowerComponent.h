#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Stormbreak/HeliosCombatTypes.h"
#include "HeliosDoomPowerComponent.generated.h"

class UHeliosCombatComponent;
class UHeliosCharacterAnimationComponent;
class UHeliosDoombotSquadComponent;
class UHeliosAbilityDataAsset;
class UPrimitiveComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnHeliosDoomAbilityEvent, FName, AbilityId, FVector, OriginWorld, FVector, TargetWorld);

/**
 * Implements all 8 Doctor Doom abilities cleanly decoupled from VFX:
 * Energy Pulse/Beam, Force Barrier, Telekinesis (physics mass-limited lift/throw),
 * Arcane Sigils, Doom Blink teleport, Levitation Flight, Doombot Command, Ultimate.
 */
UCLASS(ClassGroup = (Helios), meta = (BlueprintSpawnableComponent))
class HELIOSAFTERBURN_API UHeliosDoomPowerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHeliosDoomPowerComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void InitializeDependencies(
		UHeliosCombatComponent* InCombat,
		UHeliosCharacterAnimationComponent* InAnim,
		UHeliosDoombotSquadComponent* InSquad,
		UHeliosAbilityDataAsset* InAbilities);

	UFUNCTION(BlueprintCallable, Category = "Helios|Doom")
	bool FireEnergyPulse(const FVector& OriginWorld, const FVector& TargetWorld, bool bChargedBeam = false);

	UFUNCTION(BlueprintCallable, Category = "Helios|Doom")
	bool SetForceBarrier(bool bActive);

	UFUNCTION(BlueprintCallable, Category = "Helios|Doom")
	bool TryTelekineticGrab(UPrimitiveComponent* TargetPrimitive);

	UFUNCTION(BlueprintCallable, Category = "Helios|Doom")
	bool ThrowHeldObject(const FVector& DirectionWorld, float LaunchSpeedMS = 65.0f);

	UFUNCTION(BlueprintCallable, Category = "Helios|Doom")
	bool CastArcaneSigil(const FVector& TargetLocationWorld);

	UFUNCTION(BlueprintCallable, Category = "Helios|Doom")
	bool ExecuteDoomBlink(const FVector& DesiredLocationWorld);

	UFUNCTION(BlueprintCallable, Category = "Helios|Doom")
	bool CommandDoombots(EHeliosDoombotOrder Order, const FVector& FocusPointWorld);

	UFUNCTION(BlueprintCallable, Category = "Helios|Doom")
	bool ActivateLatverianUltimate(const FVector& TargetLocationWorld);

	UFUNCTION(BlueprintPure, Category = "Helios|Doom")
	bool IsHoldingObject() const { return HeldPrimitive.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "Helios|Doom")
	float GetCooldownRemaining(FName AbilityId) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|Doom")
	float MaxTelekinesisMassKg = 4500.0f;

	UPROPERTY(BlueprintAssignable, Category = "Helios|Doom")
	FOnHeliosDoomAbilityEvent OnAbilityExecuted;

private:
	bool CanUse(FName AbilityId, FHeliosAbilityDefinition& OutDef) const;
	void StartCooldown(const FHeliosAbilityDefinition& Def);

	UPROPERTY(Transient) UHeliosCombatComponent* Combat = nullptr;
	UPROPERTY(Transient) UHeliosCharacterAnimationComponent* Anim = nullptr;
	UPROPERTY(Transient) UHeliosDoombotSquadComponent* Squad = nullptr;
	UPROPERTY(Transient) UHeliosAbilityDataAsset* AbilityData = nullptr;
	UPROPERTY(Transient) TWeakObjectPtr<UPrimitiveComponent> HeldPrimitive;

	TMap<FName, float> Cooldowns;
	FVector HeldOffsetLocal = FVector(450.0, 0.0, 120.0);
};
