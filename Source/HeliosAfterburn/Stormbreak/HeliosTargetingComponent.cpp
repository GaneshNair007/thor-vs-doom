#include "Stormbreak/HeliosTargetingComponent.h"
#include "Engine/World.h"

UHeliosTargetingComponent::UHeliosTargetingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UHeliosTargetingComponent::SetLockedTarget(AActor* NewTarget)
{
	LockedTarget = NewTarget;
}

void UHeliosTargetingComponent::ClearLock()
{
	LockedTarget = nullptr;
}

FVector UHeliosTargetingComponent::GetAimWorldPoint(const FVector& EyeLocation, const FVector& LookDir, float MaxRangeMeters) const
{
	if (LockedTarget.IsValid())
	{
		return LockedTarget->GetActorLocation();
	}

	const FVector End = EyeLocation + LookDir.GetSafeNormal() * (MaxRangeMeters * 100.0);
	if (UWorld* World = GetWorld())
	{
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(HeliosAim), false, GetOwner());
		if (World->LineTraceSingleByChannel(Hit, EyeLocation, End, ECC_Visibility, Params))
		{
			return Hit.ImpactPoint;
		}
	}
	return End;
}

bool UHeliosTargetingComponent::HasLineOfSightTo(const AActor* Target) const
{
	if (!Target || !GetOwner() || !GetWorld())
	{
		return false;
	}

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(HeliosLOS), false, GetOwner());
	Params.AddIgnoredActor(Target);
	return !GetWorld()->LineTraceSingleByChannel(Hit, GetOwner()->GetActorLocation(), Target->GetActorLocation(), ECC_Visibility, Params);
}
