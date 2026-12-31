#include "Suit/HeliosFlightComponent.h"
#include "Suit/HeliosSuitDataAsset.h"
#include "Suit/HeliosThrusterArrayComponent.h"
#include "Suit/HeliosSuitSystemsComponent.h"
#include "Suit/HeliosCollisionAssistComponent.h"
#include "Components/PrimitiveComponent.h"
#include "PhysicsEngine/BodyInstance.h"
#include "Engine/World.h"

namespace
{
	constexpr double GravityMS2 = 9.80665;
	constexpr double SeaLevelPressurePa = 101325.0;
	constexpr double MaxSubstepSafeSpeedMS = 520.0;
}

UHeliosFlightComponent::UHeliosFlightComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	CustomPhysicsDelegate.BindUObject(this, &UHeliosFlightComponent::OnCustomPhysics);
}

void UHeliosFlightComponent::BindSimulationDependencies(
	UPrimitiveComponent* InBodyPrimitive,
	const UHeliosSuitDataAsset* InSuitData,
	UHeliosThrusterArrayComponent* InThrusters,
	UHeliosSuitSystemsComponent* InSystems,
	UHeliosCollisionAssistComponent* InCollisionAssist)
{
	BodyPrimitive = InBodyPrimitive;
	ThrusterArray = InThrusters;
	SystemsComp = InSystems;
	CollisionAssist = InCollisionAssist;

	if (UWorld* World = GetWorld())
	{
		AeroSubsystem = World->GetSubsystem<UHeliosAeroAtmosphereSubsystem>();
	}

	if (InSuitData)
	{
		FScopeLock Lock(&SimMutex);
		ParamsSnapshot.SuitMassKg = InSuitData->SuitMassKg;
		ParamsSnapshot.CdA_Precision = InSuitData->CdA_Precision;
		ParamsSnapshot.CdA_Cruise = InSuitData->CdA_Cruise;
		ParamsSnapshot.CdA_Overdrive = InSuitData->CdA_Overdrive;
		ParamsSnapshot.PrecisionMaxSpeedMS = InSuitData->PrecisionMaxSpeedMS;
		ParamsSnapshot.CruiseTargetAccelN = InSuitData->CruiseTargetAccelN;
		ParamsSnapshot.OverdriveMaxThrustN = InSuitData->OverdriveMaxThrustN;
		ParamsSnapshot.CruiseEntryHoldSec = InSuitData->CruiseEntryHoldSec;
		ParamsSnapshot.CruiseExitSpeedMS = InSuitData->CruiseExitSpeedMS;
		ParamsSnapshot.OverdriveMinEnergyRatio = InSuitData->OverdriveMinEnergyRatio;
		ParamsSnapshot.OverdriveExitEnergyRatio = InSuitData->OverdriveExitEnergyRatio;
		ParamsSnapshot.OverdriveMaxEntryHeatRatio = InSuitData->OverdriveMaxEntryHeatRatio;
		ParamsSnapshot.QuickDodgeImpulseNS = InSuitData->QuickDodgeImpulseNS;
		ParamsSnapshot.Kp_Precision = InSuitData->Kp_Precision;
		ParamsSnapshot.Kd_Precision = InSuitData->Kd_Precision;
		ParamsSnapshot.Kp_Cruise = InSuitData->Kp_Cruise;
		ParamsSnapshot.Kd_Cruise = InSuitData->Kd_Cruise;
		ParamsSnapshot.Kp_Overdrive = InSuitData->Kp_Overdrive;
		ParamsSnapshot.Kd_Overdrive = InSuitData->Kd_Overdrive;
		ParamsSnapshot.Ki_Attitude = InSuitData->Ki_Attitude;
		ParamsSnapshot.HoverVerticalKp = InSuitData->HoverVerticalKp;
		ParamsSnapshot.HoverVerticalKd = InSuitData->HoverVerticalKd;
	}

	if (BodyPrimitive && InSuitData)
	{
		if (FBodyInstance* BI = BodyPrimitive->GetBodyInstance())
		{
			BI->SetMassOverride(InSuitData->SuitMassKg, true);
			BI->SetLinearDamping(0.0f);   // All drag is applied explicitly using altitude air density
			BI->SetAngularDamping(0.0f);  // All rotational damping is applied explicitly by PID/aero
			BI->UpdateMassProperties();
		}
	}

	if (ThrusterArray && InSuitData)
	{
		ThrusterArray->InitializeFromSuitData(InSuitData);
	}
	if (SystemsComp && InSuitData)
	{
		SystemsComp->InitializeFromSuitData(InSuitData);
	}
	if (AeroSubsystem)
	{
		FScopeLock Lock(&SimMutex);
		AtmoSnapshot = AeroSubsystem->CaptureSnapshot();
	}
}

void UHeliosFlightComponent::SetFlightInput(const FHeliosFlightInputState& InInput)
{
	FScopeLock Lock(&SimMutex);
	const FVector SavedDodge = InputState.PendingDodgeDirWorld;
	InputState = InInput;
	if (!SavedDodge.IsNearlyZero())
	{
		InputState.PendingDodgeDirWorld = SavedDodge;
	}
}

void UHeliosFlightComponent::QueueQuickDodge(const FVector& WorldDirection)
{
	if (!WorldDirection.IsNearlyZero() && SystemsComp && SystemsComp->TryConsumeBurstEnergy(18.0f))
	{
		FScopeLock Lock(&SimMutex);
		InputState.PendingDodgeDirWorld = WorldDirection.GetSafeNormal();
	}
}

void UHeliosFlightComponent::CycleAssistLevel()
{
	FScopeLock Lock(&SimMutex);
	switch (AssistLevel)
	{
	case EHeliosAssistLevel::Full:   AssistLevel = EHeliosAssistLevel::Sport; break;
	case EHeliosAssistLevel::Sport:  AssistLevel = EHeliosAssistLevel::Manual; break;
	case EHeliosAssistLevel::Manual: AssistLevel = EHeliosAssistLevel::Full; break;
	}
}

void UHeliosFlightComponent::SetAssistLevel(EHeliosAssistLevel NewLevel)
{
	FScopeLock Lock(&SimMutex);
	AssistLevel = NewLevel;
}

void UHeliosFlightComponent::NotifyTeleported(EHeliosFlightMode ResetMode)
{
	FScopeLock Lock(&SimMutex);
	CurrentMode = ResetMode;
	AttitudeIntegralErr = FVector::ZeroVector;
	bHasHoverTarget = false;
	ManualRollAngleAccumRad = 0.0f;
	CruiseHoldTimerSec = 0.0f;
	CrashSlideTimerSec = 0.0f;
	InputState.PendingDodgeDirWorld = FVector::ZeroVector;
	bSonicBoomArmed = true;
}

FHeliosFlightTelemetry UHeliosFlightComponent::GetLatestTelemetry() const
{
	FScopeLock Lock(&SimMutex);
	return LatestTelemetry;
}

EHeliosFlightMode UHeliosFlightComponent::GetFlightMode() const
{
	FScopeLock Lock(&SimMutex);
	return CurrentMode;
}

void UHeliosFlightComponent::HandlePhysicsHit(const FVector& HitNormalWorld, float NormalSpeedMS, const FVector& ImpactPointWorld)
{
	if (!BodyPrimitive)
	{
		return;
	}

	const FVector VelMS = BodyPrimitive->GetPhysicsLinearVelocity() * 0.01;
	const double SpeedMS = VelMS.Size();
	if (SpeedMS < 4.0)
	{
		FScopeLock Lock(&SimMutex);
		if (CurrentMode == EHeliosFlightMode::Precision && HitNormalWorld.Z > 0.7 && NormalSpeedMS < 6.0f && InputState.DescendBrake > 0.4f)
		{
			CurrentMode = EHeliosFlightMode::Grounded;
		}
		return;
	}

	// Measure incidence angle between incoming velocity and surface tangent
	const double DotIntoSurface = FMath::Clamp(FVector::DotProduct(-VelMS.GetSafeNormal(), HitNormalWorld.GetSafeNormal()), 0.0, 1.0);
	const double AngleFromTangentDeg = FMath::RadiansToDegrees(FMath::Asin(DotIntoSurface));
	const bool bHardCrash = (AngleFromTangentDeg >= 35.0 && NormalSpeedMS > 22.0f);

	bool bApplyDamage = false;
	if (bHardCrash)
	{
		{
			FScopeLock Lock(&SimMutex);
			if (ImpactDamageCooldownSec <= 0.0f)
			{
				ImpactDamageCooldownSec = 0.30f; // Prevent multi-frame wall-scrape damage spam
				bApplyDamage = true;
			}
			CurrentMode = EHeliosFlightMode::CrashSlide;
			CrashSlideTimerSec = FMath::Clamp(0.35f + NormalSpeedMS * 0.015f, 0.35f, 1.25f);
		}
		if (bApplyDamage && ThrusterArray)
		{
			const FVector LocalHit = BodyPrimitive->GetComponentTransform().InverseTransformPosition(ImpactPointWorld) * 0.01;
			const EHeliosEmitterId ClosestId = ThrusterArray->FindClosestEmitter(LocalHit);
			ThrusterArray->InjectEmitterDamage(ClosestId, FMath::Clamp(NormalSpeedMS * 0.008f, 0.08f, 0.45f));
		}
	}
	else
	{
		// Shallow glance: deflect smoothly along the wall tangent and preserve momentum
		const FVector TangentVel = FVector::VectorPlaneProject(VelMS, HitNormalWorld.GetSafeNormal());
		BodyPrimitive->SetPhysicsLinearVelocity(TangentVel * 0.92 * 100.0);
	}

	OnSuitImpact.Broadcast(NormalSpeedMS, bHardCrash);
}

void UHeliosFlightComponent::QueueCustomPhysicsStep(float GameDeltaTime)
{
	// Capture latest Game-Thread snapshots safely before queuing physics substep
	EHeliosFlightMode ModeToBroadcast = EHeliosFlightMode::Precision;
	bool bEmitModeChanged = false;
	bool bEmitBoom = false;
	float BoomMach = 1.0f;

	const FHeliosAtmosphereModelSnapshot NewAtmo = AeroSubsystem ? AeroSubsystem->CaptureSnapshot() : FHeliosAtmosphereModelSnapshot();
	const FHeliosCollisionProbeResult NewProbe = CollisionAssist ? CollisionAssist->GetLatestProbe() : FHeliosCollisionProbeResult();

	{
		FScopeLock Lock(&SimMutex);
		AtmoSnapshot = NewAtmo;
		ProbeSnapshot = NewProbe;
		ImpactDamageCooldownSec = FMath::Max(0.0f, ImpactDamageCooldownSec - GameDeltaTime);

		if (LastBroadcastMode != CurrentMode)
		{
			LastBroadcastMode = CurrentMode;
			ModeToBroadcast = CurrentMode;
			bEmitModeChanged = true;
		}
		if (bPendingSonicBoom)
		{
			bPendingSonicBoom = false;
			bEmitBoom = true;
			BoomMach = PendingSonicBoomMach;
		}
		FrameSubstepCounter = 0;
	}

	if (bEmitModeChanged)
	{
		OnModeChanged.Broadcast(ModeToBroadcast);
	}
	if (bEmitBoom)
	{
		OnSonicBoomTriggered.Broadcast(BoomMach);
	}

	if (!BodyPrimitive)
	{
		return;
	}

	// Dynamic CCD toggle to eliminate supersonic tunneling above 40 m/s
	const double SpeedMS = BodyPrimitive->GetPhysicsLinearVelocity().Size() * 0.01;
	if (FBodyInstance* BI = BodyPrimitive->GetBodyInstance())
	{
		BI->SetUseCCD(SpeedMS > 40.0);
		BI->AddCustomPhysics(CustomPhysicsDelegate);
	}
}

FVector UHeliosFlightComponent::ComputeAttitudeErrorVector(const FQuat& Current, const FQuat& Target)
{
	FQuat QErr = Target * Current.Inverse();
	QErr.Normalize();

	// Shortest-arc hemisphere enforcement (prevents 360-degree flip across antipode)
	if (QErr.W < 0.0)
	{
		QErr = FQuat(-QErr.X, -QErr.Y, -QErr.Z, -QErr.W);
	}

	FVector Axis;
	double AngleRad = 0.0;
	QErr.ToAxisAndAngle(Axis, AngleRad);
	return Axis * AngleRad;
}

void UHeliosFlightComponent::UpdateFlightModeStateMachine(float FixedDt, float SpeedMS, const FHeliosFlightInputState& Input, const FHeliosCollisionProbeResult& Probe)
{
	if (!SystemsComp)
	{
		return;
	}

	const float EnergyRatio = SystemsComp->GetEnergyRatio();
	const float HeatRatio = SystemsComp->GetHeatRatio();
	const bool bLockedOut = SystemsComp->IsThermalLockout();

	switch (CurrentMode)
	{
	case EHeliosFlightMode::Grounded:
		if (Input.AscendThrottle > 0.15f)
		{
			CurrentMode = EHeliosFlightMode::Precision;
			bHasHoverTarget = false;
		}
		break;

	case EHeliosFlightMode::CrashSlide:
		CrashSlideTimerSec -= FixedDt;
		if (CrashSlideTimerSec <= 0.0f && (SpeedMS < 15.0f || Input.AscendThrottle > 0.35f))
		{
			CurrentMode = EHeliosFlightMode::Precision;
			bHasHoverTarget = false;
		}
		break;

	case EHeliosFlightMode::Precision:
		if (Probe.bGroundHit && Probe.AltitudeAGLMeters < 1.35f && Input.DescendBrake > 0.6f && SpeedMS < 5.0f)
		{
			CurrentMode = EHeliosFlightMode::Grounded;
			break;
		}
		if (Input.bCruiseRequested)
		{
			CruiseHoldTimerSec += FixedDt;
			if (CruiseHoldTimerSec >= ParamsSnapshot.CruiseEntryHoldSec)
			{
				CurrentMode = EHeliosFlightMode::Cruise;
				CruiseHoldTimerSec = 0.0f;
				bHasHoverTarget = false;
			}
		}
		else
		{
			CruiseHoldTimerSec = 0.0f;
		}
		break;

	case EHeliosFlightMode::Cruise:
		if (Input.bOverdriveHeld && !bLockedOut &&
			EnergyRatio > ParamsSnapshot.OverdriveMinEnergyRatio &&
			HeatRatio < ParamsSnapshot.OverdriveMaxEntryHeatRatio)
		{
			CurrentMode = EHeliosFlightMode::Overdrive;
			break;
		}
		if (!Input.bCruiseRequested && SpeedMS < ParamsSnapshot.CruiseExitSpeedMS)
		{
			CurrentMode = EHeliosFlightMode::Precision;
			bHasHoverTarget = false;
		}
		break;

	case EHeliosFlightMode::Overdrive:
		if (!Input.bOverdriveHeld || bLockedOut || EnergyRatio < ParamsSnapshot.OverdriveExitEnergyRatio)
		{
			CurrentMode = EHeliosFlightMode::Cruise;
		}
		break;
	}
}

FQuat UHeliosFlightComponent::ComputeTargetAttitude(const FQuat& CurrentQ, const FHeliosFlightInputState& Input, EHeliosAssistLevel Assist, float FixedDt)
{
	if (FMath::Abs(Input.RollTrim) > 0.05f)
	{
		ManualRollAngleAccumRad += Input.RollTrim * 2.8f * FixedDt;
	}
	else if (Assist == EHeliosAssistLevel::Full)
	{
		ManualRollAngleAccumRad = FMath::FInterpTo(ManualRollAngleAccumRad, 0.0f, FixedDt, 3.5f);
	}

	if (CurrentMode == EHeliosFlightMode::Precision || CurrentMode == EHeliosFlightMode::Grounded)
	{
		// Upright posture using quaternion composition (no Euler flip during turns)
		const FVector CamFwdFlat = FVector(Input.ControlRotation.GetForwardVector().X, Input.ControlRotation.GetForwardVector().Y, 0.0).GetSafeNormal(SMALL_NUMBER, FVector::ForwardVector);
		const FQuat YawQ = FRotationMatrix::MakeFromXZ(CamFwdFlat, FVector::UpVector).ToQuat();
		const FQuat PitchTilt(FVector::RightVector, FMath::DegreesToRadians(-Input.MovePlanar.X * 16.0));
		const FQuat RollTilt(FVector::ForwardVector, FMath::DegreesToRadians(Input.MovePlanar.Y * 18.0) + ManualRollAngleAccumRad);
		return (YawQ * PitchTilt * RollTilt).GetNormalized();
	}

	// Cruise / Overdrive: direct quaternion aim + coordinated bank around body forward axis
	// Supports full 360-degree vertical loops and inverted flight without Euler clamping.
	const FVector AimFwd = Input.ControlRotation.GetForwardVector().GetSafeNormal(SMALL_NUMBER, CurrentQ.GetForwardVector());
	const FVector AimUp = Input.ControlRotation.GetUpVector().GetSafeNormal(SMALL_NUMBER, CurrentQ.GetUpVector());
	const FQuat BaseQ = FRotationMatrix::MakeFromXZ(AimFwd, AimUp).ToQuat();

	const double MaxBankDeg = (CurrentMode == EHeliosFlightMode::Overdrive) ? 62.0 : 48.0;
	const double BankRad = FMath::DegreesToRadians(FMath::Clamp(Input.MovePlanar.Y * MaxBankDeg, -MaxBankDeg, MaxBankDeg)) + ManualRollAngleAccumRad;
	const FQuat BankQ(AimFwd, BankRad);
	return (BankQ * BaseQ).GetNormalized();
}

FVector UHeliosFlightComponent::ComputeDesiredForceBody(
	const FQuat& CurrentQ,
	double CurrentAltM,
	const FVector& VelMS,
	const FHeliosFlightInputState& Input,
	EHeliosAssistLevel Assist,
	const FHeliosCollisionProbeResult& Probe)
{
	if (CurrentMode == EHeliosFlightMode::Grounded || CurrentMode == EHeliosFlightMode::CrashSlide)
	{
		return FVector::ZeroVector;
	}

	const double MassKg = ParamsSnapshot.SuitMassKg;
	const FVector GravityCancelWorld(0.0, 0.0, MassKg * GravityMS2);
	FVector DesiredWorldN = FVector::ZeroVector;

	if (CurrentMode == EHeliosFlightMode::Precision)
	{
		// 1. Vertical hover channel computed FIRST (never starved by lateral strafing)
		const double VertInput = Input.AscendThrottle - Input.DescendBrake;
		double VertForceN = GravityCancelWorld.Z;

		if (FMath::Abs(VertInput) > 0.05)
		{
			bHasHoverTarget = false;
			VertForceN += VertInput * MassKg * 22.0;
		}
		else
		{
			if (!bHasHoverTarget)
			{
				HoverTargetAltitudeZ_M = CurrentAltM;
				bHasHoverTarget = true;
			}
			const double AltErr = HoverTargetAltitudeZ_M - CurrentAltM;
			VertForceN += AltErr * ParamsSnapshot.HoverVerticalKp - VelMS.Z * ParamsSnapshot.HoverVerticalKd;
		}

		// 2. Camera-relative planar strafe clamped so vertical lift retains priority
		const FVector CamFwdFlat = FVector(Input.ControlRotation.GetForwardVector().X, Input.ControlRotation.GetForwardVector().Y, 0.0).GetSafeNormal(SMALL_NUMBER, FVector::ForwardVector);
		const FVector CamRightFlat = FVector::CrossProduct(FVector::UpVector, CamFwdFlat).GetSafeNormal();
		const FVector TargetPlanarVelMS = (CamFwdFlat * Input.MovePlanar.X + CamRightFlat * Input.MovePlanar.Y) * ParamsSnapshot.PrecisionMaxSpeedMS;
		const FVector PlanarErr = TargetPlanarVelMS - FVector(VelMS.X, VelMS.Y, 0.0);

		const FVector RawPlanarN = PlanarErr * (MassKg * 2.4);
		const FVector ClampedPlanarN = RawPlanarN.GetClampedToMaxSize(14000.0);

		DesiredWorldN = FVector(ClampedPlanarN.X, ClampedPlanarN.Y, VertForceN);
	}
	else if (CurrentMode == EHeliosFlightMode::Cruise)
	{
		const double Throttle = FMath::Clamp(0.45 + Input.AscendThrottle * 0.75 + Input.MovePlanar.X * 0.45 - Input.DescendBrake * 0.95, -0.35, 1.35);
		DesiredWorldN = CurrentQ.GetForwardVector() * (ParamsSnapshot.CruiseTargetAccelN * Throttle) + GravityCancelWorld * 0.96;
	}
	else if (CurrentMode == EHeliosFlightMode::Overdrive)
	{
		const double Throttle = FMath::Clamp(1.0 - Input.DescendBrake * 0.85, 0.15, 1.0);
		DesiredWorldN = CurrentQ.GetForwardVector() * (ParamsSnapshot.OverdriveMaxThrustN * Throttle) + GravityCancelWorld;
	}

	if (!Probe.AvoidanceBiasWorld.IsNearlyZero() && Assist != EHeliosAssistLevel::Manual)
	{
		const float BiasGain = (Assist == EHeliosAssistLevel::Full) ? 14000.0f : 6000.0f;
		DesiredWorldN += Probe.AvoidanceBiasWorld * BiasGain;
	}

	return CurrentQ.UnrotateVector(DesiredWorldN);
}

FVector UHeliosFlightComponent::EvaluateAttitudePID(const FVector& ErrorWorldRad, const FVector& AngVelWorldRadS, EHeliosAssistLevel Assist, float FixedDt)
{
	float Kp = ParamsSnapshot.Kp_Precision;
	float Kd = ParamsSnapshot.Kd_Precision;
	if (CurrentMode == EHeliosFlightMode::Cruise)
	{
		Kp = ParamsSnapshot.Kp_Cruise;
		Kd = ParamsSnapshot.Kd_Cruise;
	}
	else if (CurrentMode == EHeliosFlightMode::Overdrive)
	{
		Kp = ParamsSnapshot.Kp_Overdrive;
		Kd = ParamsSnapshot.Kd_Overdrive;
	}

	const float AssistGain = (Assist == EHeliosAssistLevel::Full) ? 1.0f :
		(Assist == EHeliosAssistLevel::Sport ? 0.72f : 0.42f);

	AttitudeIntegralErr = (AttitudeIntegralErr + ErrorWorldRad * FixedDt).GetClampedToMaxSize(0.35);

	return (ErrorWorldRad * (Kp * AssistGain))
		+ (AttitudeIntegralErr * (ParamsSnapshot.Ki_Attitude * AssistGain))
		- (AngVelWorldRadS * (Kd * FMath::Lerp(0.65f, 1.0f, AssistGain)));
}

float UHeliosFlightComponent::ComputePostureCdA() const
{
	if (CurrentMode == EHeliosFlightMode::Overdrive) return ParamsSnapshot.CdA_Overdrive;
	if (CurrentMode == EHeliosFlightMode::Cruise)    return ParamsSnapshot.CdA_Cruise;
	return ParamsSnapshot.CdA_Precision;
}

void UHeliosFlightComponent::OnCustomPhysics(float FixedDt, FBodyInstance* BodyInst)
{
	if (!BodyInst || !ThrusterArray || !SystemsComp || FixedDt <= 0.0f)
	{
		return;
	}

	// Copy thread-safe snapshots under lock (never touch UObjects/UWorld inside this callback)
	FHeliosFlightInputState LocalInput;
	FHeliosAtmosphereModelSnapshot LocalAtmoModel;
	FHeliosCollisionProbeResult LocalProbe;
	EHeliosAssistLevel LocalAssist;
	{
		FScopeLock Lock(&SimMutex);
		LocalInput = InputState;
		InputState.PendingDodgeDirWorld = FVector::ZeroVector;
		LocalAtmoModel = AtmoSnapshot;
		LocalProbe = ProbeSnapshot;
		LocalAssist = AssistLevel;
		++FrameSubstepCounter;
	}

	const FTransform WorldXform = BodyInst->GetUnrealWorldTransform();
	const FVector WorldPosUE = WorldXform.GetLocation();
	const double CurrentAltM = WorldPosUE.Z * 0.01;
	const FQuat QCurrent = WorldXform.GetRotation().GetNormalized();
	const FVector VelMS = (BodyInst->GetUnrealWorldVelocity() * 0.01).GetClampedToMaxSize(MaxSubstepSafeSpeedMS);
	const FVector AngVelRadS = BodyInst->GetUnrealWorldAngularVelocityInRadians();

	const FHeliosAtmosphereSample Atmo = LocalAtmoModel.Evaluate(WorldPosUE);
	const FVector VRelMS = VelMS - Atmo.WindVelocityMS;
	const float AirspeedMS = static_cast<float>(VRelMS.Size());
	const float SpeedMS = static_cast<float>(VelMS.Size());
	const float Mach = Atmo.SpeedOfSoundMS > 1.0f ? AirspeedMS / Atmo.SpeedOfSoundMS : 0.0f;
	const float DynPressurePa = 0.5f * Atmo.AirDensityKgM3 * AirspeedMS * AirspeedMS;

	EHeliosFlightMode ModeNow;
	{
		FScopeLock Lock(&SimMutex);
		UpdateFlightModeStateMachine(FixedDt, SpeedMS, LocalInput, LocalProbe);
		ModeNow = CurrentMode;
	}

	const FQuat QTarget = ComputeTargetAttitude(QCurrent, LocalInput, LocalAssist, FixedDt);
	const FVector AttErrWorld = ComputeAttitudeErrorVector(QCurrent, QTarget);
	const FVector StabTorqueWorldNm = EvaluateAttitudePID(AttErrWorld, AngVelRadS, LocalAssist, FixedDt);
	const FVector DesiredForceBodyN = ComputeDesiredForceBody(QCurrent, CurrentAltM, VelMS, LocalInput, LocalAssist, LocalProbe);

	FVector NetForceBodyN = FVector::ZeroVector;
	FVector NetTorqueBodyNm = FVector::ZeroVector;
	float PowerUnitsPerS = 0.0f;
	float DownwardThrustFactor = 0.0f;

	const float AmbientTempC = Atmo.TemperatureK - 273.15f;
	ThrusterArray->SolveAndAccumulate(
		ModeNow,
		LocalAssist,
		QCurrent,
		DesiredForceBodyN,
		QCurrent.UnrotateVector(StabTorqueWorldNm),
		AmbientTempC,
		SystemsComp->GetAvailablePowerScale(),
		FixedDt,
		NetForceBodyN,
		NetTorqueBodyNm,
		PowerUnitsPerS,
		DownwardThrustFactor);

	SystemsComp->StepSystems(PowerUnitsPerS, Atmo.AirDensityKgM3, AirspeedMS, Atmo.TemperatureK, FixedDt);

	// Explicit altitude-aware aerodynamic drag: F_d = -0.5 * rho * CdA * |v_rel| * v_rel
	const float CdA = ComputePostureCdA();
	const FVector DragWorldN = -0.5 * static_cast<double>(Atmo.AirDensityKgM3) * static_cast<double>(CdA) * static_cast<double>(AirspeedMS) * VRelMS;

	if (!LocalInput.PendingDodgeDirWorld.IsNearlyZero())
	{
		const FVector ImpulseUE = LocalInput.PendingDodgeDirWorld * ParamsSnapshot.QuickDodgeImpulseNS * 100.0;
		BodyInst->AddImpulse(ImpulseUE, /*bVelChange=*/false);
	}

	// SI -> UE unit boundary conversion: N -> cm*kg/s^2 (*100), N*m -> cm^2*kg/s^2 (*10000)
	const FVector TotalForceUE = (QCurrent.RotateVector(NetForceBodyN) + DragWorldN) * 100.0;
	const FVector TotalTorqueUE = QCurrent.RotateVector(NetTorqueBodyNm) * 10000.0;

	if (!TotalForceUE.ContainsNaN())
	{
		BodyInst->AddForce(TotalForceUE, /*bAllowSubstepping=*/false, /*bAccelChange=*/false);
	}
	if (!TotalTorqueUE.ContainsNaN())
	{
		BodyInst->AddTorqueInRadians(TotalTorqueUE, /*bAllowSubstepping=*/false, /*bAccelChange=*/false);
	}

	// --- Condition-gated physical VFX flags ---
	const TArray<FHeliosEmitterState> EmittersCopy = ThrusterArray->GetEmitterStates();
	float DorsalThrottle = 0.0f;
	for (const FHeliosEmitterState& Emitter : EmittersCopy)
	{
		if (Emitter.Id == EHeliosEmitterId::DorsalBooster)
		{
			DorsalThrottle = Emitter.Throttle;
			break;
		}
	}

	const float NozzleExitPressurePa = static_cast<float>(SeaLevelPressurePa) * FMath::Lerp(0.85f, 1.55f, DorsalThrottle);
	const float NozzlePressureRatio = Atmo.PressurePa > 100.0f ? NozzleExitPressurePa / Atmo.PressurePa : 1.0f;

	const bool bShockDiamondsActive = (ModeNow == EHeliosFlightMode::Overdrive &&
		DorsalThrottle > 0.85f &&
		FMath::Abs(NozzlePressureRatio - 1.0f) > 0.18f);

	const bool bVaporConeActive = (Mach >= 0.95f && Mach <= 1.06f &&
		Atmo.RelativeHumidity >= 0.55f &&
		Atmo.TemperatureK <= 298.0f);

	// Rising-edge sonic boom trigger with hysteresis reset below M 0.94
	if (bSonicBoomArmed && Mach >= 1.0f)
	{
		bSonicBoomArmed = false;
		FScopeLock Lock(&SimMutex);
		bPendingSonicBoom = true;
		PendingSonicBoomMach = Mach;
	}
	else if (!bSonicBoomArmed && Mach < 0.94f)
	{
		bSonicBoomArmed = true;
	}

	float AoADeg = 0.0f;
	if (AirspeedMS > 3.0f)
	{
		const double Dot = FMath::Clamp(FVector::DotProduct(QCurrent.GetForwardVector(), VRelMS.GetSafeNormal()), -1.0, 1.0);
		AoADeg = static_cast<float>(FMath::RadiansToDegrees(FMath::Acos(Dot)));
	}

	{
		FScopeLock Lock(&SimMutex);
		LatestTelemetry.Mode = ModeNow;
		LatestTelemetry.Assist = LocalAssist;
		LatestTelemetry.Attitude = QCurrent;
		LatestTelemetry.WorldPositionUE = WorldPosUE;
		LatestTelemetry.LinearVelocityMS = VelMS;
		LatestTelemetry.AngularVelocityRadS = AngVelRadS;
		LatestTelemetry.NetTorqueBodyNm = NetTorqueBodyNm;
		LatestTelemetry.SpeedMS = SpeedMS;
		LatestTelemetry.MachNumber = Mach;
		LatestTelemetry.DynamicPressurePa = DynPressurePa;
		LatestTelemetry.AltitudeAGLMeters = LocalProbe.AltitudeAGLMeters;
		LatestTelemetry.AngleOfAttackDeg = AoADeg;
		LatestTelemetry.EnergyRatio = SystemsComp->GetEnergyRatio();
		LatestTelemetry.HeatRatio = SystemsComp->GetHeatRatio();
		LatestTelemetry.NozzlePressureRatio = NozzlePressureRatio;
		LatestTelemetry.DownwardThrustFactor = DownwardThrustFactor;
		LatestTelemetry.GroundSurface = LocalProbe.GroundSurface;
		LatestTelemetry.bVaporConeActive = bVaporConeActive;
		LatestTelemetry.bShockDiamondsActive = bShockDiamondsActive;
		LatestTelemetry.bThermalWarning = SystemsComp->IsThermalWarning();
		LatestTelemetry.bThermalLockout = SystemsComp->IsThermalLockout();
		LatestTelemetry.PhysicsSubstepCount = FrameSubstepCounter;
		LatestTelemetry.Atmosphere = Atmo;
		LatestTelemetry.Emitters = EmittersCopy;
	}
}
