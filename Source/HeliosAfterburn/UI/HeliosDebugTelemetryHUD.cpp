#include "UI/HeliosDebugTelemetryHUD.h"
#include "Suit/HeliosSuitPawn.h"
#include "Suit/HeliosFlightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "DrawDebugHelpers.h"
#include "InputCoreTypes.h"
#include "Misc/App.h"

namespace
{
	const TCHAR* ModeToText(EHeliosFlightMode Mode)
	{
		switch (Mode)
		{
		case EHeliosFlightMode::Grounded:   return TEXT("GROUNDED");
		case EHeliosFlightMode::Precision:  return TEXT("PRECISION");
		case EHeliosFlightMode::Cruise:     return TEXT("CRUISE");
		case EHeliosFlightMode::Overdrive:  return TEXT("OVERDRIVE");
		case EHeliosFlightMode::CrashSlide: return TEXT("CRASH_SLIDE");
		default:                            return TEXT("UNKNOWN");
		}
	}

	const TCHAR* AssistToText(EHeliosAssistLevel Assist)
	{
		switch (Assist)
		{
		case EHeliosAssistLevel::Full:   return TEXT("FULL");
		case EHeliosAssistLevel::Sport:  return TEXT("SPORT");
		case EHeliosAssistLevel::Manual: return TEXT("MANUAL");
		default:                         return TEXT("?");
		}
	}
}

void AHeliosDebugTelemetryHUD::DrawHUD()
{
	Super::DrawHUD();

	if (APlayerController* PC = GetOwningPlayerController())
	{
		if (PC->WasInputKeyJustPressed(EKeys::F3))
		{
			bShowTelemetry = !bShowTelemetry;
		}
	}

	if (!bShowTelemetry || !Canvas)
	{
		return;
	}

	const float FrameMs = FApp::GetDeltaTime() * 1000.0f;
	if (FrameTimeHistoryMs.Num() < FrameHistorySize)
	{
		FrameTimeHistoryMs.Init(16.67f, FrameHistorySize);
	}
	FrameTimeHistoryMs[HistoryWriteIdx] = FrameMs;
	HistoryWriteIdx = (HistoryWriteIdx + 1) % FrameHistorySize;

	AHeliosSuitPawn* SuitPawn = Cast<AHeliosSuitPawn>(GetOwningPawn());
	if (!SuitPawn || !SuitPawn->GetFlightComponent())
	{
		return;
	}

	const FHeliosFlightTelemetry T = SuitPawn->GetFlightComponent()->GetLatestTelemetry();

	// 1. 3D world-space emitter force vectors & CoM torque arrow
	if (UWorld* World = GetWorld())
	{
		const FVector CoM = T.WorldPositionUE;
		DrawDebugSphere(World, CoM, 8.0f, 8, FColor::White, false, 0.0f, 0, 1.5f);

		for (const FHeliosEmitterState& Emitter : T.Emitters)
		{
			const FVector StartUE = CoM + T.Attitude.RotateVector(Emitter.LocalOffsetMeters * 100.0);
			const FVector ForceWorldDir = T.Attitude.RotateVector(Emitter.CommandedForceBodyN);
			const FVector EndUE = StartUE + ForceWorldDir * 0.015; // scaled for readability

			const FColor VecColor = Emitter.bMisfiring ? FColor::Red :
				(Emitter.Integrity < 0.6f ? FColor::Orange :
					(Emitter.Integrity < 0.9f ? FColor::Yellow : FColor::Green));

			DrawDebugDirectionalArrow(World, StartUE, EndUE, 12.0f, VecColor, false, 0.0f, 0, 2.0f);
		}

		if (T.NetTorqueBodyNm.Size() > 5.0)
		{
			const FVector TorqueEndUE = CoM + T.Attitude.RotateVector(T.NetTorqueBodyNm) * 0.08;
			DrawDebugDirectionalArrow(World, CoM, TorqueEndUE, 16.0f, FColor::Cyan, false, 0.0f, 0, 2.5f);
		}
	}

	// 2. Top-left readout panel
	const float X = 24.0f;
	float Y = 24.0f;
	const float LineH = 18.0f;
	DrawRect(FLinearColor(0.02f, 0.03f, 0.05f, 0.72f), X - 10.0f, Y - 10.0f, 640.0f, 245.0f);

	UFont* Font = GEngine ? GEngine->GetSmallFont() : nullptr;
	auto Line = [&](const FString& Text, const FLinearColor& Color = FLinearColor::White)
	{
		DrawText(Text, Color, X, Y, Font, 1.0f);
		Y += LineH;
	};

	Line(FString::Printf(TEXT("HELIOS TELEMETRY [F3]  |  MODE: %s  |  ASSIST: %s"),
		ModeToText(T.Mode), AssistToText(T.Assist)), FLinearColor(0.45f, 0.9f, 1.0f));
	Line(FString::Printf(TEXT("Speed: %6.1f m/s  |  Mach: %.3f  |  q: %7.0f Pa"),
		T.SpeedMS, T.MachNumber, T.DynamicPressurePa));
	Line(FString::Printf(TEXT("AGL:   %6.1f m    |  AoA:  %5.1f deg |  Substeps: %d"),
		T.AltitudeAGLMeters, T.AngleOfAttackDeg, T.PhysicsSubstepCount));
	Line(FString::Printf(TEXT("Atmo:  rho=%.3f kg/m3  T=%.1f K  RH=%.0f%%"),
		T.Atmosphere.AirDensityKgM3, T.Atmosphere.TemperatureK, T.Atmosphere.RelativeHumidity * 100.0f));
	Line(FString::Printf(TEXT("Power: %5.1f%%  |  Heat: %5.1f%%  |  Lockout: %s"),
		T.EnergyRatio * 100.0f, T.HeatRatio * 100.0f, T.bThermalLockout ? TEXT("ACTIVE") : TEXT("OK")),
		T.bThermalLockout ? FLinearColor::Red : (T.bThermalWarning ? FLinearColor(1.0f, 0.6f, 0.1f) : FLinearColor::Green));
	Line(FString::Printf(TEXT("Gates: VaporCone=%s  |  ShockDiamonds=%s  |  NPR=%.2f"),
		T.bVaporConeActive ? TEXT("ON") : TEXT("OFF"),
		T.bShockDiamondsActive ? TEXT("ON") : TEXT("OFF"),
		T.NozzlePressureRatio),
		(T.bVaporConeActive || T.bShockDiamondsActive) ? FLinearColor(0.95f, 0.85f, 0.25f) : FLinearColor(0.7f, 0.7f, 0.7f));

	// Per-emitter integrity compact row
	FString IntegrityLine = TEXT("Emitters: ");
	for (const FHeliosEmitterState& E : T.Emitters)
	{
		IntegrityLine += FString::Printf(TEXT("[%d:%3.0f%%%s] "),
			static_cast<int32>(E.Id), E.Integrity * 100.0f, E.bMisfiring ? TEXT("!") : TEXT(""));
	}
	Line(IntegrityLine, FLinearColor(0.85f, 0.85f, 0.85f));

	Line(TEXT("Keys: WASD/Mouse | Space/Ctrl | Shift=Cruise | F=Overdrive | Q/E=Roll | Tab=Assist | T=Dmg LFoot | R=Repair | 1-4=Zones"), FLinearColor(0.65f, 0.78f, 0.88f));
	const float GraphX = X;
	const float GraphY = Y + 8.0f;
	const float GraphW = 360.0f;
	const float GraphH = 54.0f;
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), GraphX, GraphY, GraphW, GraphH);

	// 16.6 ms reference line (60 FPS target)
	const float Ref60Y = GraphY + GraphH - FMath::Clamp(16.67f / 33.33f, 0.0f, 1.0f) * GraphH;
	DrawLine(GraphX, Ref60Y, GraphX + GraphW, Ref60Y, FLinearColor(0.2f, 0.85f, 0.35f, 0.5f), 1.0f);

	for (int32 i = 1; i < FrameHistorySize; ++i)
	{
		const int32 PrevIdx = (HistoryWriteIdx + i - 1) % FrameHistorySize;
		const int32 CurrIdx = (HistoryWriteIdx + i) % FrameHistorySize;
		const float X0 = GraphX + (static_cast<float>(i - 1) / (FrameHistorySize - 1)) * GraphW;
		const float X1 = GraphX + (static_cast<float>(i) / (FrameHistorySize - 1)) * GraphW;
		const float Y0 = GraphY + GraphH - FMath::Clamp(FrameTimeHistoryMs[PrevIdx] / 33.33f, 0.0f, 1.0f) * GraphH;
		const float Y1 = GraphY + GraphH - FMath::Clamp(FrameTimeHistoryMs[CurrIdx] / 33.33f, 0.0f, 1.0f) * GraphH;
		const FLinearColor SegColor = FrameTimeHistoryMs[CurrIdx] > 16.67f ? FLinearColor(1.0f, 0.4f, 0.1f) : FLinearColor(0.3f, 0.9f, 1.0f);
		DrawLine(X0, Y0, X1, Y1, SegColor, 1.5f);
	}
}
