#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HeliosFlightLabBuilder.generated.h"

class UStaticMesh;

/**
 * Spawns greybox geometry and atmosphere test zones for Stage 1 L_FlightLab.
 * Intentionally uses /Engine/BasicShapes greybox primitives (NOT finished art)
 * so flight physics, collisions, hover stability, and atmospheric gating can be
 * tested immediately after UBT compilation.
 */
UCLASS()
class HELIOSAFTERBURN_API AHeliosFlightLabBuilder : public AActor
{
	GENERATED_BODY()

public:
	AHeliosFlightLabBuilder();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FlightLab")
	bool bBuildOnBeginPlay = true;

	UFUNCTION(BlueprintCallable, Category = "FlightLab")
	void BuildGreyboxLab();

protected:
	virtual void BeginPlay() override;

private:
	UStaticMeshComponent* SpawnBox(const FName& Name, const FVector& LocationUE, const FVector& ScaleUnits, UStaticMesh* CubeMesh);
	void RegisterTestAtmosphereZones();
};
