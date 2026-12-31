#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Stormbreak/HeliosCombatTypes.h"
#include "HeliosCombatComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHeliosHealthChanged, float, NewHealth, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHeliosDefeated, AActor*, Combatant);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHeliosStaggered, float, DurationSec);

/**
 * Manages health, armour mitigation, combat energy, hitstop/stagger, knockdown,
 * and damage-kind resistance (supports Doom shield absorption & boss adaptation).
 */
UCLASS(ClassGroup = (Helios), meta = (BlueprintSpawnableComponent))
class HELIOSAFTERBURN_API UHeliosCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHeliosCombatComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Helios|Combat")
	float ApplyDamage(float RawAmount, EHeliosDamageKind Kind, const FVector& KnockbackDirWorld, bool bCanStagger = false);

	UFUNCTION(BlueprintCallable, Category = "Helios|Combat")
	bool TrySpendEnergy(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Helios|Combat")
	void ResetVitals();

	UFUNCTION(BlueprintCallable, Category = "Helios|Combat")
	void SetShieldActive(bool bActive, float InAbsorption = 0.75f);

	UFUNCTION(BlueprintPure, Category = "Helios|Combat")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Helios|Combat")
	float GetHealthRatio() const { return MaxHealth > 0.0f ? Health / MaxHealth : 0.0f; }

	UFUNCTION(BlueprintPure, Category = "Helios|Combat")
	float GetEnergyRatio() const { return MaxEnergy > 0.0f ? Energy / MaxEnergy : 0.0f; }

	UFUNCTION(BlueprintPure, Category = "Helios|Combat")
	bool IsStaggered() const { return StaggerTimerSec > 0.0f; }

	UFUNCTION(BlueprintPure, Category = "Helios|Combat")
	bool IsDefeated() const { return Health <= 0.0f; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|Combat")
	float MaxHealth = 1000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|Combat")
	float ArmourMitigation = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|Combat")
	float MaxEnergy = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|Combat")
	float EnergyRegenPerSec = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|Combat")
	float ShieldIntegrity = 100.0f;

	UPROPERTY(BlueprintAssignable, Category = "Helios|Combat")
	FOnHeliosHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Helios|Combat")
	FOnHeliosDefeated OnDefeated;

	UPROPERTY(BlueprintAssignable, Category = "Helios|Combat")
	FOnHeliosStaggered OnStaggered;

private:
	float Health = 1000.0f;
	float Energy = 100.0f;
	float StaggerTimerSec = 0.0f;
	bool bShieldActive = false;
	float ShieldAbsorption = 0.75f;
};
