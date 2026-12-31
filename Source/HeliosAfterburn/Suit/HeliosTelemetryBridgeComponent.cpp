#include "Suit/HeliosTelemetryBridgeComponent.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "NiagaraComponent.h"
#include "Components/WorldPartitionStreamingSourceComponent.h"
#include "Engine/World.h"

UHeliosTelemetryBridgeComponent::UHeliosTelemetryBridgeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UHeliosTelemetryBridgeComponent::BindStreamingSource(UWorldPartitionStreamingSourceComponent* InStreamingSource)
{
	StreamingSource = InStreamingSource;
}

void UHeliosTelemetryBridgeComponent::PushTelemetry(const FHeliosFlightTelemetry& Telemetry)
{
	// 1. Push global suit scalars to MPC_HeliosSuit
	if (SuitMPC)
	{
		if (UWorld* World = GetWorld())
		{
			if (UMaterialParameterCollectionInstance* MPC = World->GetParameterCollectionInstance(SuitMPC))
			{
				MPC->SetScalarParameterValue(TEXT("HeatRatio"), Telemetry.HeatRatio);
				MPC->SetScalarParameterValue(TEXT("EnergyRatio"), Telemetry.EnergyRatio);
				MPC->SetScalarParameterValue(TEXT("MachNumber"), Telemetry.MachNumber);
				MPC->SetScalarParameterValue(TEXT("NozzlePressureRatio"), Telemetry.NozzlePressureRatio);
				MPC->SetScalarParameterValue(TEXT("VaporConeActive"), Telemetry.bVaporConeActive ? 1.0f : 0.0f);
				MPC->SetScalarParameterValue(TEXT("ShockDiamondsActive"), Telemetry.bShockDiamondsActive ? 1.0f : 0.0f);

				// Per-emitter normalized nozzle glow (0..1 above 120 C)
				for (const FHeliosEmitterState& Emitter : Telemetry.Emitters)
				{
					const float Glow = FMath::Clamp((Emitter.NozzleTempC - 120.0f) / 480.0f, 0.0f, 1.0f);
					switch (Emitter.Id)
					{
					case EHeliosEmitterId::LHand:         MPC->SetScalarParameterValue(TEXT("NozzleGlow_LHand"), Glow); break;
					case EHeliosEmitterId::RHand:         MPC->SetScalarParameterValue(TEXT("NozzleGlow_RHand"), Glow); break;
					case EHeliosEmitterId::LFoot:         MPC->SetScalarParameterValue(TEXT("NozzleGlow_LFoot"), Glow); break;
					case EHeliosEmitterId::RFoot:         MPC->SetScalarParameterValue(TEXT("NozzleGlow_RFoot"), Glow); break;
					case EHeliosEmitterId::DorsalBooster: MPC->SetScalarParameterValue(TEXT("NozzleGlow_Dorsal"), Glow); break;
					default: break;
					}
				}
			}
		}
	}

	// 2. Drive gated Niagara systems directly from snapshot
	if (ShockDiamondsVFX)
	{
		if (Telemetry.bShockDiamondsActive && !ShockDiamondsVFX->IsActive())
		{
			ShockDiamondsVFX->Activate(true);
		}
		else if (!Telemetry.bShockDiamondsActive && ShockDiamondsVFX->IsActive())
		{
			ShockDiamondsVFX->Deactivate();
		}
		ShockDiamondsVFX->SetVariableFloat(TEXT("NozzlePressureRatio"), Telemetry.NozzlePressureRatio);
	}

	if (VaporConeVFX)
	{
		if (Telemetry.bVaporConeActive && !VaporConeVFX->IsActive())
		{
			VaporConeVFX->Activate(true);
		}
		else if (!Telemetry.bVaporConeActive && VaporConeVFX->IsActive())
		{
			VaporConeVFX->Deactivate();
		}
		VaporConeVFX->SetVariableFloat(TEXT("MachNumber"), Telemetry.MachNumber);
		VaporConeVFX->SetVariableFloat(TEXT("RelativeHumidity"), Telemetry.Atmosphere.RelativeHumidity);
	}

	if (DownwashVFX)
	{
		const bool bDownwashOn = (Telemetry.AltitudeAGLMeters < 18.0f && Telemetry.DownwardThrustFactor > 0.2f);
		if (bDownwashOn && !DownwashVFX->IsActive())
		{
			DownwashVFX->Activate(true);
		}
		else if (!bDownwashOn && DownwashVFX->IsActive())
		{
			DownwashVFX->Deactivate();
		}
		const float Proximity = FMath::Clamp(1.0f - (Telemetry.AltitudeAGLMeters / 18.0f), 0.0f, 1.0f);
		DownwashVFX->SetVariableFloat(TEXT("Intensity"), Proximity * Proximity * Telemetry.DownwardThrustFactor);
		DownwashVFX->SetVariableInt(TEXT("SurfaceKind"), static_cast<int32>(Telemetry.GroundSurface));
	}

	// 3. Project velocity-biased World Partition streaming shape ahead of flight path
	//    (UWorldPartitionStreamingSourceComponent derives from UActorComponent, so offset via Shapes)
	if (StreamingSource)
	{
		const double SpeedMS = Telemetry.SpeedMS;
		const FVector VelDirWorld = SpeedMS > 2.0 ? Telemetry.LinearVelocityMS.GetSafeNormal() : FVector::ZeroVector;
		const double BiasMeters = FMath::Min(SpeedMS * static_cast<double>(StreamingLookaheadSec), static_cast<double>(MaxStreamingBiasMeters));
		const FVector LocalOffsetUE = Telemetry.Attitude.UnrotateVector(VelDirWorld * (BiasMeters * 100.0));

		FStreamingSourceShape ForwardShape;
		ForwardShape.bUseGridLoadingRange = true;
		ForwardShape.LoadingRangeScale = 1.0f;
		ForwardShape.Location = LocalOffsetUE;

		StreamingSource->Shapes.Reset(1);
		StreamingSource->Shapes.Add(ForwardShape);
	}
}
