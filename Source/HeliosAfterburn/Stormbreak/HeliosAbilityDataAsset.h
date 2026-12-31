#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Stormbreak/HeliosCombatTypes.h"
#include "HeliosAbilityDataAsset.generated.h"

/**
 * Data-driven ability catalog for a playable/boss archetype (DA_DoomAbilities / DA_ThorAbilities).
 */
UCLASS(BlueprintType)
class HELIOSAFTERBURN_API UHeliosAbilityDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	EHeliosHeroId HeroId = EHeliosHeroId::Doom;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Abilities")
	TArray<FHeliosAbilityDefinition> Abilities;

	UFUNCTION(BlueprintPure, Category = "Helios|Abilities")
	bool FindAbility(FName AbilityId, FHeliosAbilityDefinition& OutDef) const;

	/** Populates the 8 canonical Doom abilities with AEGIS-style phase gates. */
	UFUNCTION(BlueprintCallable, Category = "Helios|Abilities")
	void PopulateDoomDefaults();

	/** Populates the 8 canonical Thor abilities with AEGIS-style phase gates. */
	UFUNCTION(BlueprintCallable, Category = "Helios|Abilities")
	void PopulateThorDefaults();
};
