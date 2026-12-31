#include "Stormbreak/HeliosDoombotSquadComponent.h"

UHeliosDoombotSquadComponent::UHeliosDoombotSquadComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	Units.SetNum(MaxSquadSize);
	for (int32 i = 0; i < MaxSquadSize; ++i)
	{
		Units[i].SlotIndex = i;
		Units[i].bAlive = false;
		Units[i].Health = 100.0f;
	}
}

void UHeliosDoombotSquadComponent::DeployAll(const FVector& CenterWorldUE)
{
	const double RadiusUE = 650.0;
	for (int32 i = 0; i < MaxSquadSize; ++i)
	{
		const double Angle = (2.0 * PI * i) / MaxSquadSize;
		FHeliosDoombotState& U = Units[i];
		U.bAlive = true;
		U.Health = 100.0f;
		U.LocationUE = CenterWorldUE + FVector(FMath::Cos(Angle) * RadiusUE, FMath::Sin(Angle) * RadiusUE, 220.0);
		U.TargetLocationUE = U.LocationUE;
		U.CurrentOrder = ActiveOrder;
	}
}

void UHeliosDoombotSquadComponent::IssueOrder(EHeliosDoombotOrder NewOrder, const FVector& FocusPointWorldUE)
{
	ActiveOrder = NewOrder;
	FocusPointUE = FocusPointWorldUE;
	const double RadiusUE = (NewOrder == EHeliosDoombotOrder::Defend) ? 550.0 :
		(NewOrder == EHeliosDoombotOrder::Assemble ? 400.0 : 1200.0);

	for (int32 i = 0; i < MaxSquadSize; ++i)
	{
		FHeliosDoombotState& U = Units[i];
		if (!U.bAlive) continue;
		U.CurrentOrder = NewOrder;
		const double Angle = (2.0 * PI * i) / MaxSquadSize;
		U.TargetLocationUE = FocusPointUE + FVector(FMath::Cos(Angle) * RadiusUE, FMath::Sin(Angle) * RadiusUE, 240.0);
	}
}

void UHeliosDoombotSquadComponent::DamageUnit(int32 SlotIndex, float DamageAmount)
{
	if (!Units.IsValidIndex(SlotIndex) || !Units[SlotIndex].bAlive)
	{
		return;
	}
	Units[SlotIndex].Health = FMath::Max(0.0f, Units[SlotIndex].Health - FMath::Abs(DamageAmount));
	if (Units[SlotIndex].Health <= 0.0f)
	{
		Units[SlotIndex].bAlive = false;
	}
}

int32 UHeliosDoombotSquadComponent::GetAliveCount() const
{
	int32 Count = 0;
	for (const FHeliosDoombotState& U : Units)
	{
		if (U.bAlive) ++Count;
	}
	return Count;
}

void UHeliosDoombotSquadComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	for (FHeliosDoombotState& U : Units)
	{
		if (!U.bAlive) continue;
		U.LocationUE = FMath::VInterpTo(U.LocationUE, U.TargetLocationUE, DeltaTime, 2.4f);
		U.FireCooldownSec = FMath::Max(0.0f, U.FireCooldownSec - DeltaTime);
	}
}
