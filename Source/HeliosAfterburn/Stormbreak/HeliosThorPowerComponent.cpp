#include "Stormbreak/HeliosThorPowerComponent.h"
#include "Stormbreak/HeliosCombatComponent.h"
#include "Stormbreak/HeliosCharacterAnimationComponent.h"
#include "Stormbreak/HeliosAbilityDataAsset.h"
#include "Engine/World.h"

UHeliosThorPowerComponent::UHeliosThorPowerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UHeliosThorPowerComponent::InitializeDependencies(
	UHeliosCombatComponent* InCombat,
	UHeliosCharacterAnimationComponent* InAnim,
	UHeliosAbilityDataAsset* InAbilities)
{
	Combat = InCombat;
	Anim = InAnim;
	AbilityData = InAbilities;
}

void UHeliosThorPowerComponent::SetMjolnirState(EHeliosMjolnirState NewState)
{
	if (MjolnirState != NewState)
	{
		MjolnirState = NewState;
		OnMjolnirStateChanged.Broadcast(NewState);
	}
}

void UHeliosThorPowerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	for (auto It = Cooldowns.CreateIterator(); It; ++It)
	{
		It.Value() = FMath::Max(0.0f, It.Value() - DeltaTime);
	}

	if (StormFieldRemainingSec > 0.0f)
	{
		StormFieldRemainingSec = FMath::Max(0.0f, StormFieldRemainingSec - DeltaTime);
	}

	const FVector HandLoc = GetOwner() ? GetOwner()->GetActorLocation() + FVector(0.0, 0.0, 120.0) : FVector::ZeroVector;

	if (MjolnirState == EHeliosMjolnirState::InHand)
	{
		MjolnirLocationUE = HandLoc;
	}
	else if (MjolnirState == EHeliosMjolnirState::FlyingOut)
	{
		const double StepMS = 148.0 * DeltaTime;
		MjolnirLocationUE += MjolnirDirWorld * (StepMS * 100.0);
		MjolnirTravelM += static_cast<float>(StepMS);

		if (MjolnirTravelM >= 145.0f)
		{
			SetMjolnirState(EHeliosMjolnirState::Returning);
		}
	}
	else if (MjolnirState == EHeliosMjolnirState::Returning)
	{
		const FVector ToHand = HandLoc - MjolnirLocationUE;
		const double DistUE = ToHand.Size();
		const double ReturnStepUE = 195.0 * 100.0 * DeltaTime;
		if (DistUE <= FMath::Max(250.0, ReturnStepUE))
		{
			MjolnirLocationUE = HandLoc;
			SetMjolnirState(EHeliosMjolnirState::InHand);
		}
		else
		{
			MjolnirLocationUE += ToHand.GetSafeNormal() * ReturnStepUE;
		}
	}
}

bool UHeliosThorPowerComponent::CanUse(FName AbilityId, FHeliosAbilityDefinition& OutDef) const
{
	if (!AbilityData || !Combat || Combat->IsDefeated() || Combat->IsStaggered())
	{
		return false;
	}
	if (!AbilityData->FindAbility(AbilityId, OutDef))
	{
		return false;
	}
	return GetCooldownRemaining(AbilityId) <= 0.0f && Combat->GetEnergyRatio() * Combat->MaxEnergy >= OutDef.EnergyCost;
}

void UHeliosThorPowerComponent::StartCooldown(const FHeliosAbilityDefinition& Def)
{
	if (Def.CooldownSec > 0.0f)
	{
		Cooldowns.Add(Def.AbilityId, Def.CooldownSec);
	}
	if (Combat)
	{
		Combat->TrySpendEnergy(Def.EnergyCost);
	}
	if (Anim)
	{
		Anim->TriggerAction(Def, true);
	}
}

float UHeliosThorPowerComponent::GetCooldownRemaining(FName AbilityId) const
{
	const float* Val = Cooldowns.Find(AbilityId);
	return Val ? *Val : 0.0f;
}

bool UHeliosThorPowerComponent::ThrowMjolnir(const FVector& HandOriginWorld, const FVector& DirectionWorld)
{
	if (MjolnirState == EHeliosMjolnirState::FlyingOut)
	{
		RecallMjolnir();
		return true;
	}
	if (MjolnirState != EHeliosMjolnirState::InHand)
	{
		return false;
	}
	FHeliosAbilityDefinition Def;
	if (!CanUse(TEXT("MjolnirThrow"), Def))
	{
		return false;
	}
	StartCooldown(Def);
	MjolnirLocationUE = HandOriginWorld;
	MjolnirDirWorld = DirectionWorld.GetSafeNormal();
	MjolnirTravelM = 0.0f;
	SetMjolnirState(EHeliosMjolnirState::FlyingOut);
	OnAbilityExecuted.Broadcast(Def.AbilityId, HandOriginWorld, HandOriginWorld + MjolnirDirWorld * 14500.0);
	return true;
}

void UHeliosThorPowerComponent::RecallMjolnir()
{
	if (MjolnirState == EHeliosMjolnirState::FlyingOut || MjolnirState == EHeliosMjolnirState::Embedded)
	{
		SetMjolnirState(EHeliosMjolnirState::Returning);
	}
}

bool UHeliosThorPowerComponent::CastLightningStrike(const FVector& TargetGroundWorld, float TelegraphSec)
{
	FHeliosAbilityDefinition Def;
	if (!CanUse(TEXT("LightningStrike"), Def))
	{
		return false;
	}
	StartCooldown(Def);
	const FVector SkyOrigin = TargetGroundWorld + FVector(0.0, 0.0, 22000.0);
	OnAbilityExecuted.Broadcast(Def.AbilityId, SkyOrigin, TargetGroundWorld);
	return true;
}

bool UHeliosThorPowerComponent::CastChainLightning(const TArray<AActor*>& CandidateTargets)
{
	FHeliosAbilityDefinition Def;
	if (!CanUse(TEXT("ChainLightning"), Def))
	{
		return false;
	}
	StartCooldown(Def);

	// Chain up to 5 targets with 20% falloff per hop
	float Dmg = Def.BaseDamage;
	FVector Prev = GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
	const int32 MaxHops = FMath::Min(5, CandidateTargets.Num());
	for (int32 i = 0; i < MaxHops; ++i)
	{
		AActor* Tgt = CandidateTargets[i];
		if (!Tgt) continue;
		if (UHeliosCombatComponent* C = Tgt->FindComponentByClass<UHeliosCombatComponent>())
		{
			C->ApplyDamage(Dmg, EHeliosDamageKind::Lightning, (Tgt->GetActorLocation() - Prev).GetSafeNormal(), false);
		}
		Prev = Tgt->GetActorLocation();
		Dmg *= 0.80f;
	}
	OnAbilityExecuted.Broadcast(Def.AbilityId, GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector, Prev);
	return true;
}

bool UHeliosThorPowerComponent::ActivateStormField(float DurationSec)
{
	FHeliosAbilityDefinition Def;
	if (!CanUse(TEXT("StormField"), Def))
	{
		return false;
	}
	StartCooldown(Def);
	StormFieldRemainingSec = DurationSec;
	OnAbilityExecuted.Broadcast(Def.AbilityId, GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector, FVector::ZeroVector);
	return true;
}

bool UHeliosThorPowerComponent::ExecuteThunderclap(float RadiusMeters)
{
	FHeliosAbilityDefinition Def;
	if (!CanUse(TEXT("Thunderclap"), Def))
	{
		return false;
	}
	StartCooldown(Def);
	OnAbilityExecuted.Broadcast(Def.AbilityId, GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector, FVector(RadiusMeters * 100.0, 0.0, 0.0));
	return true;
}

bool UHeliosThorPowerComponent::SetMjolnirGuard(bool bActive)
{
	if (!Combat)
	{
		return false;
	}
	Combat->SetShieldActive(bActive, 0.72f);
	return true;
}

bool UHeliosThorPowerComponent::ExecuteLightningDash(const FVector& DirectionWorld)
{
	if (!GetOwner())
	{
		return false;
	}
	FHeliosAbilityDefinition Def;
	if (!CanUse(TEXT("LightningDash"), Def))
	{
		return false;
	}
	StartCooldown(Def);
	const FVector Start = GetOwner()->GetActorLocation();
	const FVector End = Start + DirectionWorld.GetSafeNormal() * (Def.RangeMeters * 100.0);
	GetOwner()->SetActorLocation(End, true, nullptr, ETeleportType::TeleportPhysics);
	OnAbilityExecuted.Broadcast(Def.AbilityId, Start, End);
	return true;
}

bool UHeliosThorPowerComponent::ActivateGodOfThunderUltimate(const FVector& TargetLocationWorld)
{
	FHeliosAbilityDefinition Def;
	if (!CanUse(TEXT("GodOfThunder"), Def))
	{
		return false;
	}
	StartCooldown(Def);
	OnAbilityExecuted.Broadcast(Def.AbilityId, GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector, TargetLocationWorld);
	return true;
}
