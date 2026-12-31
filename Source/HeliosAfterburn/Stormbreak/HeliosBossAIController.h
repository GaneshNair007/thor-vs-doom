#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Stormbreak/HeliosCombatTypes.h"
#include "HeliosBossAIController.generated.h"

/**
 * 15-state combat AI state machine supporting both:
 *  - Thor boss (default campaign: player as Doom)
 *  - Doom boss (alternate challenge: player as Thor)
 * Respects cooldowns, telegraph windows, aerial positioning, defensive reactions, and phases.
 */
UCLASS(ClassGroup = (Helios), meta = (BlueprintSpawnableComponent))
class HELIOSAFTERBURN_API UHeliosBossAIController : public UActorComponent
{
	GENERATED_BODY()

public:
	UHeliosBossAIController();

	UFUNCTION(BlueprintCallable, Category = "Helios|AI")
	void EvaluateAI(float DeltaTime, float SelfHealthRatio, float DistanceToPlayerM, bool bPlayerAirborne, bool bPlayerAttacking);

	UFUNCTION(BlueprintPure, Category = "Helios|AI")
	EHeliosBossAIState GetState() const { return CurrentState; }

	UFUNCTION(BlueprintPure, Category = "Helios|AI")
	int32 GetBossPhase() const { return Phase; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|AI")
	EHeliosHeroId BossArchetype = EHeliosHeroId::Thor;

private:
	void TransitionTo(EHeliosBossAIState NextState);

	EHeliosBossAIState CurrentState = EHeliosBossAIState::Idle;
	EHeliosBossAIState LastAttackState = EHeliosBossAIState::Idle;
	int32 Phase = 1;
	float StateTimerSec = 0.0f;
	float AttackCooldownSec = 1.4f;
	float UltimateCooldownSec = 24.0f;
};
