#include "Stormbreak/HeliosBossAIController.h"

UHeliosBossAIController::UHeliosBossAIController()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UHeliosBossAIController::TransitionTo(EHeliosBossAIState NextState)
{
	if (CurrentState != NextState)
	{
		CurrentState = NextState;
		StateTimerSec = 0.0f;
	}
}

void UHeliosBossAIController::EvaluateAI(float DeltaTime, float SelfHealthRatio, float DistanceToPlayerM, bool bPlayerAirborne, bool bPlayerAttacking)
{
	if (SelfHealthRatio <= 0.0f)
	{
		TransitionTo(EHeliosBossAIState::Defeated);
		return;
	}

	StateTimerSec += DeltaTime;
	AttackCooldownSec = FMath::Max(0.0f, AttackCooldownSec - DeltaTime);
	UltimateCooldownSec = FMath::Max(0.0f, UltimateCooldownSec - DeltaTime);

	// Phase transitions at 66% and 33% HP
	const int32 DesiredPhase = (SelfHealthRatio <= 0.33f) ? 3 : (SelfHealthRatio <= 0.66f ? 2 : 1);
	if (DesiredPhase > Phase)
	{
		Phase = DesiredPhase;
		TransitionTo(EHeliosBossAIState::PhaseTransition);
		return;
	}

	if (CurrentState == EHeliosBossAIState::PhaseTransition && StateTimerSec >= 1.2f)
	{
		TransitionTo(EHeliosBossAIState::Observe);
		return;
	}

	if (CurrentState == EHeliosBossAIState::LightningTelegraph && StateTimerSec >= 0.85f)
	{
		TransitionTo(EHeliosBossAIState::LightningExecution);
		return;
	}
	if (CurrentState == EHeliosBossAIState::LightningExecution && StateTimerSec >= 0.45f)
	{
		AttackCooldownSec = 2.1f - (Phase - 1) * 0.3f;
		TransitionTo(EHeliosBossAIState::Observe);
		return;
	}
	if (CurrentState == EHeliosBossAIState::HammerThrow && StateTimerSec >= 0.6f)
	{
		TransitionTo(EHeliosBossAIState::HammerReturn);
		return;
	}
	if (CurrentState == EHeliosBossAIState::HammerReturn && StateTimerSec >= 0.55f)
	{
		AttackCooldownSec = 1.6f;
		TransitionTo(EHeliosBossAIState::Observe);
		return;
	}
	if ((CurrentState == EHeliosBossAIState::CloseAttack || CurrentState == EHeliosBossAIState::RangedAttack || CurrentState == EHeliosBossAIState::DefensiveResponse) && StateTimerSec >= 0.75f)
	{
		AttackCooldownSec = 1.4f;
		TransitionTo(EHeliosBossAIState::Observe);
		return;
	}

	if (CurrentState == EHeliosBossAIState::Idle || CurrentState == EHeliosBossAIState::Observe ||
		CurrentState == EHeliosBossAIState::Pursue || CurrentState == EHeliosBossAIState::AerialPursuit)
	{
		if (bPlayerAttacking && DistanceToPlayerM < 45.0f && AttackCooldownSec <= 0.4f)
		{
			TransitionTo(EHeliosBossAIState::DefensiveResponse);
			return;
		}
		if (Phase >= 3 && UltimateCooldownSec <= 0.0f)
		{
			UltimateCooldownSec = 28.0f;
			TransitionTo(EHeliosBossAIState::Ultimate);
			return;
		}
		if (AttackCooldownSec <= 0.0f)
		{
			// Never repeat identical attack twice in a row
			if (DistanceToPlayerM < 18.0f && LastAttackState != EHeliosBossAIState::CloseAttack)
			{
				LastAttackState = EHeliosBossAIState::CloseAttack;
				TransitionTo(EHeliosBossAIState::CloseAttack);
			}
			else if (BossArchetype == EHeliosHeroId::Thor && LastAttackState != EHeliosBossAIState::LightningTelegraph)
			{
				LastAttackState = EHeliosBossAIState::LightningTelegraph;
				TransitionTo(EHeliosBossAIState::LightningTelegraph);
			}
			else if (BossArchetype == EHeliosHeroId::Thor && LastAttackState != EHeliosBossAIState::HammerThrow)
			{
				LastAttackState = EHeliosBossAIState::HammerThrow;
				TransitionTo(EHeliosBossAIState::HammerThrow);
			}
			else
			{
				LastAttackState = EHeliosBossAIState::RangedAttack;
				TransitionTo(EHeliosBossAIState::RangedAttack);
			}
			return;
		}
		TransitionTo(bPlayerAirborne ? EHeliosBossAIState::AerialPursuit : EHeliosBossAIState::Pursue);
	}
}
