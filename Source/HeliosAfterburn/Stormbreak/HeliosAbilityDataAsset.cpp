#include "Stormbreak/HeliosAbilityDataAsset.h"

bool UHeliosAbilityDataAsset::FindAbility(FName AbilityId, FHeliosAbilityDefinition& OutDef) const
{
	for (const FHeliosAbilityDefinition& Def : Abilities)
	{
		if (Def.AbilityId == AbilityId)
		{
			OutDef = Def;
			return true;
		}
	}
	return false;
}

static FHeliosAbilityDefinition MakeAbility(
	FName Id, const TCHAR* Name, EHeliosDamageKind Kind, float Cost, float CD,
	float Damage, float RangeM, float Duration, float Windup, float Active,
	float Release, float Follow, FName Montage)
{
	FHeliosAbilityDefinition D;
	D.AbilityId = Id;
	D.DisplayName = FText::FromString(Name);
	D.DamageKind = Kind;
	D.EnergyCost = Cost;
	D.CooldownSec = CD;
	D.BaseDamage = Damage;
	D.RangeMeters = RangeM;
	D.TotalDurationSec = Duration;
	D.WindupEnd = Windup;
	D.ActiveEnd = Active;
	D.ReleaseEnd = Release;
	D.FollowThroughEnd = Follow;
	D.MontageName = Montage;
	return D;
}

void UHeliosAbilityDataAsset::PopulateDoomDefaults()
{
	HeroId = EHeliosHeroId::Doom;
	Abilities = {
		MakeAbility(TEXT("EnergyPulse"),  TEXT("Latverian Energy Pulse"), EHeliosDamageKind::Energy,   6.0f,  0.28f,  32.0f, 180.0f, 0.42f, 0.20f, 0.36f, 0.56f, 0.80f, TEXT("AM_Doom_EnergyPulse")),
		MakeAbility(TEXT("ForceBarrier"), TEXT("Force Barrier"),          EHeliosDamageKind::Arcane,   12.0f, 1.80f,   0.0f,   6.0f, 0.55f, 0.16f, 0.40f, 0.72f, 0.88f, TEXT("AM_Doom_ShieldCast")),
		MakeAbility(TEXT("Telekinesis"),  TEXT("Telekinetic Grip/Throw"), EHeliosDamageKind::Kinetic,  16.0f, 2.20f,  95.0f, 110.0f, 0.90f, 0.24f, 0.50f, 0.68f, 0.88f, TEXT("AM_Doom_TelekinesisThrow")),
		MakeAbility(TEXT("ArcaneSigils"), TEXT("Arcane Sigils"),          EHeliosDamageKind::Arcane,   22.0f, 5.50f,  75.0f,  85.0f, 0.85f, 0.25f, 0.48f, 0.68f, 0.85f, TEXT("AM_Doom_RuneCast")),
		MakeAbility(TEXT("DoomBlink"),    TEXT("Doom Blink"),             EHeliosDamageKind::Arcane,   18.0f, 3.80f,   0.0f,  65.0f, 0.32f, 0.18f, 0.45f, 0.65f, 0.85f, TEXT("AM_Doom_Blink")),
		MakeAbility(TEXT("DoomFlight"),   TEXT("Arcane-Tech Levitation"), EHeliosDamageKind::Energy,    0.0f, 0.00f,   0.0f,   0.0f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, TEXT("AM_Doom_Flight")),
		MakeAbility(TEXT("DoombotCmd"),   TEXT("Sentinel Protocol"),      EHeliosDamageKind::Kinetic,  25.0f, 8.00f,   0.0f, 120.0f, 0.70f, 0.20f, 0.45f, 0.65f, 0.84f, TEXT("AM_Doom_Summon")),
		MakeAbility(TEXT("DoomUltimate"), TEXT("Latverian Sovereign"),    EHeliosDamageKind::Arcane,   60.0f, 28.0f, 340.0f, 160.0f, 2.20f, 0.32f, 0.58f, 0.74f, 0.90f, TEXT("AM_Doom_Ultimate"))
	};
}

void UHeliosAbilityDataAsset::PopulateThorDefaults()
{
	HeroId = EHeliosHeroId::Thor;
	Abilities = {
		MakeAbility(TEXT("MjolnirThrow"),    TEXT("Mjolnir Throw"),       EHeliosDamageKind::Kinetic,    8.0f,  0.90f, 125.0f, 155.0f, 0.72f, 0.26f, 0.42f, 0.58f, 0.82f, TEXT("AM_Thor_HammerThrow")),
		MakeAbility(TEXT("LightningStrike"), TEXT("Lightning Strike"),    EHeliosDamageKind::Lightning, 18.0f,  2.80f, 145.0f, 180.0f, 0.95f, 0.32f, 0.52f, 0.68f, 0.86f, TEXT("AM_Thor_LightningCast")),
		MakeAbility(TEXT("ChainLightning"),  TEXT("Chain Lightning"),     EHeliosDamageKind::Lightning, 22.0f,  4.20f,  90.0f, 130.0f, 0.78f, 0.24f, 0.46f, 0.64f, 0.84f, TEXT("AM_Thor_ChainLightning")),
		MakeAbility(TEXT("StormField"),      TEXT("Storm Field"),         EHeliosDamageKind::Lightning, 28.0f,  9.00f,  55.0f,  48.0f, 1.00f, 0.26f, 0.50f, 0.70f, 0.88f, TEXT("AM_Thor_StormChannel")),
		MakeAbility(TEXT("Thunderclap"),     TEXT("Thunderclap"),         EHeliosDamageKind::Kinetic,   20.0f,  6.50f, 110.0f,  32.0f, 0.68f, 0.28f, 0.44f, 0.60f, 0.84f, TEXT("AM_Thor_Thunderclap")),
		MakeAbility(TEXT("MjolnirGuard"),    TEXT("Mjolnir Guard"),       EHeliosDamageKind::Kinetic,    5.0f,  0.60f,   0.0f,   4.0f, 0.45f, 0.16f, 0.55f, 0.78f, 0.90f, TEXT("AM_Thor_Guard")),
		MakeAbility(TEXT("LightningDash"),   TEXT("Lightning Dash"),      EHeliosDamageKind::Lightning, 16.0f,  3.20f,  45.0f,  55.0f, 0.38f, 0.14f, 0.48f, 0.68f, 0.86f, TEXT("AM_Thor_Dash")),
		MakeAbility(TEXT("GodOfThunder"),    TEXT("God of Thunder"),      EHeliosDamageKind::Lightning, 65.0f, 30.0f, 380.0f, 140.0f, 2.40f, 0.36f, 0.62f, 0.76f, 0.92f, TEXT("AM_Thor_Ultimate"))
	};
}
