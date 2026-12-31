#include "Stormbreak/HeliosDoomPowerComponent.h"
#include "Stormbreak/HeliosCombatComponent.h"
#include "Stormbreak/HeliosCharacterAnimationComponent.h"
#include "Stormbreak/HeliosDoombotSquadComponent.h"
#include "Stormbreak/HeliosAbilityDataAsset.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"

UHeliosDoomPowerComponent::UHeliosDoomPowerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UHeliosDoomPowerComponent::InitializeDependencies(
	UHeliosCombatComponent* InCombat,
	UHeliosCharacterAnimationComponent* InAnim,
	UHeliosDoombotSquadComponent* InSquad,
	UHeliosAbilityDataAsset* InAbilities)
{
	Combat = InCombat;
	Anim = InAnim;
	Squad = InSquad;
	AbilityData = InAbilities;
}

void UHeliosDoomPowerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	for (auto It = Cooldowns.CreateIterator(); It; ++It)
	{
		It.Value() = FMath::Max(0.0f, It.Value() - DeltaTime);
	}

	// Keep held telekinetic object suspended smoothly using spring force (no hard teleport snap)
	if (HeldPrimitive.IsValid() && GetOwner())
	{
		UPrimitiveComponent* Prim = HeldPrimitive.Get();
		const FVector DesiredPos = GetOwner()->GetActorTransform().TransformPosition(HeldOffsetLocal);
		const FVector Delta = DesiredPos - Prim->GetComponentLocation();
		const FVector SpringVel = (Delta * 8.0).GetClampedToMaxSize(3500.0);
		Prim->SetPhysicsLinearVelocity(SpringVel);
	}
}

bool UHeliosDoomPowerComponent::CanUse(FName AbilityId, FHeliosAbilityDefinition& OutDef) const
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

void UHeliosDoomPowerComponent::StartCooldown(const FHeliosAbilityDefinition& Def)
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

float UHeliosDoomPowerComponent::GetCooldownRemaining(FName AbilityId) const
{
	const float* Val = Cooldowns.Find(AbilityId);
	return Val ? *Val : 0.0f;
}

bool UHeliosDoomPowerComponent::FireEnergyPulse(const FVector& OriginWorld, const FVector& TargetWorld, bool bChargedBeam)
{
	FHeliosAbilityDefinition Def;
	if (!CanUse(TEXT("EnergyPulse"), Def))
	{
		return false;
	}
	StartCooldown(Def);

	if (UWorld* World = GetWorld())
	{
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(DoomPulse), false, GetOwner());
		if (World->LineTraceSingleByChannel(Hit, OriginWorld, TargetWorld, ECC_Visibility, Params) && Hit.GetActor())
		{
			if (UHeliosCombatComponent* TargetCombat = Hit.GetActor()->FindComponentByClass<UHeliosCombatComponent>())
			{
				const float Dmg = bChargedBeam ? Def.BaseDamage * 1.9f : Def.BaseDamage;
				TargetCombat->ApplyDamage(Dmg, EHeliosDamageKind::Energy, (TargetWorld - OriginWorld).GetSafeNormal(), bChargedBeam);
			}
		}
	}
	OnAbilityExecuted.Broadcast(Def.AbilityId, OriginWorld, TargetWorld);
	return true;
}

bool UHeliosDoomPowerComponent::SetForceBarrier(bool bActive)
{
	if (!Combat)
	{
		return false;
	}
	if (bActive)
	{
		FHeliosAbilityDefinition Def;
		if (!CanUse(TEXT("ForceBarrier"), Def))
		{
			return false;
		}
		StartCooldown(Def);
		Combat->SetShieldActive(true, 0.80f); // Absorbs 80% including lightning strikes
		OnAbilityExecuted.Broadcast(Def.AbilityId, GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector, FVector::ZeroVector);
	}
	else
	{
		Combat->SetShieldActive(false);
	}
	return true;
}

bool UHeliosDoomPowerComponent::TryTelekineticGrab(UPrimitiveComponent* TargetPrimitive)
{
	if (!TargetPrimitive || !TargetPrimitive->IsSimulatingPhysics())
	{
		return false;
	}
	if (TargetPrimitive->GetMass() > MaxTelekinesisMassKg)
	{
		return false;
	}
	HeldPrimitive = TargetPrimitive;
	TargetPrimitive->SetEnableGravity(false);
	OnAbilityExecuted.Broadcast(TEXT("TelekinesisGrab"), GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector, TargetPrimitive->GetComponentLocation());
	return true;
}

bool UHeliosDoomPowerComponent::ThrowHeldObject(const FVector& DirectionWorld, float LaunchSpeedMS)
{
	if (!HeldPrimitive.IsValid())
	{
		return false;
	}
	FHeliosAbilityDefinition Def;
	if (!CanUse(TEXT("Telekinesis"), Def))
	{
		return false;
	}
	StartCooldown(Def);

	UPrimitiveComponent* Prim = HeldPrimitive.Get();
	Prim->SetEnableGravity(true);
	Prim->SetPhysicsLinearVelocity(DirectionWorld.GetSafeNormal() * (LaunchSpeedMS * 100.0));
	HeldPrimitive = nullptr;
	OnAbilityExecuted.Broadcast(Def.AbilityId, Prim->GetComponentLocation(), Prim->GetComponentLocation() + DirectionWorld * 2000.0);
	return true;
}

bool UHeliosDoomPowerComponent::CastArcaneSigil(const FVector& TargetLocationWorld)
{
	FHeliosAbilityDefinition Def;
	if (!CanUse(TEXT("ArcaneSigils"), Def))
	{
		return false;
	}
	StartCooldown(Def);
	OnAbilityExecuted.Broadcast(Def.AbilityId, GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector, TargetLocationWorld);
	return true;
}

bool UHeliosDoomPowerComponent::ExecuteDoomBlink(const FVector& DesiredLocationWorld)
{
	if (!GetOwner())
	{
		return false;
	}
	FHeliosAbilityDefinition Def;
	if (!CanUse(TEXT("DoomBlink"), Def))
	{
		return false;
	}
	const FVector Start = GetOwner()->GetActorLocation();
	FVector ValidDest = DesiredLocationWorld;
	if (UWorld* World = GetWorld())
	{
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(DoomBlink), false, GetOwner());
		if (World->SweepSingleByChannel(Hit, Start, DesiredLocationWorld, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(55.0f), Params))
		{
			ValidDest = Hit.Location + Hit.ImpactNormal * 60.0;
		}
	}
	StartCooldown(Def);
	GetOwner()->SetActorLocation(ValidDest, false, nullptr, ETeleportType::TeleportPhysics);
	OnAbilityExecuted.Broadcast(Def.AbilityId, Start, ValidDest);
	return true;
}

bool UHeliosDoomPowerComponent::CommandDoombots(EHeliosDoombotOrder Order, const FVector& FocusPointWorld)
{
	if (!Squad)
	{
		return false;
	}
	FHeliosAbilityDefinition Def;
	if (!AbilityData || !AbilityData->FindAbility(TEXT("DoombotCmd"), Def))
	{
		return false;
	}
	Squad->IssueOrder(Order, FocusPointWorld);
	OnAbilityExecuted.Broadcast(Def.AbilityId, GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector, FocusPointWorld);
	return true;
}

bool UHeliosDoomPowerComponent::ActivateLatverianUltimate(const FVector& TargetLocationWorld)
{
	FHeliosAbilityDefinition Def;
	if (!CanUse(TEXT("DoomUltimate"), Def))
	{
		return false;
	}
	StartCooldown(Def);
	if (Squad)
	{
		Squad->DeployAll(GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector);
		Squad->IssueOrder(EHeliosDoombotOrder::Attack, TargetLocationWorld);
	}
	OnAbilityExecuted.Broadcast(Def.AbilityId, GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector, TargetLocationWorld);
	return true;
}
