#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Stormbreak/HeliosCombatTypes.h"
#include "HeliosStormEnvironmentSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHeliosMissionStageChanged, EHeliosMissionStage, NewStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHeliosStormFlash, FVector, StrikeLocationWorld, float, Intensity);

/**
 * Orchestrates the 6-stage mission "The Storm Over Vesper" and drives
 * atmospheric storm darkening, rain intensity, and lightning illumination pulses.
 */
UCLASS()
class HELIOSAFTERBURN_API UHeliosStormEnvironmentSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Helios|Stormbreak")
	void StartCampaign(bool bPlayAsThorTrial = false);

	UFUNCTION(BlueprintCallable, Category = "Helios|Stormbreak")
	void AdvanceToStage(EHeliosMissionStage NextStage);

	UFUNCTION(BlueprintCallable, Category = "Helios|Stormbreak")
	void TriggerStormLightningFlash(const FVector& WorldLocation, float Intensity = 1.0f);

	UFUNCTION(BlueprintPure, Category = "Helios|Stormbreak")
	EHeliosMissionStage GetCurrentStage() const { return CurrentStage; }

	UFUNCTION(BlueprintPure, Category = "Helios|Stormbreak")
	float GetStormIntensity() const { return StormIntensity; }

	UFUNCTION(BlueprintPure, Category = "Helios|Stormbreak")
	FText GetObjectiveText() const;

	UPROPERTY(BlueprintAssignable, Category = "Helios|Stormbreak")
	FOnHeliosMissionStageChanged OnStageChanged;

	UPROPERTY(BlueprintAssignable, Category = "Helios|Stormbreak")
	FOnHeliosStormFlash OnStormFlash;

private:
	EHeliosMissionStage CurrentStage = EHeliosMissionStage::Stage1_TheFall;
	float StormIntensity = 0.45f;
	bool bThorTrialMode = false;
};
