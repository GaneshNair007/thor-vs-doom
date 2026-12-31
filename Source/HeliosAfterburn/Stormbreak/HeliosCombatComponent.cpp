#include "Stormbreak/HeliosCombatComponent.h"

UHeliosCombatComponent::UHeliosCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	Health = MaxHealth;
	Energy = MaxEnergy;
}

void UHeliosCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	Energy = FMath::Clamp(Energy + EnergyRegenPerSec * DeltaTime, 0.0f, MaxEnergy);
	if (!bShieldActive)
	{
		ShieldIntegrity = FMath::Clamp(ShieldIntegrity + 12.0f * DeltaTime, 0.0f, 100.0f);
	}
	if (StaggerTimerSec > 0.0f)
	{
		StaggerTimerSec = FMath::Max(0.0f, StaggerTimerSec - DeltaTime);
	}
}

void UHeliosCombatComponent::SetShieldActive(bool bActive, float InAbsorption)
{
	bShieldActive = bActive && ShieldIntegrity > 1.0f;
	ShieldAbsorption = FMath::Clamp(InAbsorption, 0.0f, 0.95f);
}

float UHeliosCombatComponent::ApplyDamage(float RawAmount, EHeliosDamageKind Kind, const FVector& KnockbackDirWorld, bool bCanStagger)
{
	if (Health <= 0.0f || RawAmount <= 0.0f)
	{
		return 0.0f;
	}

	float Remaining = RawAmount;
	if (bShieldActive && ShieldIntegrity > 0.0f)
	{
		const float Absorbed = Remaining * ShieldAbsorption;
		ShieldIntegrity = FMath::Max(0.0f, ShieldIntegrity - Absorbed * 0.45f);
		Remaining -= Absorbed;
		if (ShieldIntegrity <= 0.0f)
		{
			bShieldActive = false;
		}
	}

	// Armour reduces kinetic slightly more than lightning/arcane
	const float KindScale = (Kind == EHeliosDamageKind::Kinetic) ? (1.0f - ArmourMitigation) : (1.0f - ArmourMitigation * 0.5f);
	const float FinalDmg = FMath::Max(0.0f, Remaining * KindScale);
	Health = FMath::Max(0.0f, Health - FinalDmg);
	OnHealthChanged.Broadcast(Health, MaxHealth);

	if (bCanStagger && FinalDmg >= 35.0f && Health > 0.0f)
	{
		StaggerTimerSec = 0.65f;
		OnStaggered.Broadcast(StaggerTimerSec);
	}
	if (Health <= 0.0f)
	{
		OnDefeated.Broadcast(GetOwner());
	}
	return FinalDmg;
}

bool UHeliosCombatComponent::TrySpendEnergy(float Amount)
{
	if (Amount < 0.0f || Energy < Amount)
	{
		return false;
	}
	Energy -= Amount;
	return true;
}

void UHeliosCombatComponent::ResetVitals()
{
	Health = MaxHealth;
	Energy = MaxEnergy;
	ShieldIntegrity = 100.0f;
	StaggerTimerSec = 0.0f;
	bShieldActive = false;
	OnHealthChanged.Broadcast(Health, MaxHealth);
}
