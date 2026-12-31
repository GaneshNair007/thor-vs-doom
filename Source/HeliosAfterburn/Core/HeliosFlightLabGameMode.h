#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "HeliosFlightLabGameMode.generated.h"

/**
 * Default GameMode for Stage 1 L_FlightLab.
 * Wires AHeliosSuitPawn + AHeliosDebugTelemetryHUD and spawns the greybox
 * AHeliosFlightLabBuilder automatically if the map does not already contain one.
 */
UCLASS()
class HELIOSAFTERBURN_API AHeliosFlightLabGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AHeliosFlightLabGameMode();

	virtual void StartPlay() override;
};
