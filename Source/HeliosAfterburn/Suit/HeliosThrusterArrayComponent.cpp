#include "Suit/HeliosThrusterArrayComponent.h"
#include "Suit/HeliosSuitDataAsset.h"

UHeliosThrusterArrayComponent::UHeliosThrusterArrayComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UHeliosThrusterArrayComponent::InitializeFromSuitData(const UHeliosSuitDataAsset* SuitData)
{
	FScopeLock Lock(&EmitterMutex);
	CachedSpecs.Reset();
	EmitterStates.Reset();
	SimTimeSec = 0.0;

	if (!SuitData)
	{
		return;
	}

	CachedSpecs = SuitData->EmitterSpecs;
	for (const FHeliosEmitterSpec& Spec : CachedSpecs)
	{
		FHeliosEmitterState State;
		State.Id = Spec.Id;
		State.LocalOffsetMeters = Spec.LocalOffsetMeters;
		State.Integrity = 1.0f;
		State.NozzleTempC = 25.0f;
		State.Throttle = 0.0f;
		State.bMisfiring = false;
		EmitterStates.Add(State);
	}
}

int32 UHeliosThrusterArrayComponent::FindEmitterIndexLocked(EHeliosEmitterId EmitterId) const
{
	for (int32 i = 0; i < EmitterStates.Num(); ++i)
	{
		if (EmitterStates[i].Id == EmitterId)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

EHeliosEmitterId UHeliosThrusterArrayComponent::FindClosestEmitter(const FVector& LocalPointMeters) const
{
	FScopeLock Lock(&EmitterMutex);
	EHeliosEmitterId ClosestId = EHeliosEmitterId::LFoot;
	double BestDistSq = TNumericLimits<double>::Max();
	for (const FHeliosEmitterState& State : EmitterStates)
	{
		const double DistSq = FVector::DistSquared(State.LocalOffsetMeters, LocalPointMeters);
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			ClosestId = State.Id;
		}
	}
	return ClosestId;
}

void UHeliosThrusterArrayComponent::InjectEmitterDamage(EHeliosEmitterId EmitterId, float DamageAmount)
{
	FScopeLock Lock(&EmitterMutex);
	const int32 Idx = FindEmitterIndexLocked(EmitterId);
	if (Idx != INDEX_NONE)
	{
		EmitterStates[Idx].Integrity = FMath::Clamp(EmitterStates[Idx].Integrity - FMath::Abs(DamageAmount), 0.0f, 1.0f);
	}
}

void UHeliosThrusterArrayComponent::RepairAllEmitters()
{
	FScopeLock Lock(&EmitterMutex);
	for (FHeliosEmitterState& State : EmitterStates)
	{
		State.Integrity = 1.0f;
		State.bMisfiring = false;
		State.NozzleTempC = 25.0f;
	}
}

float UHeliosThrusterArrayComponent::GetEmitterIntegrity(EHeliosEmitterId EmitterId) const
{
	FScopeLock Lock(&EmitterMutex);
	const int32 Idx = FindEmitterIndexLocked(EmitterId);
	return Idx != INDEX_NONE ? EmitterStates[Idx].Integrity : 0.0f;
}

TArray<FHeliosEmitterState> UHeliosThrusterArrayComponent::GetEmitterStates() const
{
	FScopeLock Lock(&EmitterMutex);
	return EmitterStates;
}

void UHeliosThrusterArrayComponent::SolveAndAccumulate(
	EHeliosFlightMode Mode,
	EHeliosAssistLevel AssistLevel,
	const FQuat& BodyAttitude,
	const FVector& DesiredForceBodyN,
	const FVector& DesiredTorqueBodyNm,
	float AmbientTempC,
	float PowerScale,
	float FixedDt,
	FVector& OutNetForceBodyN,
	FVector& OutNetTorqueBodyNm,
	float& OutPowerUnitsPerS,
	float& OutDownwardThrustFactor)
{
	FScopeLock Lock(&EmitterMutex);

	OutNetForceBodyN = FVector::ZeroVector;
	OutNetTorqueBodyNm = FVector::ZeroVector;
	OutPowerUnitsPerS = 0.0f;
	OutDownwardThrustFactor = 0.0f;

	if (CachedSpecs.Num() == 0 || EmitterStates.Num() != CachedSpecs.Num())
	{
		return;
	}

	SimTimeSec += FixedDt;

	if (Mode == EHeliosFlightMode::Grounded || Mode == EHeliosFlightMode::CrashSlide)
	{
		for (FHeliosEmitterState& State : EmitterStates)
		{
			State.Throttle = 0.0f;
			State.CommandedForceBodyN = FVector::ZeroVector;
			State.bMisfiring = false;
			State.NozzleTempC = FMath::FInterpTo(State.NozzleTempC, AmbientTempC, FixedDt, 0.35f);
		}
		return;
	}

	const float ClampedPowerScale = FMath::Clamp(PowerScale, 0.0f, 1.0f);

	// Mode-accurate thrust allocation:
	//   Precision: Hands & feet share lift/strafe symmetrically (dorsal off).
	//   Cruise:    Feet carry primary propulsion, hands supply trim (dorsal off).
	//   Overdrive: Dorsal booster carries primary forward thrust (so throttle reaches 0.9-1.0
	//              and shock diamonds fire properly), hands tuck cleanly, feet handle trim/lift.
	double DorsalMaxN = 26000.0;
	for (const FHeliosEmitterSpec& Spec : CachedSpecs)
	{
		if (Spec.Id == EHeliosEmitterId::DorsalBooster)
		{
			DorsalMaxN = Spec.MaxThrustN;
			break;
		}
	}

	auto ComputeNominalForce = [&](int32 Idx) -> FVector
	{
		const FHeliosEmitterSpec& Spec = CachedSpecs[Idx];
		if (Mode == EHeliosFlightMode::Overdrive)
		{
			if (Spec.Id == EHeliosEmitterId::DorsalBooster)
			{
				const double FwdThrust = FMath::Max(0.0, DesiredForceBodyN.X);
				return FVector(FMath::Min(FwdThrust, static_cast<double>(Spec.MaxThrustN)), 0.0, 0.0);
			}
			if (Spec.Id == EHeliosEmitterId::LFoot || Spec.Id == EHeliosEmitterId::RFoot)
			{
				// Residual forward thrust beyond dorsal + lateral/vertical trim shared across both feet
				const double ResidualX = FMath::Max(0.0, DesiredForceBodyN.X - DorsalMaxN) * 0.5;
				const double BackX = FMath::Min(0.0, DesiredForceBodyN.X) * 0.5;
				return FVector(ResidualX + BackX, DesiredForceBodyN.Y * 0.5, DesiredForceBodyN.Z * 0.5);
			}
			return FVector::ZeroVector; // Hands tucked in Overdrive spear posture
		}

		if (Spec.Id == EHeliosEmitterId::DorsalBooster)
		{
			return FVector::ZeroVector;
		}

		const bool bIsHand = (Spec.Id == EHeliosEmitterId::LHand || Spec.Id == EHeliosEmitterId::RHand);
		const double Weight = (Mode == EHeliosFlightMode::Precision)
			? (bIsHand ? 0.175 : 0.325)  // Sums to 1.0 (0.35 hands + 0.65 feet)
			: (bIsHand ? 0.125 : 0.375); // Sums to 1.0 (0.25 hands + 0.75 feet)
		return DesiredForceBodyN * Weight;
	};

	double TotalActiveMaxN = 0.0;
	double TotalWorldUpThrustN = 0.0;

	FVector NominalTorqueNm = FVector::ZeroVector;
	FVector ActualTorqueNm = FVector::ZeroVector;

	for (int32 i = 0; i < EmitterStates.Num(); ++i)
	{
		FHeliosEmitterState& State = EmitterStates[i];
		const FHeliosEmitterSpec& Spec = CachedSpecs[i];

		const FVector NominalForceN = ComputeNominalForce(i);
		const bool bActive = NominalForceN.SizeSquared() > 1.0;

		if (!bActive)
		{
			State.Throttle = 0.0f;
			State.CommandedForceBodyN = FVector::ZeroVector;
			State.bMisfiring = false;
			State.NozzleTempC = FMath::FInterpTo(State.NozzleTempC, AmbientTempC, FixedDt, 0.45f);
			continue;
		}

		// Deterministic misfire stutter when damaged below 60% integrity
		float IntegrityFactor = State.Integrity;
		bool bMisfireNow = false;
		if (State.Integrity < 0.6f && NominalForceN.Size() > 100.0)
		{
			const double Phase = SimTimeSec * (11.0 + static_cast<double>(i) * 3.7);
			const double Sputter = FMath::Sin(Phase) * FMath::Cos(Phase * 0.43);
			if (Sputter < -0.35)
			{
				bMisfireNow = true;
				IntegrityFactor *= FMath::Clamp(0.45f + State.Integrity * 0.5f, 0.1f, 1.0f);
			}
		}

		FVector ActualForceN = NominalForceN;
		// Apply proportional damage loss + power brownout clamp
		const float EffectiveMaxN = Spec.MaxThrustN * IntegrityFactor * ClampedPowerScale;
		if (State.Integrity < 0.999f || bMisfireNow)
		{
			ActualForceN *= static_cast<double>(IntegrityFactor);
		}

		const double ActualMag = ActualForceN.Size();
		if (ActualMag > EffectiveMaxN && ActualMag > KINDA_SMALL_NUMBER)
		{
			ActualForceN *= (EffectiveMaxN / ActualMag);
		}

		State.CommandedForceBodyN = ActualForceN;
		State.Throttle = Spec.MaxThrustN > KINDA_SMALL_NUMBER
			? FMath::Clamp(static_cast<float>(ActualForceN.Size()) / Spec.MaxThrustN, 0.0f, 1.0f)
			: 0.0f;
		State.bMisfiring = bMisfireNow;

		// Physical nozzle collar temperature evolution
		const float TargetTempC = AmbientTempC + State.Throttle * Spec.NozzleHeatRateCPerS * (bMisfireNow ? 1.25f : 1.0f) * 2.6f;
		State.NozzleTempC = FMath::FInterpTo(State.NozzleTempC, TargetTempC, FixedDt, State.Throttle > 0.05f ? 0.9f : 0.35f);

		OutNetForceBodyN += ActualForceN;

		// Baseline-subtracted damage torque:
		// Nominal gimbal assumes a healthy suit can vector cleanly through CoM;
		// only the lost/misfiring delta produces uncommanded drift torque.
		const FVector NominalPair = FVector::CrossProduct(State.LocalOffsetMeters, NominalForceN);
		const FVector ActualPair = FVector::CrossProduct(State.LocalOffsetMeters, ActualForceN);
		NominalTorqueNm += NominalPair;
		ActualTorqueNm += ActualPair;

		// Dorsal booster adds slight pitch torque when degraded due to misalignment
		if (Spec.Id == EHeliosEmitterId::DorsalBooster && State.Integrity < 0.85f)
		{
			const double MisalignScale = (1.0 - State.Integrity) * 0.04;
			ActualTorqueNm.Y += ActualForceN.X * MisalignScale;
		}

		OutPowerUnitsPerS += (static_cast<float>(ActualForceN.Size()) * 0.001f) * Spec.PowerUnitsPerKN;

		if (Spec.Id != EHeliosEmitterId::DorsalBooster)
		{
			TotalActiveMaxN += Spec.MaxThrustN;
			// Measure true world-vertical thrust component for ground-effect downwash
			const FVector WorldForceN = BodyAttitude.RotateVector(ActualForceN);
			TotalWorldUpThrustN += FMath::Max(0.0, WorldForceN.Z);
		}
	}

	const FVector DamageDeltaTorqueNm = ActualTorqueNm - NominalTorqueNm;

	// Auto-trim cancels unwanted damage-induced torque (Full: 80%, Sport: 35%, Manual: 0%).
	const float AutoTrimFraction = (AssistLevel == EHeliosAssistLevel::Full) ? 0.80f :
		(AssistLevel == EHeliosAssistLevel::Sport ? 0.35f : 0.0f);
	const FVector AutoTrimTorqueNm = -DamageDeltaTorqueNm * AutoTrimFraction;

	OutNetTorqueBodyNm = DesiredTorqueBodyNm + DamageDeltaTorqueNm + AutoTrimTorqueNm;

	if (AutoTrimFraction > 0.0f)
	{
		OutPowerUnitsPerS += static_cast<float>(AutoTrimTorqueNm.Size()) * 0.0025f;
	}

	OutDownwardThrustFactor = TotalActiveMaxN > KINDA_SMALL_NUMBER
		? FMath::Clamp(static_cast<float>(TotalWorldUpThrustN / (TotalActiveMaxN * 0.25)), 0.0f, 1.0f)
		: 0.0f;
}
