#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/HeliosTypes.h"
#include "HeliosTelemetryBridgeComponent.generated.h"

class UMaterialParameterCollection;
class UNiagaraComponent;
class UWorldPartitionStreamingSourceComponent;

/**
 * Game-Thread consumer of FHeliosFlightTelemetry:
 *  - Writes MPC_HeliosSuit scalars (HeatRatio, Mach, PressureRatio, Vapor/Shock gates).
 *  - Feeds attached Niagara emitters (Thruster plume, Shock Diamonds, Vapor Cone, Downwash).
 *  - Projects the velocity-biased World Partition streaming source forward at up to 900 m
 *    during supersonic Overdrive flight so cells never pop in late.
 */
UCLASS(ClassGroup = (Helios), meta = (BlueprintSpawnableComponent))
class HELIOSAFTERBURN_API UHeliosTelemetryBridgeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHeliosTelemetryBridgeComponent();

	void BindStreamingSource(UWorldPartitionStreamingSourceComponent* InStreamingSource);
	void PushTelemetry(const FHeliosFlightTelemetry& Telemetry);

	/** Optional Material Parameter Collection (MPC_HeliosSuit). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|Bridge")
	TObjectPtr<UMaterialParameterCollection> SuitMPC;

	/** Optional VFX components driven purely from gated telemetry flags. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|Bridge")
	TObjectPtr<UNiagaraComponent> ShockDiamondsVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|Bridge")
	TObjectPtr<UNiagaraComponent> VaporConeVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|Bridge")
	TObjectPtr<UNiagaraComponent> DownwashVFX;

	/** Forward streaming lookahead time (seconds) and maximum bias distance (meters). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|Streaming")
	float StreamingLookaheadSec = 2.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|Streaming")
	float MaxStreamingBiasMeters = 900.0f;

private:
	UPROPERTY(Transient)
	UWorldPartitionStreamingSourceComponent* StreamingSource = nullptr;
};
