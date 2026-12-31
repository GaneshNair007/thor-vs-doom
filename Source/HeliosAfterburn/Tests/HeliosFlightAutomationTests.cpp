#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Core/HeliosAeroAtmosphereSubsystem.h"
#include "Suit/HeliosSuitDataAsset.h"
#include "Suit/HeliosFlightComponent.h"
#include "Suit/HeliosThrusterArrayComponent.h"
#include "Suit/HeliosSuitSystemsComponent.h"

namespace HeliosTestUtil
{
	struct FSimpleRigidBody
	{
		double MassKg = 210.0;
		double Inertia = 28.0;
		FVector PosM = FVector(0.0, 0.0, 20.0);
		FVector VelMS = FVector::ZeroVector;
		FQuat Quat = FQuat::Identity;
		FVector AngVelRadS = FVector::ZeroVector;

		void Step(const FVector& ForceWorldN, const FVector& TorqueWorldNm, double Dt)
		{
			const FVector Accel = ForceWorldN / MassKg + FVector(0.0, 0.0, -9.80665);
			VelMS += Accel * Dt;
			PosM += VelMS * Dt;

			AngVelRadS += (TorqueWorldNm / Inertia) * Dt;
			const FQuat OmegaQ(AngVelRadS.X, AngVelRadS.Y, AngVelRadS.Z, 0.0);
			const FQuat DQ = OmegaQ * Quat * (0.5 * Dt);
			Quat = FQuat(Quat.X + DQ.X, Quat.Y + DQ.Y, Quat.Z + DQ.Z, Quat.W + DQ.W).GetNormalized();
		}
	};
}

// 1. Hover Stability (30 seconds)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeliosTest_Hover30s, "Helios.FlightLab.01_HoverStability30s", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHeliosTest_Hover30s::RunTest(const FString& Parameters)
{
	UHeliosSuitDataAsset* Data = NewObject<UHeliosSuitDataAsset>();
	HeliosTestUtil::FSimpleRigidBody Body;
	Body.MassKg = Data->SuitMassKg;
	Body.PosM = FVector(0.0, 0.0, 20.0);

	const double TargetZ = 20.0;
	const double Dt = 1.0 / 120.0;
	double MaxDriftM = 0.0;

	for (int32 i = 0; i < 3600; ++i)
	{
		const double ErrZ = TargetZ - Body.PosM.Z;
		const double ForceZ = Body.MassKg * 9.80665 + ErrZ * Data->HoverVerticalKp - Body.VelMS.Z * Data->HoverVerticalKd;
		Body.Step(FVector(0.0, 0.0, ForceZ), FVector::ZeroVector, Dt);
		MaxDriftM = FMath::Max(MaxDriftM, FMath::Abs(Body.PosM.Z - TargetZ));
	}

	AddInfo(FString::Printf(TEXT("Hover 30s -> MaxDrift=%.4f m, FinalZ=%.4f m, FinalVz=%.5f m/s"), MaxDriftM, Body.PosM.Z, Body.VelMS.Z));
	TestTrue(TEXT("Hover drift stays < 0.25 m over 30s"), MaxDriftM < 0.25);
	return true;
}

// 2. Controlled Vertical Ascent & Descent
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeliosTest_VerticalClimb, "Helios.FlightLab.02_VerticalAscentDescent", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHeliosTest_VerticalClimb::RunTest(const FString& Parameters)
{
	UHeliosSuitDataAsset* Data = NewObject<UHeliosSuitDataAsset>();
	HeliosTestUtil::FSimpleRigidBody Body;
	Body.MassKg = Data->SuitMassKg;
	const double Dt = 1.0 / 120.0;

	// Climb for 3 s, then arrest & descend for 6 s (realistic inertia reversal)
	for (int32 i = 0; i < 360; ++i)
	{
		const double Fz = Body.MassKg * (9.80665 + 22.0) - 0.5 * 1.225 * Data->CdA_Precision * FMath::Abs(Body.VelMS.Z) * Body.VelMS.Z;
		Body.Step(FVector(0.0, 0.0, Fz), FVector::ZeroVector, Dt);
	}
	const double AfterClimbZ = Body.PosM.Z;
	double PeakZ = AfterClimbZ;
	for (int32 i = 0; i < 720; ++i)
	{
		const double Fz = Body.MassKg * (9.80665 - 22.0) - 0.5 * 1.225 * Data->CdA_Precision * FMath::Abs(Body.VelMS.Z) * Body.VelMS.Z;
		Body.Step(FVector(0.0, 0.0, Fz), FVector::ZeroVector, Dt);
		PeakZ = FMath::Max(PeakZ, Body.PosM.Z);
	}

	AddInfo(FString::Printf(TEXT("Vertical Climb -> AfterClimbZ=%.2f m, PeakZ=%.2f m, FinalZAfterDescent=%.2f m, FinalVz=%.2f m/s"), AfterClimbZ, PeakZ, Body.PosM.Z, Body.VelMS.Z));
	TestTrue(TEXT("Climbed significantly above start"), AfterClimbZ > 80.0);
	TestTrue(TEXT("Arrested climb and descended cleanly below peak"), Body.PosM.Z < PeakZ - 40.0 && Body.VelMS.Z < -10.0);
	return true;
}

// 3. Forward Acceleration & Braking (Overdrive + Mach check)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeliosTest_AccelBrake, "Helios.FlightLab.03_ForwardAccelBraking", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHeliosTest_AccelBrake::RunTest(const FString& Parameters)
{
	UHeliosSuitDataAsset* Data = NewObject<UHeliosSuitDataAsset>();
	HeliosTestUtil::FSimpleRigidBody Body;
	Body.MassKg = Data->SuitMassKg;
	const double Dt = 1.0 / 120.0;

	// Accelerate in Overdrive for 6 s (reaches Mach 1 in ~3.66 s at sea level)
	for (int32 i = 0; i < 720; ++i)
	{
		const double DragX = -0.5 * 1.225 * Data->CdA_Overdrive * FMath::Abs(Body.VelMS.X) * Body.VelMS.X;
		Body.Step(FVector(Data->OverdriveMaxThrustN + DragX, 0.0, Body.MassKg * 9.80665), FVector::ZeroVector, Dt);
	}
	const double PeakSpeed = Body.VelMS.X;

	// Retro brake in Cruise/Precision drag for 3 s
	for (int32 i = 0; i < 360; ++i)
	{
		const double DragX = -0.5 * 1.225 * Data->CdA_Precision * FMath::Abs(Body.VelMS.X) * Body.VelMS.X;
		Body.Step(FVector(-Data->CruiseTargetAccelN * 0.95 + DragX, 0.0, Body.MassKg * 9.80665), FVector::ZeroVector, Dt);
	}

	AddInfo(FString::Printf(TEXT("Accel/Brake -> PeakSpeed=%.2f m/s (M=%.3f), PostBrake=%.2f m/s"), PeakSpeed, PeakSpeed / 340.29, Body.VelMS.X));
	TestTrue(TEXT("Overdrive exceeds Mach 1"), PeakSpeed > 340.0);
	TestTrue(TEXT("Braking reduces speed substantially"), Body.VelMS.X < PeakSpeed * 0.45);
	return true;
}

// 4. 360-Degree Vertical Loop & Barrel Roll Continuity
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeliosTest_QuatContinuity, "Helios.FlightLab.04_Quaternion360Loop", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHeliosTest_QuatContinuity::RunTest(const FString& Parameters)
{
	FQuat Q = FQuat::Identity;
	double MaxNormErr = 0.0;
	for (int32 i = 0; i < 720; ++i)
	{
		const FQuat StepPitch(Q.GetRightVector(), FMath::DegreesToRadians(0.5));
		const FQuat StepRoll(Q.GetForwardVector(), FMath::DegreesToRadians(0.5));
		Q = (StepRoll * StepPitch * Q).GetNormalized();
		MaxNormErr = FMath::Max(MaxNormErr, FMath::Abs(Q.Size() - 1.0));
	}

	// Shortest-arc check across antipode
	const FQuat FlipTarget = FQuat(-1.0, 0.0, 0.0, 0.0).GetNormalized();
	const FVector ErrVec = UHeliosFlightComponent::ComputeAttitudeErrorVector(FQuat::Identity, FlipTarget);

	AddInfo(FString::Printf(TEXT("360 Loop/Roll -> MaxQuatNormErr=%.2e, AntipodeErrLen=%.4f rad"), MaxNormErr, ErrVec.Size()));
	TestTrue(TEXT("Quaternion remains unit length"), MaxNormErr < 1e-6);
	TestTrue(TEXT("No NaN in antipode error"), !ErrVec.ContainsNaN());
	TestTrue(TEXT("Shortest-arc angle <= pi"), ErrVec.Size() <= PI + 1e-3);
	return true;
}

// 5. Damaged Thruster Torque vs Auto-Trim Compensation
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeliosTest_DamagedThruster, "Helios.FlightLab.05_DamagedThrusterTorque", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHeliosTest_DamagedThruster::RunTest(const FString& Parameters)
{
	UHeliosSuitDataAsset* Data = NewObject<UHeliosSuitDataAsset>();
	UHeliosThrusterArrayComponent* Array = NewObject<UHeliosThrusterArrayComponent>();
	Array->InitializeFromSuitData(Data);

	FVector NetF, NetT_Pristine, NetT_Manual, NetT_Full;
	float P_Pristine = 0.0f, P_Manual = 0.0f, P_Full = 0.0f, Down = 0.0f;

	Array->SolveAndAccumulate(EHeliosFlightMode::Precision, EHeliosAssistLevel::Manual, FQuat::Identity, FVector(0, 0, 2060.0), FVector::ZeroVector, 15.0f, 1.0f, 1.0f / 120.0f, NetF, NetT_Pristine, P_Pristine, Down);
	Array->InjectEmitterDamage(EHeliosEmitterId::LFoot, 0.60f);
	Array->SolveAndAccumulate(EHeliosFlightMode::Precision, EHeliosAssistLevel::Manual, FQuat::Identity, FVector(0, 0, 2060.0), FVector::ZeroVector, 15.0f, 1.0f, 1.0f / 120.0f, NetF, NetT_Manual, P_Manual, Down);
	Array->SolveAndAccumulate(EHeliosFlightMode::Precision, EHeliosAssistLevel::Full, FQuat::Identity, FVector(0, 0, 2060.0), FVector::ZeroVector, 15.0f, 1.0f, 1.0f / 120.0f, NetF, NetT_Full, P_Full, Down);

	AddInfo(FString::Printf(TEXT("DamageTorque -> Pristine=%.3f Nm, Manual=%.2f Nm, Full=%.2f Nm (Power M=%.2f F=%.2f)"),
		NetT_Pristine.Size(), NetT_Manual.Size(), NetT_Full.Size(), P_Manual, P_Full));
	TestTrue(TEXT("Pristine suit has zero phantom torque"), NetT_Pristine.Size() < 1e-3);
	TestTrue(TEXT("Damaged LFoot produces real drift torque in Manual"), NetT_Manual.Size() > 50.0);
	TestTrue(TEXT("Full assist compensates ~80% of torque"), NetT_Full.Size() < NetT_Manual.Size() * 0.25);
	return true;
}

// 6. Atmosphere Gating (Dry Band vs Humid Cloud Deck)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeliosTest_AtmoVaporGate, "Helios.FlightLab.06_AtmoVaporConeGating", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHeliosTest_AtmoVaporGate::RunTest(const FString& Parameters)
{
	FHeliosAtmosphereModelSnapshot Snap;
	FHeliosAtmosphereZone Dry;
	Dry.ZoneId = TEXT("Dry");
	Dry.Bounds = FBox(FVector(0, -10000, 10000), FVector(100000, 10000, 30000));
	Dry.bOverrideHumidity = true; Dry.HumidityOverride = 0.20f;
	Dry.bOverrideTemperature = true; Dry.TemperatureKOverride = 301.5f;
	Snap.Zones.Add(Dry);

	FHeliosAtmosphereZone Humid;
	Humid.ZoneId = TEXT("Humid");
	Humid.Bounds = FBox(FVector(0, -10000, 90000), FVector(100000, 10000, 150000));
	Humid.bOverrideHumidity = true; Humid.HumidityOverride = 0.85f;
	Humid.bOverrideTemperature = true; Humid.TemperatureKOverride = 278.0f;
	Snap.Zones.Add(Humid);

	const FHeliosAtmosphereSample S_Dry = Snap.Evaluate(FVector(50000, 0, 20000));
	const FHeliosAtmosphereSample S_Humid = Snap.Evaluate(FVector(50000, 0, 120000));

	const bool bDryGate = (S_Dry.RelativeHumidity >= 0.55f && S_Dry.TemperatureK <= 298.0f);
	const bool bHumidGate = (S_Humid.RelativeHumidity >= 0.55f && S_Humid.TemperatureK <= 298.0f);

	AddInfo(FString::Printf(TEXT("Atmo -> Dry(RH=%.2f, T=%.1f K, Gate=%d), Humid(RH=%.2f, T=%.1f K, Gate=%d)"),
		S_Dry.RelativeHumidity, S_Dry.TemperatureK, bDryGate, S_Humid.RelativeHumidity, S_Humid.TemperatureK, bHumidGate));
	TestFalse(TEXT("Dry band blocks vapor cone"), bDryGate);
	TestTrue(TEXT("Humid band allows vapor cone"), bHumidGate);
	return true;
}

// 7. Thermal Overload & Recovery Hysteresis
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeliosTest_ThermalLoop, "Helios.FlightLab.07_ThermalOverloadRecovery", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHeliosTest_ThermalLoop::RunTest(const FString& Parameters)
{
	UHeliosSuitDataAsset* Data = NewObject<UHeliosSuitDataAsset>();
	UHeliosSuitSystemsComponent* Sys = NewObject<UHeliosSuitSystemsComponent>();
	Sys->InitializeFromSuitData(Data);

	const float Dt = 1.0f / 120.0f;
	float TimeToLockout = -1.0f;
	for (int32 i = 0; i < 3600; ++i)
	{
		Sys->StepSystems(42.0f, 1.225f, 320.0f, 288.15f, Dt);
		if (Sys->IsThermalLockout() && TimeToLockout < 0.0f)
		{
			TimeToLockout = i * Dt;
			break;
		}
	}

	float RecoveryTime = -1.0f;
	for (int32 i = 0; i < 2400; ++i)
	{
		Sys->StepSystems(14.0f, 1.225f, 150.0f, 288.15f, Dt);
		if (!Sys->IsThermalLockout())
		{
			RecoveryTime = i * Dt;
			break;
		}
	}

	AddInfo(FString::Printf(TEXT("Thermal -> TimeToLockout=%.2f s, RecoveryTime=%.2f s, FinalHeat=%.1f%%"), TimeToLockout, RecoveryTime, Sys->GetHeatRatio() * 100.0f));
	TestTrue(TEXT("Thermal lockout triggers under sustained Overdrive"), TimeToLockout > 3.0f && TimeToLockout < 12.0f);
	TestTrue(TEXT("Thermal recovery obeys >= 3.0 s hysteresis"), RecoveryTime >= 3.0f && RecoveryTime < 6.0f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
