#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "HeliosDebugTelemetryHUD.generated.h"

/**
 * Toggleable (F3) Stage 1 engineering telemetry overlay:
 *  - Draws 3D world-space force vectors per emitter (green / amber / red misfire).
 *  - Draws Center of Mass marker & net torque arrow.
 *  - Shows live Mode, Assist, Speed, Mach, AGL, AoA, atmosphere, Heat/Energy, VFX gates.
 *  - Plots a rolling 120-frame frame-time sparkline.
 */
UCLASS()
class HELIOSAFTERBURN_API AHeliosDebugTelemetryHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Helios|DebugHUD")
	bool bShowTelemetry = true;

private:
	static constexpr int32 FrameHistorySize = 120;
	TArray<float> FrameTimeHistoryMs;
	int32 HistoryWriteIdx = 0;
};
