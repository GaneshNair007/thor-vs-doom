#include "Suit/HeliosSuitSystemsComponent.h"
#include "Suit/HeliosSuitDataAsset.h"

UHeliosSuitSystemsComponent::UHeliosSuitSystemsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UHeliosSuitSystemsComponent::InitializeFromSuitData(const UHeliosSuitDataAsset* SuitData)
{
	FScopeLock Lock(&SysMutex);
	if (SuitData)
	{
		CapacitorMax = FMath::Max(1.0f, SuitData->CapacitorMaxUnits);
		ReactorRecharge = SuitData->ReactorRechargeUnitsPerS;
		HeatGainCoeff = SuitData->HeatGainPerUnitPower;
		CoolingBase = SuitData->ConvectiveCoolingBase;
		CoolingAirspeed = SuitData->ConvectiveCoolingAirspeedFactor;
		LockoutDurationSec = SuitData->ThermalLockoutDurationSec;
	}
	Capacitor = CapacitorMax;
	HeatRatio = 0.0f;
	bThermalLockout = false;
	LockoutTimerSec = 0.0f;
}

void UHeliosSuitSystemsComponent::StepSystems(float PowerUnitsConsumedPerS, float AirDensityKgM3, float AirspeedMS, float AmbientTempK, float FixedDt)
{
	FScopeLock Lock(&SysMutex);

	const float SafePower = FMath::IsFinite(PowerUnitsConsumedPerS) ? FMath::Max(0.0f, PowerUnitsConsumedPerS) : 0.0f;
	const float NetPowerDelta = (ReactorRecharge - SafePower) * FixedDt;
	Capacitor = FMath::Clamp(Capacitor + NetPowerDelta, 0.0f, CapacitorMax);

	// Thermal balance: dH/dt = alpha * P_used - beta(rho, |v|) * (H - T_amb_offset)
	const float HeatIn = HeatGainCoeff * SafePower;
	const float DensityFactor = FMath::Clamp(AirDensityKgM3 / 1.225f, 0.2f, 1.5f);
	const float AmbientOffset = FMath::Clamp((AmbientTempK - 288.15f) / 120.0f, -0.15f, 0.20f);
	const float ConvCoeff = (CoolingBase + CoolingAirspeed * AirspeedMS) * DensityFactor;
	const float CoolingOut = ConvCoeff * FMath::Max(0.0f, HeatRatio - AmbientOffset);

	HeatRatio = FMath::Clamp(HeatRatio + (HeatIn - CoolingOut) * FixedDt, 0.0f, 1.0f);

	// Thermal lockout state machine (3.0 s minimum lockout, unlocks below 72% heat)
	if (!bThermalLockout && HeatRatio >= 0.995f)
	{
		bThermalLockout = true;
		LockoutTimerSec = LockoutDurationSec;
	}
	else if (bThermalLockout)
	{
		LockoutTimerSec = FMath::Max(0.0f, LockoutTimerSec - FixedDt);
		if (LockoutTimerSec <= 0.0f && HeatRatio <= 0.72f)
		{
			bThermalLockout = false;
		}
	}
}

bool UHeliosSuitSystemsComponent::TryConsumeBurstEnergy(float Amount)
{
	FScopeLock Lock(&SysMutex);
	if (Amount <= 0.0f || Capacitor < Amount)
	{
		return false;
	}
	Capacitor -= Amount;
	return true;
}

void UHeliosSuitSystemsComponent::ResetSystems()
{
	FScopeLock Lock(&SysMutex);
	Capacitor = CapacitorMax;
	HeatRatio = 0.0f;
	bThermalLockout = false;
	LockoutTimerSec = 0.0f;
}

float UHeliosSuitSystemsComponent::GetEnergyRatio() const
{
	FScopeLock Lock(&SysMutex);
	return CapacitorMax > 0.0f ? Capacitor / CapacitorMax : 0.0f;
}

float UHeliosSuitSystemsComponent::GetHeatRatio() const
{
	FScopeLock Lock(&SysMutex);
	return HeatRatio;
}

bool UHeliosSuitSystemsComponent::IsThermalWarning() const
{
	FScopeLock Lock(&SysMutex);
	return HeatRatio >= 0.85f;
}

bool UHeliosSuitSystemsComponent::IsThermalLockout() const
{
	FScopeLock Lock(&SysMutex);
	return bThermalLockout;
}

float UHeliosSuitSystemsComponent::GetAvailablePowerScale() const
{
	FScopeLock Lock(&SysMutex);
	const float Ratio = CapacitorMax > 0.0f ? Capacitor / CapacitorMax : 0.0f;
	if (Ratio > 0.12f)
	{
		return 1.0f;
	}
	return FMath::Lerp(0.35f, 1.0f, Ratio / 0.12f);
}
