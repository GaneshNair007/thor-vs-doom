#include "Stormbreak/HeliosCombatantPawn.h"
#include "Stormbreak/HeliosCombatComponent.h"
#include "Stormbreak/HeliosCharacterAnimationComponent.h"
#include "Stormbreak/HeliosTargetingComponent.h"
#include "Stormbreak/HeliosAbilityDataAsset.h"
#include "Stormbreak/HeliosDoomPowerComponent.h"
#include "Stormbreak/HeliosThorPowerComponent.h"
#include "Stormbreak/HeliosDoombotSquadComponent.h"
#include "Stormbreak/HeliosBossAIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"

AHeliosCombatantPawn::AHeliosCombatantPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	BodyCapsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("BodyCapsule"));
	BodyCapsule->InitCapsuleSize(44.0f, 96.0f);
	BodyCapsule->SetCollisionProfileName(TEXT("Pawn"));
	RootComponent = BodyCapsule;

	CharacterMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CharacterMesh"));
	CharacterMesh->SetupAttachment(BodyCapsule);
	CharacterMesh->SetRelativeLocation(FVector(0.0, 0.0, -96.0));

	CombatComp = CreateDefaultSubobject<UHeliosCombatComponent>(TEXT("CombatComponent"));
	AnimComp = CreateDefaultSubobject<UHeliosCharacterAnimationComponent>(TEXT("CharacterAnimationComponent"));
	TargetingComp = CreateDefaultSubobject<UHeliosTargetingComponent>(TEXT("TargetingComponent"));
	DoomPowers = CreateDefaultSubobject<UHeliosDoomPowerComponent>(TEXT("DoomPowerComponent"));
	ThorPowers = CreateDefaultSubobject<UHeliosThorPowerComponent>(TEXT("ThorPowerComponent"));
	DoombotSquad = CreateDefaultSubobject<UHeliosDoombotSquadComponent>(TEXT("DoombotSquadComponent"));
	BossAI = CreateDefaultSubobject<UHeliosBossAIController>(TEXT("BossAIController"));
}

void AHeliosCombatantPawn::BeginPlay()
{
	Super::BeginPlay();
	ConfigureArchetype(HeroId, bIsAIControlled);
}

void AHeliosCombatantPawn::ConfigureArchetype(EHeliosHeroId InHeroId, bool bAIControlled)
{
	HeroId = InHeroId;
	bIsAIControlled = bAIControlled;

	if (!AbilityData)
	{
		AbilityData = NewObject<UHeliosAbilityDataAsset>(this, TEXT("RuntimeAbilityData"));
	}

	if (HeroId == EHeliosHeroId::Thor)
	{
		AbilityData->PopulateThorDefaults();
		CombatComp->MaxHealth = bAIControlled ? 1800.0f : 1150.0f;
		CombatComp->ArmourMitigation = 0.22f;
		BossAI->BossArchetype = EHeliosHeroId::Thor;
	}
	else
	{
		AbilityData->PopulateDoomDefaults();
		CombatComp->MaxHealth = bAIControlled ? 1600.0f : 1000.0f;
		CombatComp->ArmourMitigation = 0.18f;
		BossAI->BossArchetype = EHeliosHeroId::Doom;
	}

	CombatComp->ResetVitals();
	DoomPowers->InitializeDependencies(CombatComp, AnimComp, DoombotSquad, AbilityData);
	ThorPowers->InitializeDependencies(CombatComp, AnimComp, AbilityData);
}

void AHeliosCombatantPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const FVector VelMS = GetVelocity() * 0.01;
	const bool bFlying = GetActorLocation().Z > 250.0;
	const FVector AimPt = TargetingComp->GetAimWorldPoint(GetActorLocation() + FVector(0.0, 0.0, 70.0), GetActorForwardVector());
	AnimComp->UpdateMotionState(VelMS, 0.0f, bFlying, AimPt);

	if (bIsAIControlled && !CombatComp->IsDefeated())
	{
		const AActor* Target = TargetingComp->GetLockedTarget();
		const float DistM = Target ? static_cast<float>(FVector::Dist(GetActorLocation(), Target->GetActorLocation()) * 0.01) : 60.0f;
		const bool bTargetAir = Target ? (Target->GetActorLocation().Z > 250.0) : false;
		BossAI->EvaluateAI(DeltaTime, CombatComp->GetHealthRatio(), DistM, bTargetAir, false);
	}
}
