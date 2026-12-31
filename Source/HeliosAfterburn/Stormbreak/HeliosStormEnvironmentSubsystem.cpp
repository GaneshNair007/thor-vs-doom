#include "Stormbreak/HeliosStormEnvironmentSubsystem.h"

void UHeliosStormEnvironmentSubsystem::StartCampaign(bool bPlayAsThorTrial)
{
	bThorTrialMode = bPlayAsThorTrial;
	AdvanceToStage(bPlayAsThorTrial ? EHeliosMissionStage::Stage5_GodOfThunder : EHeliosMissionStage::Stage1_TheFall);
}

void UHeliosStormEnvironmentSubsystem::AdvanceToStage(EHeliosMissionStage NextStage)
{
	CurrentStage = NextStage;
	switch (NextStage)
	{
	case EHeliosMissionStage::Stage1_TheFall:           StormIntensity = 0.45f; break;
	case EHeliosMissionStage::Stage2_StormWarning:      StormIntensity = 0.65f; break;
	case EHeliosMissionStage::Stage3_SentinelProtocol:  StormIntensity = 0.72f; break;
	case EHeliosMissionStage::Stage4_TheLastCannon:     StormIntensity = 0.80f; break;
	case EHeliosMissionStage::Stage5_GodOfThunder:      StormIntensity = 0.95f; break;
	case EHeliosMissionStage::Stage6_FinalConfrontation:StormIntensity = 1.00f; break;
	case EHeliosMissionStage::Victory:                  StormIntensity = 0.20f; break;
	case EHeliosMissionStage::Defeat:                   StormIntensity = 0.85f; break;
	}
	OnStageChanged.Broadcast(CurrentStage);
}

void UHeliosStormEnvironmentSubsystem::TriggerStormLightningFlash(const FVector& WorldLocation, float Intensity)
{
	OnStormFlash.Broadcast(WorldLocation, FMath::Clamp(Intensity, 0.0f, 2.0f));
}

FText UHeliosStormEnvironmentSubsystem::GetObjectiveText() const
{
	if (bThorTrialMode)
	{
		return FText::FromString(TEXT("THOR'S TRIAL: Defeat Doctor Doom above Vesper Bridge"));
	}
	switch (CurrentStage)
	{
	case EHeliosMissionStage::Stage1_TheFall:            return FText::FromString(TEXT("STAGE 1 - THE FALL: Recover flight after the bridge strike"));
	case EHeliosMissionStage::Stage2_StormWarning:       return FText::FromString(TEXT("STAGE 2 - STORM WARNING: Dodge or block Thor's lightning barrage"));
	case EHeliosMissionStage::Stage3_SentinelProtocol:   return FText::FromString(TEXT("STAGE 3 - SENTINEL PROTOCOL: Deploy and command 10 Doombots"));
	case EHeliosMissionStage::Stage4_TheLastCannon:      return FText::FromString(TEXT("STAGE 4 - THE LAST CANNON: Seize the bridge cannon while holding off Thor"));
	case EHeliosMissionStage::Stage5_GodOfThunder:       return FText::FromString(TEXT("STAGE 5 - GOD OF THUNDER: Counter Thor's overloaded storm phase"));
	case EHeliosMissionStage::Stage6_FinalConfrontation: return FText::FromString(TEXT("STAGE 6 - FINAL CONFRONTATION: Defeat Thor"));
	case EHeliosMissionStage::Victory:                   return FText::FromString(TEXT("VICTORY: Vesper Bridge secured"));
	case EHeliosMissionStage::Defeat:                    return FText::FromString(TEXT("DEFEAT: Armor offline — Retry mission"));
	default:                                             return FText::GetEmpty();
	}
}
