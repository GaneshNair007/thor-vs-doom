#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/HeliosTypes.h"
#include "HeliosCollisionAssistComponent.generated.h"

/**
 * Runs Game-Thread predictive collision sweeps and downward AGL / surface probes.
 * Supplies edge-clearance avoidance bias and material tags for downwash VFX.
 */
UCLASS(ClassGroup = (Helios), meta = (BlueprintSpawnableComponent))
class HELIOSAFTERBURN_API UHeliosCollisionAssistComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHeliosCollisionAssistComponent();

	void UpdateProbes(const FVector& WorldLocationUE, const FVector& VelocityMS);

	FHeliosCollisionProbeResult GetLatestProbe() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|CollisionAssist")
	bool bEnableAvoidanceBias = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|CollisionAssist", meta = (ClampMin = "0.2", ClampMax = "2.0"))
	float LookaheadMinSec = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|CollisionAssist", meta = (ClampMin = "0.2", ClampMax = "2.0"))
	float LookaheadMaxSec = 0.80f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|CollisionAssist")
	float ProbeSphereRadiusUE = 110.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|CollisionAssist")
	float MaxGroundProbeMeters = 250.0f;

private:
	static EHeliosSurfaceKind ClassifySurface(const FHitResult& Hit);

	mutable FCriticalSection ProbeMutex;
	FHeliosCollisionProbeResult LatestProbe;
};
