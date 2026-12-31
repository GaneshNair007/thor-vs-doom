#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Stormbreak/HeliosCombatTypes.h"
#include "HeliosDoombotSquadComponent.generated.h"

/**
 * Lightweight pooled squad controller managing up to 10 Doombots/Sentinels
 * without spawning 10 heavy BehaviorTree AI actors. Supports Defend, Attack,
 * Suppress, Retrieve, and Assemble orders tied to Stage 3 & Stage 4 objectives.
 */
UCLASS(ClassGroup = (Helios), meta = (BlueprintSpawnableComponent))
class HELIOSAFTERBURN_API UHeliosDoombotSquadComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHeliosDoombotSquadComponent();

	static constexpr int32 MaxSquadSize = 10;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Helios|Doombots")
	void DeployAll(const FVector& CenterWorldUE);

	UFUNCTION(BlueprintCallable, Category = "Helios|Doombots")
	void IssueOrder(EHeliosDoombotOrder NewOrder, const FVector& FocusPointWorldUE);

	UFUNCTION(BlueprintCallable, Category = "Helios|Doombots")
	void DamageUnit(int32 SlotIndex, float DamageAmount);

	UFUNCTION(BlueprintPure, Category = "Helios|Doombots")
	int32 GetAliveCount() const;

	UFUNCTION(BlueprintPure, Category = "Helios|Doombots")
	EHeliosDoombotOrder GetActiveOrder() const { return ActiveOrder; }

	UFUNCTION(BlueprintPure, Category = "Helios|Doombots")
	const TArray<FHeliosDoombotState>& GetSquadStates() const { return Units; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Helios|Doombots")
	TArray<FHeliosDoombotState> Units;

	EHeliosDoombotOrder ActiveOrder = EHeliosDoombotOrder::Defend;
	FVector FocusPointUE = FVector::ZeroVector;
};
