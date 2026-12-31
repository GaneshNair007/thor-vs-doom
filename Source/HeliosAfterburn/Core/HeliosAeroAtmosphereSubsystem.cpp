#include "Core/HeliosAeroAtmosphereSubsystem.h"

namespace
{
	constexpr double GammaAir = 1.4;
	constexpr double GasConstantR = 287.05287;
	constexpr double GravityMS2 = 9.80665;
	constexpr double TempLapseKPerM = 0.0065;
	constexpr double TropopauseM = 11000.0;
}

FHeliosAtmosphereSample FHeliosAtmosphereModelSnapshot::Evaluate(const FVector& WorldLocationUE) const
{
	FHeliosAtmosphereSample Sample;

	const double AltitudeM = FMath::Max(0.0, (WorldLocationUE.Z - SeaLevelZUE) * 0.01);
	const double ClampedH = FMath::Min(AltitudeM, TropopauseM);

	// ISA troposphere barometric & thermal lapse model
	double TempK = SeaLevelTempK - TempLapseKPerM * ClampedH;
	TempK = FMath::Max(TempK, 216.65);

	const double BaseRatio = FMath::Clamp(TempK / FMath::Max(1.0, static_cast<double>(SeaLevelTempK)), 0.1, 2.0);
	const double Exponent = GravityMS2 / (GasConstantR * TempLapseKPerM);
	double PressurePa = SeaLevelPressurePa * FMath::Pow(BaseRatio, Exponent);

	// Coastal cloud deck humidity band (700-1800 m)
	const double CloudBand = FMath::Exp(-FMath::Square((AltitudeM - 1150.0) / 550.0));
	double Humidity = FMath::Clamp(SeaLevelHumidity + 0.28 * CloudBand - 0.00008 * AltitudeM, 0.05, 1.0);

	// Wind shear increasing smoothly with altitude
	FVector WindMS = BaseWindMS * (1.0 + FMath::Clamp(AltitudeM / 3000.0, 0.0, 0.85));

	// Regional weather / Stage 1 test zone overrides
	for (const FHeliosAtmosphereZone& Zone : Zones)
	{
		if (Zone.Bounds.IsInsideOrOn(WorldLocationUE))
		{
			if (Zone.bOverrideHumidity)
			{
				Humidity = FMath::Clamp(static_cast<double>(Zone.HumidityOverride), 0.0, 1.0);
			}
			if (Zone.bOverrideTemperature)
			{
				TempK = FMath::Max(180.0, static_cast<double>(Zone.TemperatureKOverride));
			}
			WindMS += Zone.ExtraWindVelocityMS;
		}
	}

	const double DensityKgM3 = PressurePa / (GasConstantR * TempK);
	const double SpeedOfSound = FMath::Sqrt(GammaAir * GasConstantR * TempK);

	Sample.TemperatureK = static_cast<float>(TempK);
	Sample.PressurePa = static_cast<float>(PressurePa);
	Sample.AirDensityKgM3 = static_cast<float>(DensityKgM3);
	Sample.RelativeHumidity = static_cast<float>(Humidity);
	Sample.SpeedOfSoundMS = static_cast<float>(SpeedOfSound);
	Sample.WindVelocityMS = WindMS;
	return Sample;
}

FHeliosAtmosphereSample UHeliosAeroAtmosphereSubsystem::SampleAtmosphere(const FVector& WorldLocationUE) const
{
	return CaptureSnapshot().Evaluate(WorldLocationUE);
}

FHeliosAtmosphereModelSnapshot UHeliosAeroAtmosphereSubsystem::CaptureSnapshot() const
{
	FScopeLock Lock(&DataMutex);
	FHeliosAtmosphereModelSnapshot Snap;
	Snap.SeaLevelZUE = SeaLevelZUE;
	Snap.SeaLevelTempK = SeaLevelTempK;
	Snap.SeaLevelPressurePa = SeaLevelPressurePa;
	Snap.SeaLevelHumidity = SeaLevelHumidity;
	Snap.BaseWindMS = BaseWindMS;
	Snap.Zones = Zones;
	return Snap;
}

void UHeliosAeroAtmosphereSubsystem::SetSeaLevelConditions(float InTempK, float InPressurePa, float InBaseHumidity, const FVector& InBaseWindMS)
{
	FScopeLock Lock(&DataMutex);
	SeaLevelTempK = FMath::Max(200.0f, InTempK);
	SeaLevelPressurePa = FMath::Max(10000.0f, InPressurePa);
	SeaLevelHumidity = FMath::Clamp(InBaseHumidity, 0.0f, 1.0f);
	BaseWindMS = InBaseWindMS;
}

void UHeliosAeroAtmosphereSubsystem::RegisterAtmosphereZone(const FHeliosAtmosphereZone& Zone)
{
	FScopeLock Lock(&DataMutex);
	Zones.RemoveAll([&Zone](const FHeliosAtmosphereZone& Existing)
	{
		return Existing.ZoneId == Zone.ZoneId;
	});
	Zones.Add(Zone);
}

void UHeliosAeroAtmosphereSubsystem::RemoveAtmosphereZone(FName ZoneId)
{
	FScopeLock Lock(&DataMutex);
	Zones.RemoveAll([ZoneId](const FHeliosAtmosphereZone& Existing)
	{
		return Existing.ZoneId == ZoneId;
	});
}

void UHeliosAeroAtmosphereSubsystem::ClearAtmosphereZones()
{
	FScopeLock Lock(&DataMutex);
	Zones.Reset();
}
