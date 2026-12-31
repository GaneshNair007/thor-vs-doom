#include "Core/HeliosFlightLabGameMode.h"
#include "Suit/HeliosSuitPawn.h"
#include "UI/HeliosDebugTelemetryHUD.h"
#include "World/HeliosFlightLabBuilder.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

AHeliosFlightLabGameMode::AHeliosFlightLabGameMode()
{
	DefaultPawnClass = AHeliosSuitPawn::StaticClass();
	HUDClass = AHeliosDebugTelemetryHUD::StaticClass();
}

void AHeliosFlightLabGameMode::StartPlay()
{
	if (UWorld* World = GetWorld())
	{
		if (!UGameplayStatics::GetActorOfClass(World, AHeliosFlightLabBuilder::StaticClass()))
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			World->SpawnActor<AHeliosFlightLabBuilder>(AHeliosFlightLabBuilder::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
		}
	}

	Super::StartPlay();
}
