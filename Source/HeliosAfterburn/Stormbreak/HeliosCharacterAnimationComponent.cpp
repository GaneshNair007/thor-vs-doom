#include "Stormbreak/HeliosCharacterAnimationComponent.h"

UHeliosCharacterAnimationComponent::UHeliosCharacterAnimationComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

EHeliosAbilityPhase UHeliosCharacterAnimationComponent::ClassifyPhase(float NormalizedPhase, const FHeliosAbilityDefinition& Def)
{
	const float P = FMath::Clamp(NormalizedPhase, 0.0f, 1.0f);
	if (P <= 0.0f)                      return EHeliosAbilityPhase::Idle;
	if (P < Def.WindupEnd)              return EHeliosAbilityPhase::Windup;
	if (P < Def.ActiveEnd)              return EHeliosAbilityPhase::Active;
	if (P < Def.ReleaseEnd)             return EHeliosAbilityPhase::Release;
	if (P < Def.FollowThroughEnd)       return EHeliosAbilityPhase::FollowThrough;
	return EHeliosAbilityPhase::Recovery;
}

void UHeliosCharacterAnimationComponent::TriggerAction(const FHeliosAbilityDefinition& Def, bool bRightHand)
{
	ActiveDef = Def;
	ActionElapsedSec = 0.0f;
	bActionPlaying = Def.TotalDurationSec > 0.0f;
	bUseRightHand = bRightHand;
	Snapshot.ActiveAction = Def.AbilityId;
}

void UHeliosCharacterAnimationComponent::ReleaseActiveAction()
{
	bActionPlaying = false;
}

void UHeliosCharacterAnimationComponent::UpdateMotionState(const FVector& VelocityMS, float TurnRateDegS, bool bIsFlying, const FVector& AimTargetWorldUE)
{
	CachedVelocityMS = VelocityMS;
	CachedTurnRateDegS = TurnRateDegS;
	Snapshot.bIsFlying = bIsFlying;
	Snapshot.AimTargetWorldUE = AimTargetWorldUE;
	Snapshot.GroundSpeedRatio = FMath::Clamp(static_cast<float>(VelocityMS.Size2D()) / 12.0f, 0.0f, 1.0f);
}

void UHeliosCharacterAnimationComponent::SetMotionLabPreview(bool bEnable, FName ActionName, float ManualNormalizedPhase)
{
	bPreviewMode = bEnable;
	Snapshot.ActiveAction = ActionName;
	PreviewPhase = FMath::Clamp(ManualNormalizedPhase, 0.0f, 1.0f);
}

void UHeliosCharacterAnimationComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	float TargetWeight = 0.0f;
	float P = 0.0f;

	if (bPreviewMode)
	{
		P = PreviewPhase;
		TargetWeight = 1.0f;
		Snapshot.NormalizedPhase = P;
		Snapshot.PhaseEnum = ClassifyPhase(P, ActiveDef);
	}
	else if (bActionPlaying && ActiveDef.TotalDurationSec > 0.0f)
	{
		ActionElapsedSec += DeltaTime;
		P = FMath::Clamp(ActionElapsedSec / ActiveDef.TotalDurationSec, 0.0f, 1.0f);
		Snapshot.NormalizedPhase = P;
		Snapshot.PhaseEnum = ClassifyPhase(P, ActiveDef);

		// AEGIS-style smooth entry & release envelope (no one-frame snapping)
		const float FadeIn = FMath::SmoothStep(0.0f, FMath::Max(0.05f, ActiveDef.WindupEnd), P);
		const float FadeOut = 1.0f - FMath::SmoothStep(ActiveDef.FollowThroughEnd, 1.0f, P);
		TargetWeight = FadeIn * FadeOut;

		if (P >= 1.0f)
		{
			bActionPlaying = false;
			Snapshot.ActiveAction = NAME_None;
		}
	}
	else
	{
		Snapshot.PhaseEnum = EHeliosAbilityPhase::Idle;
		Snapshot.NormalizedPhase = 0.0f;
	}

	const float BlendRate = TargetWeight > Snapshot.UpperBodyBlendWeight
		? 1.0f / FMath::Max(0.04f, ActiveDef.EnterBlendSec)
		: 1.0f / FMath::Max(0.06f, ActiveDef.ReleaseBlendSec);
	Snapshot.UpperBodyBlendWeight = FMath::FInterpTo(Snapshot.UpperBodyBlendWeight, TargetWeight, DeltaTime, BlendRate);

	// Procedural additive recoil during active/release window (mirrors AEGIS workCycle)
	const bool bInKick = (Snapshot.PhaseEnum == EHeliosAbilityPhase::Active || Snapshot.PhaseEnum == EHeliosAbilityPhase::Release);
	const float TargetRecoil = bInKick ? FMath::Sin(FMath::Clamp((P - ActiveDef.WindupEnd) / FMath::Max(0.05f, ActiveDef.ReleaseEnd - ActiveDef.WindupEnd), 0.0f, 1.0f) * PI) : 0.0f;
	Snapshot.AdditiveRecoil = FMath::FInterpTo(Snapshot.AdditiveRecoil, TargetRecoil, DeltaTime, 18.0f);

	Snapshot.bRightHandIKActive = bUseRightHand && Snapshot.UpperBodyBlendWeight > 0.25f;
	Snapshot.bLeftHandIKActive = !bUseRightHand && Snapshot.UpperBodyBlendWeight > 0.25f;

	// Flight posture & cloak/cape spring-damper fallback
	const float SpeedMS = static_cast<float>(CachedVelocityMS.Size());
	Snapshot.SpinePitchDeg = Snapshot.bIsFlying ? FMath::Clamp(SpeedMS * 0.45f, 0.0f, 38.0f) : Snapshot.GroundSpeedRatio * 10.0f;
	Snapshot.SpineRollDeg = FMath::Clamp(CachedTurnRateDegS * 0.18f, -24.0f, 24.0f);
	const float TargetCapeAngle = Snapshot.bIsFlying
		? FMath::Clamp(18.0f + SpeedMS * 0.55f, 18.0f, 72.0f)
		: FMath::Clamp(6.0f + Snapshot.GroundSpeedRatio * 24.0f, 6.0f, 36.0f);
	Snapshot.CapeFlutterAngleDeg = FMath::FInterpTo(Snapshot.CapeFlutterAngleDeg, TargetCapeAngle, DeltaTime, 8.0f);
}
