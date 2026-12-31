#include "Suit/HeliosSuitDataAsset.h"

UHeliosSuitDataAsset::UHeliosSuitDataAsset()
{
	// Verified SI flight-envelope & thermal defaults (see Docs/STAGE1_FLIGHT_TEST_REPORT.md):
	//   Hover (~2.06 kN, 4.2 u/s)     -> sustainable forever, heat eq 17.0%, cap 100%
	//   Cruise (~14 kN, 14.0 u/s)     -> sustainable forever, heat eq 49.5%, cap 100%
	//   Overdrive (26 kN, CdA=0.22)   -> M 1.0 in 3.66 s, sea-level v_term 439.3 m/s (M 1.29),
	//                                    warn 3.76 s, lockout 5.11 s, Cruise recovery 3.38 s
	CdA_Precision = 0.92f;
	CdA_Cruise = 0.28f;
	CdA_Overdrive = 0.22f;
	OverdriveMaxThrustN = 26000.0f;

	ReactorRechargeUnitsPerS = 28.0f;
	CapacitorMaxUnits = 100.0f;
	HeatGainPerUnitPower = 0.0085f;
	ConvectiveCoolingBase = 0.21f;
	ConvectiveCoolingAirspeedFactor = 0.00020f;
	ThermalLockoutDurationSec = 3.0f;

	auto MakeSpec = [](EHeliosEmitterId Id, const FVector& Offset, const FVector& Dir, float MaxN, float PowerPerKN, float HeatRate)
	{
		FHeliosEmitterSpec Spec;
		Spec.Id = Id;
		Spec.LocalOffsetMeters = Offset;
		Spec.NominalThrustDirBody = Dir.GetSafeNormal();
		Spec.MaxThrustN = MaxN;
		Spec.PowerUnitsPerKN = PowerPerKN;
		Spec.NozzleHeatRateCPerS = HeatRate;
		return Spec;
	};

	EmitterSpecs = {
		MakeSpec(EHeliosEmitterId::LHand,         FVector( 0.0, -0.75,  0.25), FVector(0.0, 0.0, 1.0),  3200.0f, 1.9f, 120.0f),
		MakeSpec(EHeliosEmitterId::RHand,         FVector( 0.0,  0.75,  0.25), FVector(0.0, 0.0, 1.0),  3200.0f, 1.9f, 120.0f),
		MakeSpec(EHeliosEmitterId::LFoot,         FVector(-0.1, -0.22, -0.95), FVector(0.0, 0.0, 1.0),  8500.0f, 0.95f, 180.0f),
		MakeSpec(EHeliosEmitterId::RFoot,         FVector(-0.1,  0.22, -0.95), FVector(0.0, 0.0, 1.0),  8500.0f, 0.95f, 180.0f),
		MakeSpec(EHeliosEmitterId::DorsalBooster, FVector(-0.28, 0.0,  0.20), FVector(1.0, 0.0, 0.0), 26000.0f, 1.65f, 360.0f)
	};
}
