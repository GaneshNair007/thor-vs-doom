#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Core/HeliosTypes.h"
#include "HeliosSuitPawn.generated.h"

class UCapsuleComponent;
class USkeletalMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UWorldPartitionStreamingSourceComponent;
class UHeliosSuitDataAsset;
class UHeliosFlightComponent;
class UHeliosThrusterArrayComponent;
class UHeliosSuitSystemsComponent;
class UHeliosCollisionAssistComponent;
class UHeliosTelemetryBridgeComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

/**
 * Root player-controlled powered armour pawn.
 * Owns the physics-simulating capsule, decoupled horizon-damped camera spring arm,
 * Enhanced Input contexts, and all modular Helios simulation components.
 */
UCLASS()
class HELIOSAFTERBURN_API AHeliosSuitPawn : public APawn
{
	GENERATED_BODY()

public:
	AHeliosSuitPawn();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintCallable, Category = "Helios|Debug")
	void InjectEmitterDamage(EHeliosEmitterId EmitterId, float Amount);

	UFUNCTION(BlueprintCallable, Category = "Helios|Debug")
	void RepairSuit();

	UFUNCTION(BlueprintCallable, Category = "Helios|Flight")
	void CycleAssistLevel();

	UFUNCTION(BlueprintPure, Category = "Helios|Flight")
	UHeliosFlightComponent* GetFlightComponent() const { return FlightComp; }

	UFUNCTION(BlueprintPure, Category = "Helios|Flight")
	UHeliosThrusterArrayComponent* GetThrusterArray() const { return ThrusterArray; }

	UFUNCTION(BlueprintPure, Category = "Helios|Flight")
	UHeliosSuitSystemsComponent* GetSystemsComponent() const { return SystemsComp; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void OnCapsuleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	// --- Components ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCapsuleComponent> PhysicsCapsule;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> SuitMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UWorldPartitionStreamingSourceComponent> StreamingSource;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Helios")
	TObjectPtr<UHeliosFlightComponent> FlightComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Helios")
	TObjectPtr<UHeliosThrusterArrayComponent> ThrusterArray;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Helios")
	TObjectPtr<UHeliosSuitSystemsComponent> SystemsComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Helios")
	TObjectPtr<UHeliosCollisionAssistComponent> CollisionAssist;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Helios")
	TObjectPtr<UHeliosTelemetryBridgeComponent> TelemetryBridge;

	// --- Tuning DataAsset ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Helios|Config")
	TObjectPtr<UHeliosSuitDataAsset> SuitData;

	// --- Enhanced Input Assets ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Helios|Input")
	TObjectPtr<UInputMappingContext> IMC_FlightDefault;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Helios|Input")
	TObjectPtr<UInputAction> IA_MovePlanar;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Helios|Input")
	TObjectPtr<UInputAction> IA_Look;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Helios|Input")
	TObjectPtr<UInputAction> IA_Ascend;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Helios|Input")
	TObjectPtr<UInputAction> IA_DescendBrake;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Helios|Input")
	TObjectPtr<UInputAction> IA_ModeCruiseToggle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Helios|Input")
	TObjectPtr<UInputAction> IA_OverdriveHold;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Helios|Input")
	TObjectPtr<UInputAction> IA_RollTrim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Helios|Input")
	TObjectPtr<UInputAction> IA_QuickDodge;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Helios|Input")
	TObjectPtr<UInputAction> IA_CycleAssist;

private:
	void HandleMovePlanar(const FInputActionValue& Value);
	void HandleMovePlanarCompleted(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
	void HandleAscend(const FInputActionValue& Value);
	void HandleAscendCompleted(const FInputActionValue& Value);
	void HandleDescend(const FInputActionValue& Value);
	void HandleDescendCompleted(const FInputActionValue& Value);
	void HandleCruiseToggle(const FInputActionValue& Value);
	void HandleOverdriveStarted(const FInputActionValue& Value);
	void HandleOverdriveCompleted(const FInputActionValue& Value);
	void HandleRollTrim(const FInputActionValue& Value);
	void HandleRollTrimCompleted(const FInputActionValue& Value);
	void HandleQuickDodge(const FInputActionValue& Value);
	void HandleCycleAssist(const FInputActionValue& Value);

	void UpdateFallbackKeyboardMouseInput(float DeltaTime);
	void TeleportToPreset(int32 PresetIndex);
	void UpdateCameraPresentation(float DeltaTime, const FHeliosFlightTelemetry& Telemetry);

	FHeliosFlightInputState PendingInput;
	FQuat AimQuat = FQuat::Identity;
	FQuat SmoothedCameraQuat = FQuat::Identity;
	bool bUseEnhancedInputAssets = false;
};
