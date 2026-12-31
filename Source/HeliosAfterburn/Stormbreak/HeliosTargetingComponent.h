#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HeliosTargetingComponent.generated.h"

/**
 * Target-lock, reticle aim tracing, and obstacle-aware line-of-sight queries.
 */
UCLASS(ClassGroup = (Helios), meta = (BlueprintSpawnableComponent))
class HELIOSAFTERBURN_API UHeliosTargetingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHeliosTargetingComponent();

	UFUNCTION(BlueprintCallable, Category = "Helios|Targeting")
	void SetLockedTarget(AActor* NewTarget);

	UFUNCTION(BlueprintCallable, Category = "Helios|Targeting")
	void ClearLock();

	UFUNCTION(BlueprintPure, Category = "Helios|Targeting")
	AActor* GetLockedTarget() const { return LockedTarget.Get(); }

	UFUNCTION(BlueprintPure, Category = "Helios|Targeting")
	FVector GetAimWorldPoint(const FVector& EyeLocation, const FVector& LookDir, float MaxRangeMeters = 200.0f) const;

	UFUNCTION(BlueprintPure, Category = "Helios|Targeting")
	bool HasLineOfSightTo(const AActor* Target) const;

private:
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> LockedTarget;
};
