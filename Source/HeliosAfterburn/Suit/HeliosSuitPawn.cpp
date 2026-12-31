#include "Suit/HeliosSuitPawn.h"
#include "Suit/HeliosSuitDataAsset.h"
#include "Suit/HeliosFlightComponent.h"
#include "Suit/HeliosThrusterArrayComponent.h"
#include "Suit/HeliosSuitSystemsComponent.h"
#include "Suit/HeliosCollisionAssistComponent.h"
#include "Suit/HeliosTelemetryBridgeComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WorldPartitionStreamingSourceComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

AHeliosSuitPawn::AHeliosSuitPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;

	PhysicsCapsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("PhysicsCapsule"));
	PhysicsCapsule->InitCapsuleSize(44.0f, 94.0f);
	PhysicsCapsule->SetCollisionProfileName(TEXT("PhysicsActor"));
	PhysicsCapsule->SetSimulatePhysics(true);
	PhysicsCapsule->SetEnableGravity(true);
	PhysicsCapsule->SetNotifyRigidBodyCollision(true);
	RootComponent = PhysicsCapsule;

	SuitMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SuitMesh"));
	SuitMesh->SetupAttachment(PhysicsCapsule);
	SuitMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SuitMesh->SetRelativeLocation(FVector(0.0, 0.0, -90.0));

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(PhysicsCapsule);
	CameraBoom->TargetArmLength = 420.0f;
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bInheritRoll = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.0f;
	CameraBoom->CameraLagMaxDistance = 85.0f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	StreamingSource = CreateDefaultSubobject<UWorldPartitionStreamingSourceComponent>(TEXT("StreamingSource"));

	FlightComp = CreateDefaultSubobject<UHeliosFlightComponent>(TEXT("FlightComponent"));
	ThrusterArray = CreateDefaultSubobject<UHeliosThrusterArrayComponent>(TEXT("ThrusterArray"));
	SystemsComp = CreateDefaultSubobject<UHeliosSuitSystemsComponent>(TEXT("SystemsComponent"));
	CollisionAssist = CreateDefaultSubobject<UHeliosCollisionAssistComponent>(TEXT("CollisionAssist"));
	TelemetryBridge = CreateDefaultSubobject<UHeliosTelemetryBridgeComponent>(TEXT("TelemetryBridge"));
}

void AHeliosSuitPawn::BeginPlay()
{
	Super::BeginPlay();

	// If no DataAsset was assigned in Blueprint, spawn a transient default so Stage 1 boots out of the box.
	if (!SuitData)
	{
		SuitData = NewObject<UHeliosSuitDataAsset>(this, TEXT("TransientDefaultSuitData"));
	}

	FlightComp->BindSimulationDependencies(PhysicsCapsule, SuitData, ThrusterArray, SystemsComp, CollisionAssist);
	TelemetryBridge->BindStreamingSource(StreamingSource);
	PhysicsCapsule->OnComponentHit.AddDynamic(this, &AHeliosSuitPawn::OnCapsuleHit);

	AimQuat = GetActorRotation().Quaternion();
	SmoothedCameraQuat = AimQuat;
	bUseEnhancedInputAssets = (IMC_FlightDefault != nullptr);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* LP = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				if (IMC_FlightDefault)
				{
					InputSubsystem->AddMappingContext(IMC_FlightDefault, 0);
				}
			}
		}
	}
}

void AHeliosSuitPawn::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (PhysicsCapsule)
	{
		PhysicsCapsule->OnComponentHit.RemoveDynamic(this, &AHeliosSuitPawn::OnCapsuleHit);
	}
	Super::EndPlay(EndPlayReason);
}

void AHeliosSuitPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Fallback direct keyboard/mouse polling when Enhanced Input assets are not yet assigned,
	// so L_FlightLab is immediately playable right after compiling.
	if (!bUseEnhancedInputAssets)
	{
		UpdateFallbackKeyboardMouseInput(DeltaTime);
	}

	// Quick Flight Lab test shortcuts (always active)
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (PC->WasInputKeyJustPressed(EKeys::One))   TeleportToPreset(1);
		if (PC->WasInputKeyJustPressed(EKeys::Two))   TeleportToPreset(2);
		if (PC->WasInputKeyJustPressed(EKeys::Three)) TeleportToPreset(3);
		if (PC->WasInputKeyJustPressed(EKeys::Four))  TeleportToPreset(4);
		if (PC->WasInputKeyJustPressed(EKeys::R))     RepairSuit();
		if (PC->WasInputKeyJustPressed(EKeys::T))     InjectEmitterDamage(EHeliosEmitterId::LFoot, 0.60f);
		if (PC->WasInputKeyJustPressed(EKeys::Tab) || PC->WasInputKeyJustPressed(EKeys::V))
		{
			if (!bUseEnhancedInputAssets) CycleAssistLevel();
		}
	}

	// 1. Update Game-Thread collision sweeps & ground probes
	const FVector VelMS = PhysicsCapsule->GetPhysicsLinearVelocity() * 0.01;
	CollisionAssist->UpdateProbes(GetActorLocation(), VelMS);

	// 2. Hand latest input & gimbal-lock-free aim quaternion to flight component and queue physics
	PendingInput.ControlRotation = AimQuat;
	FlightComp->SetFlightInput(PendingInput);
	FlightComp->QueueCustomPhysicsStep(DeltaTime);

	// 3. Push read-only telemetry snapshot to MPC, Niagara VFX, streaming source & camera
	const FHeliosFlightTelemetry Telemetry = FlightComp->GetLatestTelemetry();
	TelemetryBridge->PushTelemetry(Telemetry);
	UpdateCameraPresentation(DeltaTime, Telemetry);
}

void AHeliosSuitPawn::UpdateFallbackKeyboardMouseInput(float DeltaTime)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}

	// Planar WASD
	float MoveX = 0.0f;
	float MoveY = 0.0f;
	if (PC->IsInputKeyDown(EKeys::W)) MoveX += 1.0f;
	if (PC->IsInputKeyDown(EKeys::S)) MoveX -= 1.0f;
	if (PC->IsInputKeyDown(EKeys::D)) MoveY += 1.0f;
	if (PC->IsInputKeyDown(EKeys::A)) MoveY -= 1.0f;
	PendingInput.MovePlanar = FVector2D(MoveX, MoveY);

	// Vertical / throttle / brake
	PendingInput.AscendThrottle = PC->IsInputKeyDown(EKeys::SpaceBar) ? 1.0f : 0.0f;
	PendingInput.DescendBrake = (PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::C)) ? 1.0f : 0.0f;

	// Manual roll trim (Q/E)
	float Roll = 0.0f;
	if (PC->IsInputKeyDown(EKeys::E)) Roll += 1.0f;
	if (PC->IsInputKeyDown(EKeys::Q)) Roll -= 1.0f;
	PendingInput.RollTrim = Roll;

	// Cruise toggle (Shift) & Overdrive hold (F)
	if (PC->WasInputKeyJustPressed(EKeys::LeftShift))
	{
		PendingInput.bCruiseRequested = !PendingInput.bCruiseRequested;
	}
	PendingInput.bOverdriveHeld = PC->IsInputKeyDown(EKeys::F);

	// Quick dodge (Alt)
	if (PC->WasInputKeyJustPressed(EKeys::LeftAlt))
	{
		HandleQuickDodge(FInputActionValue(true));
	}

	// Gimbal-lock-free mouse / arrow look via incremental axis-angle quaternions
	float MouseX = 0.0f, MouseY = 0.0f;
	PC->GetInputMouseDelta(MouseX, MouseY);
	if (PC->IsInputKeyDown(EKeys::Right)) MouseX += 1.6f;
	if (PC->IsInputKeyDown(EKeys::Left))  MouseX -= 1.6f;
	if (PC->IsInputKeyDown(EKeys::Up))    MouseY += 1.3f;
	if (PC->IsInputKeyDown(EKeys::Down))  MouseY -= 1.3f;

	if (FMath::Abs(MouseX) > KINDA_SMALL_NUMBER || FMath::Abs(MouseY) > KINDA_SMALL_NUMBER)
	{
		const float SensRad = FMath::DegreesToRadians(1.65f);
		const FQuat YawDelta(AimQuat.GetUpVector(), MouseX * SensRad);
		const FQuat PitchDelta(AimQuat.GetRightVector(), -MouseY * SensRad);
		AimQuat = (PitchDelta * YawDelta * AimQuat).GetNormalized();
	}
}

void AHeliosSuitPawn::TeleportToPreset(int32 PresetIndex)
{
	FVector TargetPosUE(0.0, 0.0, 2000.0);
	FVector TargetVelUE = FVector::ZeroVector;
	EHeliosFlightMode Mode = EHeliosFlightMode::Precision;

	switch (PresetIndex)
	{
	case 1: // Zone A: Launch Pad hover
		TargetPosUE = FVector(0.0, 0.0, 1500.0);
		break;
	case 2: // Zone B: Urban Canyon entrance
		TargetPosUE = FVector(12000.0, -4000.0, 4500.0);
		TargetVelUE = FVector(4500.0, 0.0, 0.0);
		Mode = EHeliosFlightMode::Cruise;
		PendingInput.bCruiseRequested = true;
		break;
	case 3: // Zone C: Dry Band Mach Corridor (low humidity -> no vapor cone)
		TargetPosUE = FVector(40000.0, 0.0, 15000.0);
		TargetVelUE = FVector(34500.0, 0.0, 0.0);
		Mode = EHeliosFlightMode::Overdrive;
		PendingInput.bCruiseRequested = true;
		break;
	case 4: // Zone C: Humid Cloud Deck Mach Run (high humidity -> vapor cone + shock diamonds)
		TargetPosUE = FVector(40000.0, 0.0, 115000.0);
		TargetVelUE = FVector(33500.0, 0.0, 0.0);
		Mode = EHeliosFlightMode::Overdrive;
		PendingInput.bCruiseRequested = true;
		break;
	default:
		break;
	}

	SetActorLocationAndRotation(TargetPosUE, FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
	PhysicsCapsule->SetPhysicsLinearVelocity(TargetVelUE);
	PhysicsCapsule->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
	AimQuat = FQuat::Identity;
	FlightComp->NotifyTeleported(Mode);
}

void AHeliosSuitPawn::UpdateCameraPresentation(float DeltaTime, const FHeliosFlightTelemetry& Telemetry)
{
	if (!SuitData || !CameraBoom || !FollowCamera)
	{
		return;
	}

	// Interpolate decoupled horizon-damped camera orientation (15% / 55% / 75% body roll blend)
	float RollBlend = SuitData->RollBlend_Precision;
	float TargetFOV = SuitData->FOV_Precision;
	float TargetArmLength = 410.0f;

	if (Telemetry.Mode == EHeliosFlightMode::Cruise)
	{
		RollBlend = SuitData->RollBlend_Cruise;
		TargetFOV = SuitData->FOV_Cruise;
		TargetArmLength = 490.0f;
	}
	else if (Telemetry.Mode == EHeliosFlightMode::Overdrive)
	{
		RollBlend = SuitData->RollBlend_Overdrive;
		TargetFOV = SuitData->FOV_Overdrive;
		TargetArmLength = 560.0f;
	}

	const FQuat HorizonQ = AimQuat;
	const FQuat BlendedQ = FQuat::Slerp(HorizonQ, Telemetry.Attitude, RollBlend).GetNormalized();
	SmoothedCameraQuat = FQuat::Slerp(SmoothedCameraQuat, BlendedQ, FMath::Clamp(DeltaTime * 8.5f, 0.0f, 1.0f)).GetNormalized();

	CameraBoom->SetWorldRotation(SmoothedCameraQuat);
	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, TargetArmLength, DeltaTime, 5.0f);
	FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaTime, 4.5f));
}

void AHeliosSuitPawn::OnCapsuleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	const float MassKg = (SuitData && SuitData->SuitMassKg > 1.0f) ? SuitData->SuitMassKg : 210.0f;
	const float NormalSpeedMS = static_cast<float>(NormalImpulse.Size() * 0.01 / MassKg);
	FlightComp->HandlePhysicsHit(Hit.ImpactNormal, NormalSpeedMS, Hit.ImpactPoint);
}

void AHeliosSuitPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (IA_MovePlanar)
		{
			EIC->BindAction(IA_MovePlanar, ETriggerEvent::Triggered, this, &AHeliosSuitPawn::HandleMovePlanar);
			EIC->BindAction(IA_MovePlanar, ETriggerEvent::Completed, this, &AHeliosSuitPawn::HandleMovePlanarCompleted);
		}
		if (IA_Look)
		{
			EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &AHeliosSuitPawn::HandleLook);
		}
		if (IA_Ascend)
		{
			EIC->BindAction(IA_Ascend, ETriggerEvent::Triggered, this, &AHeliosSuitPawn::HandleAscend);
			EIC->BindAction(IA_Ascend, ETriggerEvent::Completed, this, &AHeliosSuitPawn::HandleAscendCompleted);
		}
		if (IA_DescendBrake)
		{
			EIC->BindAction(IA_DescendBrake, ETriggerEvent::Triggered, this, &AHeliosSuitPawn::HandleDescend);
			EIC->BindAction(IA_DescendBrake, ETriggerEvent::Completed, this, &AHeliosSuitPawn::HandleDescendCompleted);
		}
		if (IA_ModeCruiseToggle)
		{
			EIC->BindAction(IA_ModeCruiseToggle, ETriggerEvent::Started, this, &AHeliosSuitPawn::HandleCruiseToggle);
		}
		if (IA_OverdriveHold)
		{
			EIC->BindAction(IA_OverdriveHold, ETriggerEvent::Started, this, &AHeliosSuitPawn::HandleOverdriveStarted);
			EIC->BindAction(IA_OverdriveHold, ETriggerEvent::Completed, this, &AHeliosSuitPawn::HandleOverdriveCompleted);
		}
		if (IA_RollTrim)
		{
			EIC->BindAction(IA_RollTrim, ETriggerEvent::Triggered, this, &AHeliosSuitPawn::HandleRollTrim);
			EIC->BindAction(IA_RollTrim, ETriggerEvent::Completed, this, &AHeliosSuitPawn::HandleRollTrimCompleted);
		}
		if (IA_QuickDodge)
		{
			EIC->BindAction(IA_QuickDodge, ETriggerEvent::Started, this, &AHeliosSuitPawn::HandleQuickDodge);
		}
		if (IA_CycleAssist)
		{
			EIC->BindAction(IA_CycleAssist, ETriggerEvent::Started, this, &AHeliosSuitPawn::HandleCycleAssist);
		}
	}
}

void AHeliosSuitPawn::HandleMovePlanar(const FInputActionValue& Value)
{
	PendingInput.MovePlanar = Value.Get<FVector2D>();
}

void AHeliosSuitPawn::HandleMovePlanarCompleted(const FInputActionValue& Value)
{
	PendingInput.MovePlanar = FVector2D::ZeroVector;
}

void AHeliosSuitPawn::HandleLook(const FInputActionValue& Value)
{
	const FVector2D LookDelta = Value.Get<FVector2D>();
	const float SensRad = FMath::DegreesToRadians(1.45f);
	const FQuat YawDelta(AimQuat.GetUpVector(), LookDelta.X * SensRad);
	const FQuat PitchDelta(AimQuat.GetRightVector(), -LookDelta.Y * SensRad);
	AimQuat = (PitchDelta * YawDelta * AimQuat).GetNormalized();
}

void AHeliosSuitPawn::HandleAscend(const FInputActionValue& Value)
{
	PendingInput.AscendThrottle = FMath::Clamp(Value.Get<float>(), 0.0f, 1.0f);
}

void AHeliosSuitPawn::HandleAscendCompleted(const FInputActionValue& Value)
{
	PendingInput.AscendThrottle = 0.0f;
}

void AHeliosSuitPawn::HandleDescend(const FInputActionValue& Value)
{
	PendingInput.DescendBrake = FMath::Clamp(Value.Get<float>(), 0.0f, 1.0f);
}

void AHeliosSuitPawn::HandleDescendCompleted(const FInputActionValue& Value)
{
	PendingInput.DescendBrake = 0.0f;
}

void AHeliosSuitPawn::HandleCruiseToggle(const FInputActionValue& Value)
{
	PendingInput.bCruiseRequested = !PendingInput.bCruiseRequested;
}

void AHeliosSuitPawn::HandleOverdriveStarted(const FInputActionValue& Value)
{
	PendingInput.bOverdriveHeld = true;
}

void AHeliosSuitPawn::HandleOverdriveCompleted(const FInputActionValue& Value)
{
	PendingInput.bOverdriveHeld = false;
}

void AHeliosSuitPawn::HandleRollTrim(const FInputActionValue& Value)
{
	PendingInput.RollTrim = FMath::Clamp(Value.Get<float>(), -1.0f, 1.0f);
}

void AHeliosSuitPawn::HandleRollTrimCompleted(const FInputActionValue& Value)
{
	PendingInput.RollTrim = 0.0f;
}

void AHeliosSuitPawn::HandleQuickDodge(const FInputActionValue& Value)
{
	const FVector Fwd = AimQuat.GetForwardVector();
	const FVector Right = AimQuat.GetRightVector();
	FVector Dir = Fwd * PendingInput.MovePlanar.X + Right * PendingInput.MovePlanar.Y;
	if (Dir.IsNearlyZero())
	{
		Dir = Right;
	}
	FlightComp->QueueQuickDodge(Dir);
}

void AHeliosSuitPawn::HandleCycleAssist(const FInputActionValue& Value)
{
	FlightComp->CycleAssistLevel();
}

void AHeliosSuitPawn::InjectEmitterDamage(EHeliosEmitterId EmitterId, float Amount)
{
	ThrusterArray->InjectEmitterDamage(EmitterId, Amount);
}

void AHeliosSuitPawn::RepairSuit()
{
	ThrusterArray->RepairAllEmitters();
	SystemsComp->ResetSystems();
}

void AHeliosSuitPawn::CycleAssistLevel()
{
	FlightComp->CycleAssistLevel();
}
