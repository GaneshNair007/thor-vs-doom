#include "Suit/HeliosCollisionAssistComponent.h"
#include "Engine/World.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

UHeliosCollisionAssistComponent::UHeliosCollisionAssistComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

EHeliosSurfaceKind UHeliosCollisionAssistComponent::ClassifySurface(const FHitResult& Hit)
{
	if (const UPhysicalMaterial* PhysMat = Hit.PhysMaterial.Get())
	{
		const FString Name = PhysMat->GetName().ToLower();
		if (Name.Contains(TEXT("water")))    return EHeliosSurfaceKind::Water;
		if (Name.Contains(TEXT("grass")) || Name.Contains(TEXT("dirt"))) return EHeliosSurfaceKind::Grass;
		if (Name.Contains(TEXT("metal")) || Name.Contains(TEXT("steel"))) return EHeliosSurfaceKind::Metal;
		return EHeliosSurfaceKind::Concrete;
	}

	if (const AActor* HitActor = Hit.GetActor())
	{
		const FString ActorName = HitActor->GetName().ToLower();
		if (ActorName.Contains(TEXT("water")) || ActorName.Contains(TEXT("basin"))) return EHeliosSurfaceKind::Water;
		if (ActorName.Contains(TEXT("grass")) || ActorName.Contains(TEXT("terrain"))) return EHeliosSurfaceKind::Grass;
		if (ActorName.Contains(TEXT("metal")) || ActorName.Contains(TEXT("gantry"))) return EHeliosSurfaceKind::Metal;
	}

	return EHeliosSurfaceKind::Concrete;
}

FHeliosCollisionProbeResult UHeliosCollisionAssistComponent::GetLatestProbe() const
{
	FScopeLock Lock(&ProbeMutex);
	return LatestProbe;
}

void UHeliosCollisionAssistComponent::UpdateProbes(const FVector& WorldLocationUE, const FVector& VelocityMS)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(HeliosProbes), false, GetOwner());
	Params.bReturnPhysicalMaterial = true;

	FHeliosCollisionProbeResult Result;

	// 1. Forward predictive sphere sweep along velocity vector
	const double SpeedMS = VelocityMS.Size();
	if (SpeedMS > 5.0)
	{
		const double SpeedAlpha = FMath::Clamp(SpeedMS / 250.0, 0.0, 1.0);
		const double LookaheadSec = FMath::Lerp(LookaheadMinSec, LookaheadMaxSec, SpeedAlpha);
		const double SweepDistUE = FMath::Clamp(SpeedMS * LookaheadSec * 100.0, 250.0, 18000.0);
		const FVector EndUE = WorldLocationUE + VelocityMS.GetSafeNormal() * SweepDistUE;

		FHitResult FwdHit;
		if (World->SweepSingleByChannel(
			FwdHit,
			WorldLocationUE,
			EndUE,
			FQuat::Identity,
			ECC_Visibility,
			FCollisionShape::MakeSphere(ProbeSphereRadiusUE),
			Params))
		{
			Result.bForwardHit = true;
			Result.ForwardHitDistanceM = FwdHit.Distance * 0.01f;
			Result.ForwardHitNormal = FwdHit.ImpactNormal;

			if (bEnableAvoidanceBias)
			{
				const float Proximity = 1.0f - FMath::Clamp(FwdHit.Time, 0.0f, 1.0f);
				Result.AvoidanceBiasWorld = FwdHit.ImpactNormal * (Proximity * Proximity);
			}
		}
	}

	// 2. Downward AGL + surface probe for ground effect / downwash VFX
	const FVector GroundEndUE = WorldLocationUE - FVector(0.0, 0.0, MaxGroundProbeMeters * 100.0);
	FHitResult GroundHit;
	if (World->LineTraceSingleByChannel(GroundHit, WorldLocationUE, GroundEndUE, ECC_Visibility, Params))
	{
		Result.bGroundHit = true;
		Result.AltitudeAGLMeters = FMath::Max(0.0f, GroundHit.Distance * 0.01f);
		Result.GroundLocation = GroundHit.ImpactPoint;
		Result.GroundNormal = GroundHit.ImpactNormal;
		Result.GroundSurface = ClassifySurface(GroundHit);
	}
	else
	{
		Result.AltitudeAGLMeters = MaxGroundProbeMeters;
		Result.GroundSurface = EHeliosSurfaceKind::None;
	}

	{
		FScopeLock Lock(&ProbeMutex);
		LatestProbe = Result;
	}
}
