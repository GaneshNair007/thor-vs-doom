#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Stormbreak/HeliosCombatTypes.h"
#include "HeliosCombatantPawn.generated.h"

class UCapsuleComponent;
class USkeletalMeshComponent;
class UHeliosCombatComponent;
class UHeliosCharacterAnimationComponent;
class UHeliosTargetingComponent;
class UHeliosAbilityDataAsset;
class UHeliosDoomPowerComponent;
class UHeliosThorPowerComponent;
class UHeliosDoombotSquadComponent;
class UHeliosBossAIController;

/**
 * Playable or AI-controlled Stormbreak combatant (Doctor Doom or Thor).
 * Reuses the HELIOS architecture philosophy without replacing UHeliosFlightComponent.
 */
UCLASS()
class HELIOSAFTERBURN_API AHeliosCombatantPawn : public APawn
{
	GENERATED_BODY()

public:
	AHeliosCombatantPawn();

	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Helios|Stormbreak")
	void ConfigureArchetype(EHeliosHeroId InHeroId, bool bAIControlled = false);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCapsuleComponent> BodyCapsule;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> CharacterMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Helios|Stormbreak")
	TObjectPtr<UHeliosCombatComponent> CombatComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Helios|Stormbreak")
	TObjectPtr<UHeliosCharacterAnimationComponent> AnimComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Helios|Stormbreak")
	TObjectPtr<UHeliosTargetingComponent> TargetingComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Helios|Stormbreak")
	TObjectPtr<UHeliosDoomPowerComponent> DoomPowers;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Helios|Stormbreak")
	TObjectPtr<UHeliosThorPowerComponent> ThorPowers;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Helios|Stormbreak")
	TObjectPtr<UHeliosDoombotSquadComponent> DoombotSquad;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Helios|Stormbreak")
	TObjectPtr<UHeliosBossAIController> BossAI;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|Stormbreak")
	EHeliosHeroId HeroId = EHeliosHeroId::Doom;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|Stormbreak")
	bool bIsAIControlled = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Helios|Stormbreak")
	TObjectPtr<UHeliosAbilityDataAsset> AbilityData;

protected:
	virtual void BeginPlay() override;
};
