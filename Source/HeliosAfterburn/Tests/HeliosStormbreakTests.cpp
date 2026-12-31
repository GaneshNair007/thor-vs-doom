#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Stormbreak/HeliosAbilityDataAsset.h"
#include "Stormbreak/HeliosCombatComponent.h"
#include "Stormbreak/HeliosCharacterAnimationComponent.h"
#include "Stormbreak/HeliosDoombotSquadComponent.h"
#include "Stormbreak/HeliosBossAIController.h"
#include "Stormbreak/HeliosStormEnvironmentSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeliosSB_AbilitiesAndPhases, "Helios.Stormbreak.01_AbilitiesAndPhaseGates", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHeliosSB_AbilitiesAndPhases::RunTest(const FString& Parameters)
{
	UHeliosAbilityDataAsset* Doom = NewObject<UHeliosAbilityDataAsset>();
	Doom->PopulateDoomDefaults();
	UHeliosAbilityDataAsset* Thor = NewObject<UHeliosAbilityDataAsset>();
	Thor->PopulateThorDefaults();

	TestEqual(TEXT("Doom has 8 distinct abilities"), Doom->Abilities.Num(), 8);
	TestEqual(TEXT("Thor has 8 distinct abilities"), Thor->Abilities.Num(), 8);

	FHeliosAbilityDefinition ThrowDef;
	TestTrue(TEXT("MjolnirThrow exists"), Thor->FindAbility(TEXT("MjolnirThrow"), ThrowDef));
	TestEqual(TEXT("Windup phase"), UHeliosCharacterAnimationComponent::ClassifyPhase(0.10f, ThrowDef), EHeliosAbilityPhase::Windup);
	TestEqual(TEXT("Active phase"), UHeliosCharacterAnimationComponent::ClassifyPhase(0.35f, ThrowDef), EHeliosAbilityPhase::Active);
	TestEqual(TEXT("Release phase"), UHeliosCharacterAnimationComponent::ClassifyPhase(0.50f, ThrowDef), EHeliosAbilityPhase::Release);
	TestEqual(TEXT("FollowThrough phase"), UHeliosCharacterAnimationComponent::ClassifyPhase(0.72f, ThrowDef), EHeliosAbilityPhase::FollowThrough);
	TestEqual(TEXT("Recovery phase"), UHeliosCharacterAnimationComponent::ClassifyPhase(0.95f, ThrowDef), EHeliosAbilityPhase::Recovery);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeliosSB_ShieldAbsorption, "Helios.Stormbreak.02_ShieldAndDamage", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHeliosSB_ShieldAbsorption::RunTest(const FString& Parameters)
{
	UHeliosCombatComponent* Combat = NewObject<UHeliosCombatComponent>();
	Combat->ResetVitals();
	Combat->SetShieldActive(true, 0.80f);
	const float Shielded = Combat->ApplyDamage(100.0f, EHeliosDamageKind::Lightning, FVector::ZeroVector, true);
	Combat->SetShieldActive(false);
	const float Unshielded = Combat->ApplyDamage(100.0f, EHeliosDamageKind::Lightning, FVector::ZeroVector, true);

	AddInfo(FString::Printf(TEXT("ShieldedDmg=%.2f, UnshieldedDmg=%.2f, ShieldLeft=%.1f"), Shielded, Unshielded, Combat->ShieldIntegrity));
	TestTrue(TEXT("Force barrier drastically reduces lightning damage"), Shielded < Unshielded * 0.25f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeliosSB_DoombotSquad, "Helios.Stormbreak.03_DoombotSquad10", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHeliosSB_DoombotSquad::RunTest(const FString& Parameters)
{
	UHeliosDoombotSquadComponent* Squad = NewObject<UHeliosDoombotSquadComponent>();
	Squad->DeployAll(FVector::ZeroVector);
	TestEqual(TEXT("All 10 Doombots deployed"), Squad->GetAliveCount(), 10);
	Squad->IssueOrder(EHeliosDoombotOrder::Attack, FVector(4000.0, 0.0, 500.0));
	TestEqual(TEXT("Order propagated"), Squad->GetActiveOrder(), EHeliosDoombotOrder::Attack);
	Squad->DamageUnit(0, 120.0f);
	TestEqual(TEXT("Destroyed unit decrements alive count"), Squad->GetAliveCount(), 9);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeliosSB_BossAIStateMachine, "Helios.Stormbreak.04_BossAIAndPhases", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHeliosSB_BossAIStateMachine::RunTest(const FString& Parameters)
{
	UHeliosBossAIController* AI = NewObject<UHeliosBossAIController>();
	AI->BossArchetype = EHeliosHeroId::Thor;
	AI->EvaluateAI(0.5f, 0.60f, 50.0f, true, false);
	TestEqual(TEXT("Phase advances to 2 at 60% HP"), AI->GetBossPhase(), 2);
	TestEqual(TEXT("PhaseTransition triggered"), AI->GetState(), EHeliosBossAIState::PhaseTransition);
	AI->EvaluateAI(1.3f, 0.60f, 50.0f, true, false);
	AI->EvaluateAI(2.0f, 0.60f, 50.0f, true, false);
	TestTrue(TEXT("Boss transitions out of Observe to active attack"), AI->GetState() != EHeliosBossAIState::Idle);
	AI->EvaluateAI(0.1f, 0.0f, 50.0f, true, false);
	TestEqual(TEXT("Defeated at 0 HP"), AI->GetState(), EHeliosBossAIState::Defeated);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeliosSB_Mission6Stages, "Helios.Stormbreak.05_SixStageMission", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHeliosSB_Mission6Stages::RunTest(const FString& Parameters)
{
	UHeliosStormEnvironmentSubsystem* Sub = NewObject<UHeliosStormEnvironmentSubsystem>();
	Sub->StartCampaign(false);
	TestEqual(TEXT("Starts at Stage 1 The Fall"), Sub->GetCurrentStage(), EHeliosMissionStage::Stage1_TheFall);
	const float S1 = Sub->GetStormIntensity();
	Sub->AdvanceToStage(EHeliosMissionStage::Stage6_FinalConfrontation);
	TestTrue(TEXT("Storm intensifies across mission"), Sub->GetStormIntensity() > S1);
	Sub->AdvanceToStage(EHeliosMissionStage::Victory);
	TestTrue(TEXT("Storm clears on victory"), Sub->GetStormIntensity() < S1);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
