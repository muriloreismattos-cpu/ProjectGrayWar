// Fill out your copyright notice in the Description page of Project Settings.

#include "PGCharacter.h"

#include "PGCODLoadoutComponent.h"

#include "PGCODWeaponDataAsset.h"

#include "Blueprint/WidgetBlueprintLibrary.h"


#include "PGFragGrenade.h"

#include "PGMultiplayerGameMode.h"

#include "PGMultiplayerPlayerState.h"

#include "PGMultiplayerGameState.h"


#include "Camera/CameraComponent.h"

#include "Components/CapsuleComponent.h"

#include "Components/PointLightComponent.h"

#include "Components/StaticMeshComponent.h"

#include "Components/DecalComponent.h"

#include "Components/TextBlock.h"

#include "Components/TextRenderComponent.h"

#include "GameFramework/PlayerController.h"

#include "GameFramework/CharacterMovementComponent.h"

#include "GameFramework/DamageType.h"

#include "Engine/LocalPlayer.h"

#include "Engine/World.h"

#include "UObject/ConstructorHelpers.h"

#include "DrawDebugHelpers.h"

#include "Kismet/GameplayStatics.h"

#include "Blueprint/UserWidget.h"

#include "Sound/SoundBase.h"

#include "Materials/MaterialInterface.h"


#include "EnhancedInputSubsystems.h"

#include "EnhancedInputComponent.h"

#include "InputMappingContext.h"

#include "InputAction.h"

#include "InputCoreTypes.h"


#include "PGTargetDummy.h"

#include "PGEnemyBot.h"

#include "PGExplosiveBarrel.h"

#include "PGDestructibleCover.h"

#include "Blueprint/WidgetLayoutLibrary.h"

#include "UObject/UnrealType.h"

#include "UObject/SoftObjectPtr.h"

#include "Math/UnrealMathUtility.h"

#include <initializer_list>
#include "UObject/UObjectGlobals.h"

#include "GameFramework/PlayerState.h"

namespace
{
	bool PG55BReadNumericConfigProperty(const FPGWeaponConfig& Config, FProperty* Property, float& OutValue)
	{
		if (!Property)
		{
			return false;
		}

		if (FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
		{
			OutValue = FloatProperty->GetPropertyValue_InContainer(&Config);
			return true;
		}

		if (FDoubleProperty* DoubleProperty = CastField<FDoubleProperty>(Property))
		{
			OutValue = static_cast<float>(DoubleProperty->GetPropertyValue_InContainer(&Config));
			return true;
		}

		if (FIntProperty* IntProperty = CastField<FIntProperty>(Property))
		{
			OutValue = static_cast<float>(IntProperty->GetPropertyValue_InContainer(&Config));
			return true;
		}

		return false;
	}

	bool PG55BWriteNumericConfigProperty(FPGWeaponConfig& Config, FProperty* Property, float NewValue)
	{
		if (!Property)
		{
			return false;
		}

		if (FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
		{
			FloatProperty->SetPropertyValue_InContainer(&Config, NewValue);
			return true;
		}

		if (FDoubleProperty* DoubleProperty = CastField<FDoubleProperty>(Property))
		{
			DoubleProperty->SetPropertyValue_InContainer(&Config, static_cast<double>(NewValue));
			return true;
		}

		if (FIntProperty* IntProperty = CastField<FIntProperty>(Property))
		{
			IntProperty->SetPropertyValue_InContainer(&Config, FMath::RoundToInt(NewValue));
			return true;
		}

		return false;
	}

	bool PG55BNameContainsAny(const FString& LowerName, std::initializer_list<const TCHAR*> Tokens)
	{
		for (const TCHAR* Token : Tokens)
		{
			if (Token && LowerName.Contains(FString(Token).ToLower()))
			{
				return true;
			}
		}

		return false;
	}

	bool PG55BScaleNumericFieldsBySemanticName(
		FPGWeaponConfig& Config,
		std::initializer_list<const TCHAR*> RequiredAnyTokens,
		std::initializer_list<const TCHAR*> ExtraAnyTokens,
		std::initializer_list<const TCHAR*> ExcludedTokens,
		float Multiplier,
		const FString& DebugReason)
	{
		bool bChangedAny = false;

		for (TFieldIterator<FProperty> It(FPGWeaponConfig::StaticStruct()); It; ++It)
		{
			FProperty* Property = *It;
			if (!Property)
			{
				continue;
			}

			const FString LowerName = Property->GetName().ToLower();

			if (!PG55BNameContainsAny(LowerName, RequiredAnyTokens))
			{
				continue;
			}

			if (ExtraAnyTokens.size() > 0 && !PG55BNameContainsAny(LowerName, ExtraAnyTokens))
			{
				continue;
			}

			if (PG55BNameContainsAny(LowerName, ExcludedTokens))
			{
				continue;
			}

			float OldValue = 0.0f;
			if (!PG55BReadNumericConfigProperty(Config, Property, OldValue))
			{
				continue;
			}

			const float NewValue = OldValue * Multiplier;
			if (PG55BWriteNumericConfigProperty(Config, Property, NewValue))
			{
				bChangedAny = true;
				UE_LOG(LogTemp, Warning, TEXT("Package55B modified %s: %s %.3f -> %.3f"), *DebugReason, *Property->GetName(), OldValue, NewValue);
			}
		}

		return bChangedAny;
	}

	bool PG55BAddNumericFieldsBySemanticName(
		FPGWeaponConfig& Config,
		std::initializer_list<const TCHAR*> RequiredAnyTokens,
		std::initializer_list<const TCHAR*> ExcludedTokens,
		float Addend,
		const FString& DebugReason)
	{
		bool bChangedAny = false;

		for (TFieldIterator<FProperty> It(FPGWeaponConfig::StaticStruct()); It; ++It)
		{
			FProperty* Property = *It;
			if (!Property)
			{
				continue;
			}

			const FString LowerName = Property->GetName().ToLower();

			if (!PG55BNameContainsAny(LowerName, RequiredAnyTokens))
			{
				continue;
			}

			if (PG55BNameContainsAny(LowerName, ExcludedTokens))
			{
				continue;
			}

			float OldValue = 0.0f;
			if (!PG55BReadNumericConfigProperty(Config, Property, OldValue))
			{
				continue;
			}

			const float NewValue = OldValue + Addend;
			if (PG55BWriteNumericConfigProperty(Config, Property, NewValue))
			{
				bChangedAny = true;
				UE_LOG(LogTemp, Warning, TEXT("Package55B modified %s: %s %.3f -> %.3f"), *DebugReason, *Property->GetName(), OldValue, NewValue);
			}
		}

		return bChangedAny;
	}
bool PG55BApplyModifierAssetToConfig(UObject* ModifierAsset, FPGWeaponConfig& Config, int32 SlotIndex, bool bPerk)
	{
		if (!ModifierAsset)
		{
			return false;
		}

		const FString AssetName = ModifierAsset->GetName();
		const FString LowerAssetName = AssetName.ToLower();
		bool bApplied = false;

		if (LowerAssetName.Contains(TEXT("quickdraw")) || LowerAssetName.Contains(TEXT("quick_draw")))
		{
			// Package55C semantic rule:
			// Time/Duration/Delay fields get smaller. Speed/Rate/Interp fields get bigger.
			bApplied |= PG55BScaleNumericFieldsBySemanticName(Config, { TEXT("ads"), TEXT("aim") }, { TEXT("time"), TEXT("duration"), TEXT("delay") }, { TEXT("damage"), TEXT("speed"), TEXT("rate") }, 0.80f, TEXT("Quickdraw ADS Time"));
			bApplied |= PG55BScaleNumericFieldsBySemanticName(Config, { TEXT("sprintout"), TEXT("sprint_out") }, { TEXT("delay"), TEXT("time"), TEXT("duration") }, { TEXT("damage"), TEXT("speed"), TEXT("rate") }, 0.80f, TEXT("Quickdraw SprintOut Delay"));
			bApplied |= PG55BScaleNumericFieldsBySemanticName(Config, { TEXT("switch"), TEXT("equip") }, { TEXT("time"), TEXT("duration"), TEXT("delay") }, { TEXT("damage"), TEXT("speed"), TEXT("rate"), TEXT("interp") }, 0.85f, TEXT("Quickdraw Switch Time"));
			bApplied |= PG55BScaleNumericFieldsBySemanticName(Config, { TEXT("switch"), TEXT("equip") }, { TEXT("speed"), TEXT("rate"), TEXT("interp") }, { TEXT("damage"), TEXT("time"), TEXT("duration"), TEXT("delay") }, 1.15f, TEXT("Quickdraw Switch Speed"));
		}
		else if (LowerAssetName.Contains(TEXT("reddot")) || LowerAssetName.Contains(TEXT("red_dot")) || LowerAssetName.Contains(TEXT("red dot")))
		{
			// Accuracy penalties/spread values go down.
			bApplied |= PG55BScaleNumericFieldsBySemanticName(Config, { TEXT("spread"), TEXT("bloom"), TEXT("sway") }, {}, { TEXT("damage"), TEXT("speed"), TEXT("recovery"), TEXT("rate"), TEXT("interp") }, 0.85f, TEXT("RedDot Accuracy Penalty"));
			// Recovery speed/rate goes up.
			bApplied |= PG55BScaleNumericFieldsBySemanticName(Config, { TEXT("spread"), TEXT("bloom"), TEXT("sway") }, { TEXT("speed"), TEXT("recovery"), TEXT("rate") }, { TEXT("damage"), TEXT("time"), TEXT("duration"), TEXT("delay") }, 1.15f, TEXT("RedDot Accuracy Recovery Speed"));
		}
		else if (LowerAssetName.Contains(TEXT("fasthands")) || LowerAssetName.Contains(TEXT("fast_hands")) || LowerAssetName.Contains(TEXT("fast hands")))
		{
			// Reload/switch durations go down.
			bApplied |= PG55BScaleNumericFieldsBySemanticName(Config, { TEXT("reload") }, { TEXT("time"), TEXT("duration"), TEXT("delay") }, { TEXT("damage"), TEXT("speed"), TEXT("rate") }, 0.75f, TEXT("FastHands Reload Time"));
			bApplied |= PG55BScaleNumericFieldsBySemanticName(Config, { TEXT("switch"), TEXT("equip") }, { TEXT("time"), TEXT("duration"), TEXT("delay") }, { TEXT("damage"), TEXT("speed"), TEXT("rate"), TEXT("interp") }, 0.80f, TEXT("FastHands Switch Time"));
			// Speed/rate/interp values go up.
			bApplied |= PG55BScaleNumericFieldsBySemanticName(Config, { TEXT("reload") }, { TEXT("speed"), TEXT("rate"), TEXT("interp") }, { TEXT("damage"), TEXT("time"), TEXT("duration"), TEXT("delay") }, 1.25f, TEXT("FastHands Reload Speed"));
			bApplied |= PG55BScaleNumericFieldsBySemanticName(Config, { TEXT("switch"), TEXT("equip") }, { TEXT("speed"), TEXT("rate"), TEXT("interp") }, { TEXT("damage"), TEXT("time"), TEXT("duration"), TEXT("delay") }, 1.20f, TEXT("FastHands Switch Speed"));
		}

		// Generic explicit multiplier support if the Data Asset later gains fields.
		for (TFieldIterator<FProperty> It(ModifierAsset->GetClass()); It; ++It)
		{
			FProperty* Property = *It;
			if (!Property)
			{
				continue;
			}

			const FString LowerPropName = Property->GetName().ToLower();
			float Value = 0.0f;
			bool bHasNumericValue = false;

			if (FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
			{
				Value = FloatProperty->GetPropertyValue_InContainer(ModifierAsset);
				bHasNumericValue = true;
			}
			else if (FDoubleProperty* DoubleProperty = CastField<FDoubleProperty>(Property))
			{
				Value = static_cast<float>(DoubleProperty->GetPropertyValue_InContainer(ModifierAsset));
				bHasNumericValue = true;
			}
			else if (FIntProperty* IntProperty = CastField<FIntProperty>(Property))
			{
				Value = static_cast<float>(IntProperty->GetPropertyValue_InContainer(ModifierAsset));
				bHasNumericValue = true;
			}

			if (!bHasNumericValue)
			{
				continue;
			}

			if (LowerPropName.Contains(TEXT("reload")) && LowerPropName.Contains(TEXT("mult")))
			{
				bApplied |= PG55BScaleNumericFieldsBySemanticName(Config, { TEXT("reload") }, { TEXT("time"), TEXT("duration"), TEXT("delay") }, { TEXT("damage"), TEXT("speed"), TEXT("rate") }, Value, TEXT("Explicit ReloadTimeMultiplier"));
			}
			else if ((LowerPropName.Contains(TEXT("ads")) || LowerPropName.Contains(TEXT("aim"))) && LowerPropName.Contains(TEXT("mult")))
			{
				bApplied |= PG55BScaleNumericFieldsBySemanticName(Config, { TEXT("ads"), TEXT("aim") }, { TEXT("time"), TEXT("duration"), TEXT("delay") }, { TEXT("damage"), TEXT("speed"), TEXT("rate") }, Value, TEXT("Explicit ADSTimeMultiplier"));
			}
			else if (LowerPropName.Contains(TEXT("spread")) && LowerPropName.Contains(TEXT("mult")))
			{
				bApplied |= PG55BScaleNumericFieldsBySemanticName(Config, { TEXT("spread"), TEXT("bloom"), TEXT("sway") }, {}, { TEXT("damage"), TEXT("speed"), TEXT("recovery"), TEXT("rate"), TEXT("interp") }, Value, TEXT("Explicit SpreadMultiplier"));
			}
			else if (LowerPropName.Contains(TEXT("recoil")) && LowerPropName.Contains(TEXT("mult")))
			{
				bApplied |= PG55BScaleNumericFieldsBySemanticName(Config, { TEXT("recoil") }, {}, { TEXT("damage"), TEXT("speed"), TEXT("recovery"), TEXT("rate"), TEXT("interp") }, Value, TEXT("Explicit RecoilMultiplier"));
			}
			else if (LowerPropName.Contains(TEXT("mag")) && LowerPropName.Contains(TEXT("bonus")))
			{
				bApplied |= PG55BAddNumericFieldsBySemanticName(Config, { TEXT("mag"), TEXT("clip") }, { TEXT("damage") }, Value, TEXT("Explicit MagazineBonus"));
			}
			else if (LowerPropName.Contains(TEXT("reserve")) && LowerPropName.Contains(TEXT("bonus")))
			{
				bApplied |= PG55BAddNumericFieldsBySemanticName(Config, { TEXT("reserve") }, { TEXT("damage") }, Value, TEXT("Explicit ReserveBonus"));
			}
		}

		UE_LOG(LogTemp, Warning, TEXT("Package55C %s applied to slot %d: %s | ChangedStats: %s"), bPerk ? TEXT("perk") : TEXT("attachment"), SlotIndex, *AssetName, bApplied ? TEXT("YES") : TEXT("NO_MATCHING_RUNTIME_FIELDS"));
		return bApplied;
	}

}


// PG COD recoil policy note:
// ADS must not use the old CS-style viewmodel spray.
// Current step disables old recoil impulses during ADS.
// Next step can add camera/control recoil that keeps sights aligned like classic COD.

// PG COD ADS true aim policy package 107:
// ADS must be true aim like classic COD.
// No fire camera shake in ADS, no ADS spread bloom, and final Tick locks camera/weapon alignment.

// PG COD ADS absolute true aim policy package 108:
// In ADS, bullets use a single camera-centered trace, spread bloom is zero,
// fire camera shake is disabled, recoil recovery is cleared, and the ADS viewmodel is locked.
// This is intended to stop CS-style shots climbing above the ADS sight.

namespace
{
	int32 PG59ReadIntFromObject(const UObject* Object, std::initializer_list<const TCHAR*> Names, int32 DefaultValue)
	{
		if (!Object)
		{
			return DefaultValue;
		}

		for (const TCHAR* Name : Names)
		{
			if (!Name)
			{
				continue;
			}

			FProperty* Property = FindFProperty<FProperty>(Object->GetClass(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FIntProperty* IntProperty = CastField<FIntProperty>(Property))
			{
				return IntProperty->GetPropertyValue_InContainer(Object);
			}

			if (FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
			{
				return FMath::RoundToInt(FloatProperty->GetPropertyValue_InContainer(Object));
			}

			if (FDoubleProperty* DoubleProperty = CastField<FDoubleProperty>(Property))
			{
				return FMath::RoundToInt(static_cast<float>(DoubleProperty->GetPropertyValue_InContainer(Object)));
			}
		}

		return DefaultValue;
	}
}
APGCharacter::APGCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	SetReplicates(true);
	SetReplicateMovement(true);

	CODLoadoutComponent = CreateDefaultSubobject<UPGCODLoadoutComponent>(TEXT("CODLoadoutComponent"));
	PrimaryCODWeaponDataAsset = nullptr;
	SecondaryCODWeaponDataAsset = nullptr;

	WalkSpeed = 600.0f;
	SprintSpeed = 820.0f;
	AimWalkSpeed = 420.0f;
	ReloadWalkSpeed = 420.0f;
	CrouchWalkSpeed = 300.0f;

	SprintOutFireDelay = 0.12f;
	LastSprintEndTime = -999.0f;

	TargetLeanDirection = 0.0f;
	CurrentLeanDirection = 0.0f;
	LeanCameraRollDegrees = 7.5f;
	LeanCameraSideOffset = 14.0f;
	LeanWeaponSideOffset = 2.5f;
	LeanWeaponRollDegrees = -5.0f;
	LeanInterpSpeed = 10.0f;
	LeanWalkSpeedMultiplier = 0.82f;
	LeanSpreadPenaltyDegrees = 0.25f;

	MaxStamina = 100.0f;
	CurrentStamina = MaxStamina;
	SprintStaminaDrainPerSecond = 22.0f;
	SprintStaminaDrainMultiplier = 1.0f;
	StaminaRegenPerSecond = 18.0f;
	StaminaRegenDelay = 0.75f;
	MinStaminaToStartSprint = 12.0f;
	bStaminaExhausted = false;

	bIsSliding = false;
	SlideSpeed = 1050.0f;
	SlideDuration = 0.55f;
	SlideCooldown = 0.65f;
	SlideStaminaCost = 18.0f;
	SlideFrictionMultiplier = 0.35f;
	SlideStartTime = -999.0f;
	LastSlideTime = -999.0f;
	DefaultBrakingFrictionFactor = 2.0f;
	SlideDirection = FVector::ZeroVector;
 
	// Look sensitivity tuning
	LookSensitivity = 1.0f;
	AimLookSensitivity = 0.55f;

	NormalFOV = 90.0f;
	SprintFOV = 96.0f;
	AimFOV = 78.0f;
	TargetFOV = NormalFOV;
	FOVInterpSpeed = 8.0f;

	// Current weapon config - MP7 for now
	CurrentWeaponConfig.WeaponName = TEXT("MP7");
	CurrentWeaponConfig.FireRate = 10.0f;
	CurrentWeaponConfig.bAutomaticFire = true;

	// Handling da MP7
	CurrentWeaponConfig.WeaponWalkSpeed = 610.0f;
	CurrentWeaponConfig.WeaponSprintSpeed = 840.0f;
	CurrentWeaponConfig.WeaponAimWalkSpeed = 455.0f;
	CurrentWeaponConfig.WeaponReloadWalkSpeed = 470.0f;
	CurrentWeaponConfig.WeaponCrouchWalkSpeed = 330.0f;
	CurrentWeaponConfig.SprintOutFireDelay = 0.10f;
	CurrentWeaponConfig.WeaponAimInterpSpeed = 17.0f;
	CurrentWeaponConfig.WeaponSwitchDuration = 0.34f;
	CurrentWeaponConfig.WeaponSwitchInterpSpeed = 14.5f;

	CurrentWeaponConfig.LeanCameraRollDegrees = 7.0f;
	CurrentWeaponConfig.LeanCameraSideOffset = 15.0f;
	CurrentWeaponConfig.LeanWeaponSideOffset = 2.5f;
	CurrentWeaponConfig.LeanWeaponRollDegrees = -5.0f;
	CurrentWeaponConfig.LeanInterpSpeed = 12.5f;
	CurrentWeaponConfig.LeanWalkSpeedMultiplier = 0.84f;
	CurrentWeaponConfig.LeanSpreadPenaltyDegrees = 0.22f;

	CurrentWeaponConfig.SprintStaminaDrainMultiplier = 0.90f;

	CurrentWeaponConfig.SlideSpeed = 1120.0f;
	CurrentWeaponConfig.SlideDuration = 0.58f;
	CurrentWeaponConfig.SlideCooldown = 0.55f;
	CurrentWeaponConfig.SlideStaminaCost = 16.0f;
	CurrentWeaponConfig.SlideFrictionMultiplier = 0.30f;

	CurrentWeaponConfig.MagazineSize = 30;
	CurrentWeaponConfig.InitialReserveAmmo = 90;
	CurrentWeaponConfig.ReloadDuration = 2.2f;
	CurrentWeaponConfig.TacticalReloadDuration = 1.8f;
	CurrentWeaponConfig.EmptyReloadDuration = 2.35f;

	CurrentWeaponConfig.Damage = 34.0f;
	CurrentWeaponConfig.MinimumDamage = 18.0f;
	CurrentWeaponConfig.DamageFalloffStart = 1800.0f;
	CurrentWeaponConfig.DamageFalloffEnd = 6500.0f;
	CurrentWeaponConfig.HeadshotMultiplier = 2.0f;

	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	CurrentWeaponConfig.HipFireSpreadDegrees = 2.0f;
	CurrentWeaponConfig.AimSpreadDegrees =  0.0f;
	CurrentWeaponConfig.SprintSpreadDegrees = 5.0f;

	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	CurrentWeaponConfig.MoveSpreadPenaltyDegrees = 0.95f;
	CurrentWeaponConfig.AirSpreadPenaltyDegrees = 3.0f;
	CurrentWeaponConfig.AimMovementSpreadMultiplier = 0.35f;
	CurrentWeaponConfig.CrouchSpreadMultiplier = 0.74f;

	CurrentWeaponConfig.CrosshairMinScale = 1.0f;
	CurrentWeaponConfig.CrosshairMaxScale = 1.95f;
	CurrentWeaponConfig.CrosshairSpreadScaleMultiplier = 0.17f;

	// Spread bloom da MP7
	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	CurrentWeaponConfig.SpreadIncreasePerShot = 0.18f;
	CurrentWeaponConfig.MaxSpreadBloomDegrees = 3.0f;
	CurrentWeaponConfig.SpreadRecoverySpeed = 5.5f;

	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	CurrentWeaponConfig.CameraRecoilPitch = 0.38f;
	CurrentWeaponConfig.CameraRecoilYawMin = -0.13f;
	CurrentWeaponConfig.CameraRecoilYawMax = 0.13f;
	CurrentWeaponConfig.VisualKickBack = -3.2f;
	CurrentWeaponConfig.VisualKickUp = 1.6f;
	CurrentWeaponConfig.VisualPitchKick = -1.6f;
	CurrentWeaponConfig.VisualYawKick = 0.55f;

	CurrentWeaponConfig.RecoilRecoveryPercent = 0.50f;
	CurrentWeaponConfig.RecoilRecoveryDelay = 0.055f;
	CurrentWeaponConfig.RecoilRecoverySpeed = 7.5f;

	// Feedback da MP7
	CurrentWeaponConfig.FireSoundVolume = 0.34f;
	CurrentWeaponConfig.FireSoundPitch = 1.08f;
	CurrentWeaponConfig.MuzzleFlashIntensity = 4200.0f;
	CurrentWeaponConfig.MuzzleFlashRadius = 75.0f;
	CurrentWeaponConfig.MuzzleFlashTime = 0.035f;

	CurrentWeaponConfig.FireCameraShakeDuration = 0.055f;
	CurrentWeaponConfig.FireCameraShakeAmount = 0.28f;
	CurrentWeaponConfig.FireCameraShakeFrequency = 58.0f;

	FireRange = 10000.0f;
	bCurrentWeaponAutomaticFire = true;
	ApplyWeaponConfig();

	CurrentWeaponSlotIndex = 0;
	InitializeWeaponInventory();

	LastFireTime = -TimeBetweenShots;
	bIsFiring = false;
	bIsSprinting = false;
	bIsAiming = false;
	bADSFireLockActive = false;
	ADSFireLockRotation = FRotator::ZeroRotator;
	LastManualLookInputTime = -999.0f;
	bIsReloading = false;

	// Weapon switch state
	PendingWeaponConfig = CurrentWeaponConfig;
	bIsSwitchingWeapon = false;
	WeaponSwitchDuration = 0.45f;
	WeaponSwitchStartTime = 0.0f;

	MoveSpreadPenaltyDegrees = 0.85f;
	AirSpreadPenaltyDegrees = 2.5f;
	AimMovementSpreadMultiplier = 0.35f;
	CrouchSpreadMultiplier = 0.72f;

	CrosshairMinScale = 1.0f;
	CrosshairMaxScale = 1.85f;
	CrosshairSpreadScaleMultiplier = 0.16f;
	CurrentCrosshairScale = 1.0f;
	CrosshairInterpSpeed = 14.0f;

	CurrentSpreadBloomDegrees = 0.0f;
	SpreadIncreasePerShot = 0.18f;
	MaxSpreadBloomDegrees = 3.0f;
	SpreadRecoverySpeed = 5.5f;

	// Magazine reload visual animation
	ReloadStartTime = 0.0f;

	MagazineRestLocation = FVector::ZeroVector;

	// Z negativo geralmente desce o carregador.
	// Se no teste ele subir, troque para FVector(0.0f, 0.0f, 18.0f).
	MagazineReloadLocation = FVector(0.0f, 0.0f, -30.0f);

	MagazineDropStartTime = 0.20f;
	MagazineDropDuration = 0.18f;
	MagazineInsertStartTime = 0.95f;
	MagazineInsertDuration = 0.22f;

	// Debug do tiro
	// false = jogo limpo, sem linhas/pontos de debug
	// true = mostra line trace e ponto de impacto
	bShowDebugFire = false;

	// Muzzle flash tuning
	MuzzleFlashDuration = 0.04f;
	CurrentFireSoundVolume = 0.35f;
	CurrentFireSoundPitch = 1.0f;
	CurrentMuzzleFlashIntensity = 4500.0f;
	CurrentMuzzleFlashRadius = 90.0f;

	FireCameraShakeDuration = 0.06f;
	FireCameraShakeAmount = 0.35f;
	FireCameraShakeFrequency = 55.0f;
	CurrentFireCameraShakeTime = 0.0f;
	ActiveFireCameraShakeDuration = FireCameraShakeDuration;

	FireSound = nullptr;

	static ConstructorHelpers::FObjectFinder<USoundBase> FireSoundObj(
		TEXT("/Game/Audio/S_Gunshot.S_Gunshot")
	);

	if (FireSoundObj.Succeeded())
	{
		FireSound = FireSoundObj.Object;
	}

	HitMarkerSound = nullptr;

	static ConstructorHelpers::FObjectFinder<USoundBase> HitMarkerSoundObj(
		TEXT("/Game/Audio/S_HitMarker.S_HitMarker")
	);

	if (HitMarkerSoundObj.Succeeded())
	{
		HitMarkerSound = HitMarkerSoundObj.Object;
	}

	ReloadSound = nullptr;

	static ConstructorHelpers::FObjectFinder<USoundBase> ReloadSoundObj(
		TEXT("/Game/Audio/S_Reload.S_Reload")
	);

	if (ReloadSoundObj.Succeeded())
	{
		ReloadSound = ReloadSoundObj.Object;
	}

	EmptyClickSound = nullptr;

	static ConstructorHelpers::FObjectFinder<USoundBase> EmptyClickSoundObj(
		TEXT("/Game/Audio/S_EmptyClick.S_EmptyClick")
	);

	if (EmptyClickSoundObj.Succeeded())
	{
		EmptyClickSound = EmptyClickSoundObj.Object;
	}

	EmptyClickCooldown = 0.25f;
	LastEmptyClickTime = -EmptyClickCooldown;

	// Bullet hole decal
	BulletHoleDecal = nullptr;
	BulletHoleSize = FVector(24.0f, 28.0f, 28.0f);
	BulletHoleLifeSpan = 20.0f;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BulletHoleDecalObj(
		TEXT("/Game/Materials/M_BulletHole.M_BulletHole")
	);

	if (BulletHoleDecalObj.Succeeded())
	{
		BulletHoleDecal = BulletHoleDecalObj.Object;
	}

	// Camera recoil tuning
	RecoilPitch = 0.45f;
	RecoilYawMin = -0.15f;
	RecoilYawMax = 0.15f;

	// Camera recoil recovery tuning
	RecoilRecoveryPercent = 0.55f;
	RecoilRecoveryDelay = 0.065f;
	RecoilRecoverySpeed = 8.0f;
	PendingRecoilRecoveryPitch = 0.0f;
	PendingRecoilRecoveryYaw = 0.0f;
	LastRecoilTime = -999.0f;

	// Weapon visual recoil tuning
	WeaponRestLocation = FVector(28.0f, 24.0f, -25.0f);
	WeaponRestRotation = FRotator(0.0f, 90.0f, 0.0f);

	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	WeaponReloadLocation = FVector(18.0f, 30.0f, -45.0f);
	WeaponReloadRotation = FRotator(-12.0f, 105.0f, 8.0f);

	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	// Y = esquerda/direita
	// Z = cima/baixo
	WeaponAimLocation = FVector(33.0f, 0.0f, -33.0f);
	WeaponAimRotation = FRotator(0.0f, 90.0f, 0.0f);

	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	// Y = esquerda/direita
	// Z = cima/baixo
	WeaponSprintLocation = FVector(20.0f, -4.0f, -36.0f);
	WeaponSprintRotation = FRotator(8.0f, 78.0f, -18.0f);

	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	WeaponSwitchLocation = FVector(18.0f, 20.0f, -55.0f);
	WeaponSwitchRotation = FRotator(-18.0f, 105.0f, 10.0f);

	WeaponVisualReturnSpeed = 18.0f;
	WeaponReloadInterpSpeed = 8.0f;
	WeaponAimInterpSpeed = 14.0f;
	WeaponSprintInterpSpeed = 10.0f;
	WeaponSwitchInterpSpeed = 12.0f;
	WeaponVisualKickBack = -4.0f;
	WeaponVisualKickUp = 2.0f;
	WeaponVisualPitchKick = -2.0f;
	WeaponVisualYawKick = 0.7f;

	// Weapon bob tuning
	WeaponBobTime = 0.0f;
	WeaponBobWalkSpeed = 8.5f;
	WeaponBobSprintSpeed = 13.5f;
	WeaponBobWalkAmount = 1.15f;
	WeaponBobSprintAmount = 2.0f;
	WeaponBobInterpSpeed = 10.0f;

	// Weapon sway tuning
	WeaponSwayTargetYaw = 0.0f;
	WeaponSwayTargetPitch = 0.0f;
	WeaponSwayCurrentYaw = 0.0f;
	WeaponSwayCurrentPitch = 0.0f;

	WeaponSwayAmount = 1.8f;
	WeaponSwayMaxAmount = 3.0f;
	WeaponSwayInterpSpeed = 12.0f;
	WeaponSwayReturnSpeed = 8.0f;

	// Crosshair UI
	CrosshairWidget = nullptr;
	CrosshairWidgetClass = nullptr;

	// Ammo HUD UI
	AmmoHUDWidget = nullptr;
	AmmoHUDWidgetClass = nullptr;
	AmmoText = nullptr;
	ReloadText = nullptr;

	// Hitmarker UI
	HitMarkerWidget = nullptr;
	HitMarkerDisplayTime = 0.08f;
	HeadshotHitMarkerDisplayTime = 0.13f;
	KillHitMarkerDisplayTime = 0.18f;
	NormalHitMarkerScale = 1.0f;
	HeadshotHitMarkerScale = 1.45f;
	KillHitMarkerScale = 1.85f;

	ShotsFired = 0;
	ShotsHit = 0;
	HeadshotHits = 0;
	Kills = 0;
	TotalDamageDealt = 0.0f;

	TotalScore = 0;
	CurrentKillStreak = 0;
	BestKillStreak = 0;

	MaxHealth = 100.0f;
	CurrentHealth = MaxHealth;
	MaxArmor = 100.0f;
	CurrentArmor = 0.0f;
	ArmorDamageAbsorption = 0.65f;
	DeathRespawnDelay = 2.5f;
	bIsDead = false;
	SpawnProtectionDuration = 2.25f;
	SpawnProtectionEndTime = -999.0f;
	bSpawnProtectionActive = false;
	PlayerDeaths = 0;
	bIsInvulnerable = false;
	RespawnInvulnerabilityTime = 2.0f;
	LastDamageFeedbackTime = -999.0f;
	DamageFeedbackDuration = 0.45f;
	RespawnLocation = FVector::ZeroVector;
	RespawnRotation = FRotator::ZeroRotator;

	FragGrenadeClass = APGFragGrenade::StaticClass();
	FragGrenadeCount = 2;
	MaxFragGrenadeCount = 2;
	FragThrowCooldown = 0.65f;
	LastFragThrowTime = -999.0f;
	FragThrowSpeed = 1250.0f;

	static ConstructorHelpers::FClassFinder<UUserWidget> HitMarkerWidgetObj(
		TEXT("/Game/UI/WBP_HitMarker")
	);

	if (HitMarkerWidgetObj.Succeeded())
	{
		HitMarkerWidgetClass = HitMarkerWidgetObj.Class;
	}

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	GetCharacterMovement()->SetCrouchedHalfHeight(48.0f);
	GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchWalkSpeed;

	GetCharacterMovement()->MaxAcceleration = 8192.0f;
	GetCharacterMovement()->BrakingDecelerationWalking = 8192.0f;
	GetCharacterMovement()->GroundFriction = 12.0f;
	DefaultBrakingFrictionFactor = GetCharacterMovement()->BrakingFrictionFactor;

	GetCharacterMovement()->JumpZVelocity = 390.0f;
	GetCharacterMovement()->AirControl = 0.18f;


	// PG multiplayer hitbox: capsule blocks Visibility traces
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetCapsuleComponent()->SetGenerateOverlapEvents(true);

	UE_LOG(LogTemp, Warning, TEXT("PG multiplayer hitbox: capsule blocks Visibility traces"));
	// First person camera
	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	CameraRestLocation = FVector(0.0f, 0.0f, 64.0f);
	FirstPersonCamera->SetRelativeLocation(CameraRestLocation);
	FirstPersonCamera->bUsePawnControlRotation = true;
	FirstPersonCamera->SetFieldOfView(NormalFOV);


	// Temporary visible body for multiplayer tests.
	// Owner does not see this proxy, but other players can see and shoot the capsule.
	MultiplayerDebugBodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MultiplayerDebugBodyMesh"));
	MultiplayerDebugBodyMesh->SetupAttachment(GetCapsuleComponent());
	MultiplayerDebugBodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
	MultiplayerDebugBodyMesh->SetRelativeRotation(FRotator::ZeroRotator);
	MultiplayerDebugBodyMesh->SetRelativeScale3D(FVector(0.45f, 0.45f, 1.45f));
	MultiplayerDebugBodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MultiplayerDebugBodyMesh->SetCastShadow(true);
	MultiplayerDebugBodyMesh->SetOwnerNoSee(true);
	MultiplayerDebugBodyMesh->SetOnlyOwnerSee(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> MultiplayerDebugBodyMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (MultiplayerDebugBodyMeshObj.Succeeded())
	{
		MultiplayerDebugBodyMesh->SetStaticMesh(MultiplayerDebugBodyMeshObj.Object);
	MultiplayerTeamLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MultiplayerTeamLight"));
	MultiplayerTeamLight->SetupAttachment(GetCapsuleComponent());
	MultiplayerTeamLight->SetRelativeLocation(FVector(0.0f, 0.0f, 105.0f));
	MultiplayerTeamLight->SetIntensity(900.0f);
	MultiplayerTeamLight->SetAttenuationRadius(260.0f);

	MultiplayerNameText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("MultiplayerNameText"));
	MultiplayerNameText->SetupAttachment(GetCapsuleComponent());
	MultiplayerNameText->SetRelativeLocation(FVector(0.0f, 0.0f, 118.0f));
	MultiplayerNameText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	MultiplayerNameText->SetHorizontalAlignment(EHTA_Center);
	MultiplayerNameText->SetVerticalAlignment(EVRTA_TextCenter);
	MultiplayerNameText->SetWorldSize(18.0f);
	MultiplayerNameText->SetOwnerNoSee(true);
	MultiplayerNameText->SetOnlyOwnerSee(false);

	}
	// First person weapon mesh - MP7 main casing
	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(FirstPersonCamera);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> WeaponMeshObj(
		TEXT("/Game/Weapons/Weapon_casing.Weapon_casing")
	);

	if (WeaponMeshObj.Succeeded())
	{
		WeaponMesh->SetStaticMesh(WeaponMeshObj.Object);
		UE_LOG(LogTemp, Warning, TEXT("Weapon mesh loaded successfully"));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to load weapon mesh at /Game/Weapons/Weapon_casing.Weapon_casing"));
	}

	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	// X = para frente
	// Y = direita/esquerda
	// Z = cima/baixo
	WeaponMesh->SetRelativeLocation(WeaponRestLocation);
	WeaponMesh->SetRelativeRotation(WeaponRestRotation);
	WeaponMesh->SetRelativeScale3D(FVector(1.1f));

	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMesh->SetCastShadow(false);

	// MP7 extra parts
	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.

	WeaponBarForFirearmSight = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponBarForFirearmSight"));
	WeaponBarForFirearmSight->SetupAttachment(WeaponMesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> WeaponBarForFirearmSightObj(
		TEXT("/Game/Weapons/Bar_for_firearm_sight.Bar_for_firearm_sight")
	);

	if (WeaponBarForFirearmSightObj.Succeeded())
	{
		WeaponBarForFirearmSight->SetStaticMesh(WeaponBarForFirearmSightObj.Object);
	}

	WeaponBarForFirearmSight->SetRelativeLocation(FVector::ZeroVector);
	WeaponBarForFirearmSight->SetRelativeRotation(FRotator::ZeroRotator);
	WeaponBarForFirearmSight->SetRelativeScale3D(FVector(1.0f));
	WeaponBarForFirearmSight->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponBarForFirearmSight->SetCastShadow(false);


	WeaponBarForFrontSight = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponBarForFrontSight"));
	WeaponBarForFrontSight->SetupAttachment(WeaponMesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> WeaponBarForFrontSightObj(
		TEXT("/Game/Weapons/Bar_for_front_sight.Bar_for_front_sight")
	);

	if (WeaponBarForFrontSightObj.Succeeded())
	{
		WeaponBarForFrontSight->SetStaticMesh(WeaponBarForFrontSightObj.Object);
	}

	WeaponBarForFrontSight->SetRelativeLocation(FVector::ZeroVector);
	WeaponBarForFrontSight->SetRelativeRotation(FRotator::ZeroRotator);
	WeaponBarForFrontSight->SetRelativeScale3D(FVector(1.0f));
	WeaponBarForFrontSight->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponBarForFrontSight->SetCastShadow(false);


	WeaponButtstock = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponButtstock"));
	WeaponButtstock->SetupAttachment(WeaponMesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> WeaponButtstockObj(
		TEXT("/Game/Weapons/Buttstock.Buttstock")
	);

	if (WeaponButtstockObj.Succeeded())
	{
		WeaponButtstock->SetStaticMesh(WeaponButtstockObj.Object);
	}

	WeaponButtstock->SetRelativeLocation(FVector::ZeroVector);
	WeaponButtstock->SetRelativeRotation(FRotator::ZeroRotator);
	WeaponButtstock->SetRelativeScale3D(FVector(1.0f));
	WeaponButtstock->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponButtstock->SetCastShadow(false);


	WeaponFirearmSight = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponFirearmSight"));
	WeaponFirearmSight->SetupAttachment(WeaponMesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> WeaponFirearmSightObj(
		TEXT("/Game/Weapons/Firearm_sight.Firearm_sight")
	);

	if (WeaponFirearmSightObj.Succeeded())
	{
		WeaponFirearmSight->SetStaticMesh(WeaponFirearmSightObj.Object);
	}

	WeaponFirearmSight->SetRelativeLocation(FVector::ZeroVector);
	WeaponFirearmSight->SetRelativeRotation(FRotator::ZeroRotator);
	WeaponFirearmSight->SetRelativeScale3D(FVector(1.0f));
	WeaponFirearmSight->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponFirearmSight->SetCastShadow(false);


	WeaponFoldingHandle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponFoldingHandle"));
	WeaponFoldingHandle->SetupAttachment(WeaponMesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> WeaponFoldingHandleObj(
		TEXT("/Game/Weapons/Folding_handle.Folding_handle")
	);

	if (WeaponFoldingHandleObj.Succeeded())
	{
		WeaponFoldingHandle->SetStaticMesh(WeaponFoldingHandleObj.Object);
	}

	WeaponFoldingHandle->SetRelativeLocation(FVector::ZeroVector);
	WeaponFoldingHandle->SetRelativeRotation(FRotator::ZeroRotator);
	WeaponFoldingHandle->SetRelativeScale3D(FVector(1.0f));
	WeaponFoldingHandle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponFoldingHandle->SetCastShadow(false);


	WeaponFrontSight = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponFrontSight"));
	WeaponFrontSight->SetupAttachment(WeaponMesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> WeaponFrontSightObj(
		TEXT("/Game/Weapons/Front_sight.Front_sight")
	);

	if (WeaponFrontSightObj.Succeeded())
	{
		WeaponFrontSight->SetStaticMesh(WeaponFrontSightObj.Object);
	}

	WeaponFrontSight->SetRelativeLocation(FVector::ZeroVector);
	WeaponFrontSight->SetRelativeRotation(FRotator::ZeroRotator);
	WeaponFrontSight->SetRelativeScale3D(FVector(1.0f));
	WeaponFrontSight->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponFrontSight->SetCastShadow(false);


	WeaponMagazine = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMagazine"));
	WeaponMagazine->SetupAttachment(WeaponMesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> WeaponMagazineObj(
		TEXT("/Game/Weapons/Magazine.Magazine")
	);

	if (WeaponMagazineObj.Succeeded())
	{
		WeaponMagazine->SetStaticMesh(WeaponMagazineObj.Object);
	}

	WeaponMagazine->SetRelativeLocation(MagazineRestLocation);
	WeaponMagazine->SetRelativeRotation(FRotator::ZeroRotator);
	WeaponMagazine->SetRelativeScale3D(FVector(1.0f));
	WeaponMagazine->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMagazine->SetCastShadow(false);

	// Temporary muzzle flash light
	MuzzleFlashLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleFlashLight"));
	MuzzleFlashLight->SetupAttachment(WeaponMesh);

	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	MuzzleFlashLight->SetRelativeLocation(FVector(0.0f, -70.0f, 2.0f));

	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	MuzzleFlashLight->SetIntensity(4500.0f);
	MuzzleFlashLight->SetAttenuationRadius(90.0f);
	MuzzleFlashLight->SetLightColor(FLinearColor(1.0f, 0.58f, 0.18f));
	MuzzleFlashLight->SetCastShadows(false);
	MuzzleFlashLight->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UInputMappingContext> MappingContextObj(
		TEXT("/Game/Core/Input/IMC_Player.IMC_Player")
	);

	if (MappingContextObj.Succeeded())
	{
		DefaultMappingContext = MappingContextObj.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> MoveActionObj(
		TEXT("/Game/Core/Input/IA_Move.IA_Move")
	);

	if (MoveActionObj.Succeeded())
	{
		MoveAction = MoveActionObj.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> LookActionObj(
		TEXT("/Game/Core/Input/IA_Look.IA_Look")
	);

	if (LookActionObj.Succeeded())
	{
		LookAction = LookActionObj.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> JumpActionObj(
		TEXT("/Game/Core/Input/IA_Jump.IA_Jump")
	);

	if (JumpActionObj.Succeeded())
	{
		JumpAction = JumpActionObj.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> SprintActionObj(
		TEXT("/Game/Core/Input/IA_Sprint.IA_Sprint")
	);

	if (SprintActionObj.Succeeded())
	{
		SprintAction = SprintActionObj.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> FireActionObj(
		TEXT("/Game/Core/Input/IA_Fire.IA_Fire")
	);

	if (FireActionObj.Succeeded())
	{
		FireAction = FireActionObj.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> ReloadActionObj(
		TEXT("/Game/Core/Input/IA_Reload.IA_Reload")
	);

	if (ReloadActionObj.Succeeded())
	{
		ReloadAction = ReloadActionObj.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> AimActionObj(
		TEXT("/Game/Core/Input/IA_Aim.IA_Aim")
	);

	if (AimActionObj.Succeeded())
	{
		AimAction = AimActionObj.Object;
	}
}

void APGCharacter::BeginPlay()
{
	Super::BeginPlay();

	// COD Bridge v3: rebuild optional COD Data Assets after Blueprint defaults are available.
	RebuildWeaponInventoryFromCODAssets();

	RespawnLocation = GetActorLocation();
	RespawnRotation = GetActorRotation();

	// PG initial spawn protection
	StartSpawnProtection();

	// PG initial combat state replication
	PushCombatStateToPlayerState();

	if (FirstPersonCamera)
	{
		FirstPersonCamera->SetFieldOfView(NormalFOV);
	}

	if (MuzzleFlashLight)
	{
		MuzzleFlashLight->SetVisibility(false);
	}

	UE_LOG(LogTemp, Warning, TEXT("Ammo: %d / %d"), CurrentAmmoInMagazine, ReserveAmmo);

	// Carrega o Widget Blueprint da crosshair de forma segura usando a classe gerada "_C"
	if (!CrosshairWidgetClass)
	{
		CrosshairWidgetClass = LoadClass<UUserWidget>(
			nullptr,
			TEXT("/Game/UI/WBP_Crosshair.WBP_Crosshair_C")
		);
	}

	if (CrosshairWidgetClass)
	{
		CrosshairWidget = CreateWidget<UUserWidget>(GetWorld(), CrosshairWidgetClass);

		if (CrosshairWidget)
		{
			CrosshairWidget->AddToViewport(0);
			CrosshairWidget->SetVisibility(ESlateVisibility::Visible);
			UE_LOG(LogTemp, Warning, TEXT("Crosshair widget loaded and added to viewport"));
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Failed to create CrosshairWidget"));
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to load WBP_Crosshair at /Game/UI/WBP_Crosshair.WBP_Crosshair_C"));
	}

	InitializeAmmoHUD();
	UpdateCrosshairVisibility();

	if (HitMarkerWidgetClass)
	{
		HitMarkerWidget = CreateWidget<UUserWidget>(GetWorld(), HitMarkerWidgetClass);

		if (HitMarkerWidget)
		{
			HitMarkerWidget->AddToViewport(10);
			HitMarkerWidget->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
				LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				if (DefaultMappingContext)
				{
					InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
				}
			}
		}
	}
}

void APGCharacter::Tick(float DeltaTime)
{
	if (bIsAiming)
	{
		// PG COD hard hide WBP_Crosshair widgets during ADS
		if (UClass* PGCrosshairWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_Crosshair.WBP_Crosshair_C")))
		{
			TArray<UUserWidget*> PGCrosshairWidgets;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetWorld(), PGCrosshairWidgets, PGCrosshairWidgetClass, false);

			for (UUserWidget* PGCrosshairWidget : PGCrosshairWidgets)
			{
				if (PGCrosshairWidget)
				{
					PGCrosshairWidget->SetVisibility(ESlateVisibility::Hidden);
				}
			}
		}
	}
	if (bIsAiming)
	{
		// PG COD hide crosshair every tick while ADS definitive
	if (CrosshairWidget)
	{
		CrosshairWidget->SetVisibility(ESlateVisibility::Hidden);
	}
	}
	Super::Tick(DeltaTime);
	// Package53E local/client respawn ammo reset:
	// Marks death locally and restores full ammo once this pawn is alive again.
	// This runs on server and client, but only resets after a real death state was observed.
	const bool bPGDeadForAmmoReset = bIsDead || CurrentHealth <= 0.0f;
	if (bPGDeadForAmmoReset)
	{
		bPGAmmoResetPendingAfterDeath = true;
	}
	else if (bPGAmmoResetPendingAfterDeath)
	{
		bPGAmmoResetPendingAfterDeath = false;
		PGResetAmmoForNewLife();
	}

	if (FirstPersonCamera)
	{
		const float CurrentFOV = FirstPersonCamera->FieldOfView;
		const float NewFOV = FMath::FInterpTo(CurrentFOV, TargetFOV, DeltaTime, FOVInterpSpeed);
		FirstPersonCamera->SetFieldOfView(NewFOV);
	}

	UpdateStamina(DeltaTime);
	UpdateSlide(DeltaTime);
	UpdateLean(DeltaTime);
	if (!(bIsAiming))
	{
		UpdateFireCameraShake(DeltaTime);
	}
	else
	{
		// PG COD ADS hard no shake recovery bloom in Tick 108
		CurrentFireCameraShakeTime = 0.0f;
		ActiveFireCameraShakeDuration = 0.0f;
		if (FirstPersonCamera)
		{
			FirstPersonCamera->SetRelativeLocation(CameraRestLocation + GetLeanCameraOffset());
		}
	}
	if (!(bIsAiming))
	{
		UpdateRecoilRecovery(DeltaTime);
	}
	else
	{
		PendingRecoilRecoveryPitch = 0.0f;
		PendingRecoilRecoveryYaw = 0.0f;
	}
	if (!(bIsAiming))
	{
		UpdateSpreadBloom(DeltaTime);
	}
	else
	{
		CurrentSpreadBloomDegrees = 0.0f;
	}
	UpdateCrosshairVisual(DeltaTime);
	UpdateMultiplayerVisuals(DeltaTime);
	UpdateSpawnProtection(DeltaTime);
	UpdateRespawnStateReplication(DeltaTime);

	// Suaviza o sway da arma baseado no movimento do mouse.
	WeaponSwayCurrentYaw = FMath::FInterpTo(
		WeaponSwayCurrentYaw,
		WeaponSwayTargetYaw,
		DeltaTime,
		WeaponSwayInterpSpeed
	);

	WeaponSwayCurrentPitch = FMath::FInterpTo(
		WeaponSwayCurrentPitch,
		WeaponSwayTargetPitch,
		DeltaTime,
		WeaponSwayInterpSpeed
	);

	WeaponSwayTargetYaw = FMath::FInterpTo(
		WeaponSwayTargetYaw,
		0.0f,
		DeltaTime,
		WeaponSwayReturnSpeed
	);

	WeaponSwayTargetPitch = FMath::FInterpTo(
		WeaponSwayTargetPitch,
		0.0f,
		DeltaTime,
		WeaponSwayReturnSpeed
	);

	// Controle visual da arma:
	// - Reload: usa pose de reload
	// - Mira ADS: usa pose de mira
	// - Andando/correndo: aplica weapon bob
	// - Mouse: aplica weapon sway
	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	if (WeaponMesh)
	{
		FVector TargetWeaponLocation = WeaponRestLocation;
		FRotator TargetWeaponRotation = WeaponRestRotation;
		float CurrentInterpSpeed = WeaponVisualReturnSpeed;

		if (bIsSwitchingWeapon)
		{
			TargetWeaponLocation = WeaponSwitchLocation;
			TargetWeaponRotation = WeaponSwitchRotation;
			CurrentInterpSpeed = WeaponSwitchInterpSpeed;
		}
		else if (bIsReloading)
		{
			TargetWeaponLocation = WeaponReloadLocation;
			TargetWeaponRotation = WeaponReloadRotation;
			CurrentInterpSpeed = WeaponReloadInterpSpeed;
		}
		else
		{
			const bool bUseADS = bIsAiming;
			const bool bUseSprintPose = bIsSprinting && !bUseADS;
			const bool bUseSlidePose = bIsSliding && !bUseADS;

			FVector BaseWeaponLocation = WeaponRestLocation;
			FRotator BaseWeaponRotation = WeaponRestRotation;

			if (bUseADS)
			{
				BaseWeaponLocation = WeaponAimLocation;
				BaseWeaponRotation = WeaponAimRotation;
			}
			else if (bUseSlidePose)
			{
				BaseWeaponLocation = WeaponSprintLocation + FVector(-4.0f, 2.0f, -4.0f);
				BaseWeaponRotation = WeaponSprintRotation + FRotator(-3.0f, 0.0f, -6.0f);
				CurrentInterpSpeed = WeaponSprintInterpSpeed + 4.0f;
			}
			else if (bUseSprintPose)
			{
				BaseWeaponLocation = WeaponSprintLocation;
				BaseWeaponRotation = WeaponSprintRotation;
				CurrentInterpSpeed = WeaponSprintInterpSpeed;
			}

			FVector BobLocationOffset = FVector::ZeroVector;
			FRotator BobRotationOffset = FRotator::ZeroRotator;

			const float HorizontalSpeed = GetVelocity().Size2D();
			const bool bIsMovingOnGround =
				HorizontalSpeed > 10.0f &&
				GetCharacterMovement() &&
				GetCharacterMovement()->IsMovingOnGround();

			// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
			if (bIsMovingOnGround && !bUseADS)
			{
				const bool bCurrentlySprinting = bIsSprinting;

				const float BobSpeed = bCurrentlySprinting ? WeaponBobSprintSpeed : WeaponBobWalkSpeed;
				const float BobAmount = bCurrentlySprinting ? WeaponBobSprintAmount : WeaponBobWalkAmount;

				WeaponBobTime += DeltaTime * BobSpeed;

				const float BobSide = FMath::Sin(WeaponBobTime) * BobAmount * 0.35f;
				const float BobVertical = FMath::Sin(WeaponBobTime * 2.0f) * BobAmount * 0.45f;
				const float BobForward = FMath::Cos(WeaponBobTime * 2.0f) * BobAmount * 0.18f;

				BobLocationOffset = FVector(
					BobForward,
					BobSide,
					BobVertical
				);

				BobRotationOffset = FRotator(
					BobVertical * 0.22f,
					BobSide * 0.12f,
					-BobSide * 0.45f
				);

				CurrentInterpSpeed = WeaponBobInterpSpeed;
			}
			else
			{
				WeaponBobTime = 0.0f;
			}

			const float SwayMultiplier = bUseADS ? 0.12f : 1.0f;

			const FVector SwayLocationOffset(
				0.0f,
				-WeaponSwayCurrentYaw * 0.12f * SwayMultiplier,
				WeaponSwayCurrentPitch * 0.08f * SwayMultiplier
			);

			const FRotator SwayRotationOffset(
				WeaponSwayCurrentPitch * SwayMultiplier,
				WeaponSwayCurrentYaw * SwayMultiplier,
				-WeaponSwayCurrentYaw * 0.35f * SwayMultiplier
			);

			TargetWeaponLocation = BaseWeaponLocation + BobLocationOffset + SwayLocationOffset;
			TargetWeaponRotation = BaseWeaponRotation + BobRotationOffset + SwayRotationOffset;

			if (bUseADS)
			{
				CurrentInterpSpeed = WeaponAimInterpSpeed;
			}
			else if (bUseSprintPose)
			{
				CurrentInterpSpeed = WeaponSprintInterpSpeed;
			}
		}

		if (!bIsSwitchingWeapon && !bIsReloading)
		{
			const FVector LeanLocationOffset(
				0.0f,
				CurrentLeanDirection * LeanWeaponSideOffset,
				0.0f
			);

			const FRotator LeanRotationOffset(
				0.0f,
				0.0f,
				CurrentLeanDirection * LeanWeaponRollDegrees
			);

			TargetWeaponLocation += LeanLocationOffset;
			TargetWeaponRotation += LeanRotationOffset;
		}

		const FVector NewWeaponLocation = FMath::VInterpTo(
			WeaponMesh->GetRelativeLocation(),
			TargetWeaponLocation,
			DeltaTime,
			CurrentInterpSpeed
		);

		const FRotator NewWeaponRotation = FMath::RInterpTo(
			WeaponMesh->GetRelativeRotation(),
			TargetWeaponRotation,
			DeltaTime,
			CurrentInterpSpeed
		);

		WeaponMesh->SetRelativeLocation(NewWeaponLocation);
		WeaponMesh->SetRelativeRotation(NewWeaponRotation);
	}

	UpdateMagazineVisualReload(DeltaTime);

	if (bIsFiring && bCurrentWeaponAutomaticFire)
	{
		TryFire();
	}

	if (bIsAiming && WeaponMesh)
	{
		// PG COD ADS recoil follows camera sight alignment
		// Keeps weapon visual aligned to ADS rotation instead of climbing above the sight.
		WeaponMesh->SetRelativeRotation(WeaponAimRotation);
	}

	if ((bIsAiming) && WeaponMesh)
	{
		// PG COD ADS recoil uses sight/camera alignment definitive
		// Keeps ADS from behaving like CS spray where weapon climbs above the sight.
		WeaponMesh->SetRelativeRotation(WeaponAimRotation);
	}

	if ((bIsAiming) && WeaponMesh)
	{
		// PG COD ADS final viewmodel lock after recoil
		WeaponMesh->SetRelativeLocation(WeaponAimLocation);
		WeaponMesh->SetRelativeRotation(WeaponAimRotation);
	}

	if ((bIsAiming))
	{
		// PG COD ADS final no shake no visual offset lock
		if (FirstPersonCamera)
		{
			FirstPersonCamera->SetRelativeLocation(CameraRestLocation + GetLeanCameraOffset());
		}

		if (WeaponMesh && !bIsReloading && !bIsSwitchingWeapon)
		{
			WeaponMesh->SetRelativeLocation(WeaponAimLocation);
			WeaponMesh->SetRelativeRotation(WeaponAimRotation);
		}
		WeaponSwayCurrentPitch = 0.0f;
		WeaponSwayCurrentYaw = 0.0f;
		WeaponSwayTargetPitch = 0.0f;
		WeaponSwayTargetYaw = 0.0f;
		WeaponBobTime = 0.0f;
	}

	if ((bIsAiming))
	{
		// PG COD ADS absolute final visual lock 108
		CurrentFireCameraShakeTime = 0.0f;
		ActiveFireCameraShakeDuration = 0.0f;
		CurrentSpreadBloomDegrees = 0.0f;
		PendingRecoilRecoveryPitch = 0.0f;
		PendingRecoilRecoveryYaw = 0.0f;

		if (FirstPersonCamera)
		{
			FirstPersonCamera->SetRelativeLocation(CameraRestLocation + GetLeanCameraOffset());
		}

		if (WeaponMesh && !bIsReloading && !bIsSwitchingWeapon)
		{
			WeaponMesh->SetRelativeLocation(WeaponAimLocation);
			WeaponMesh->SetRelativeRotation(WeaponAimRotation);
		}
	}

}

void APGCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APGCharacter::Move);
		}

		if (LookAction)
		{
			EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APGCharacter::Look);
		}

		if (JumpAction)
		{
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &APGCharacter::StartJump);
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &APGCharacter::StopJump);
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Canceled, this, &APGCharacter::StopJump);
		}

		if (SprintAction)
		{
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &APGCharacter::StartSprint);
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &APGCharacter::StopSprint);
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Canceled, this, &APGCharacter::StopSprint);
		}

		if (FireAction)
		{
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &APGCharacter::StartFire);
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Completed, this, &APGCharacter::StopFire);
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Canceled, this, &APGCharacter::StopFire);
		}

		if (ReloadAction)
		{
			EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started, this, &APGCharacter::StartReload);
		}

		if (AimAction)
		{
			EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Started, this, &APGCharacter::StartAim);
			EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Completed, this, &APGCharacter::StopAim);
			EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Canceled, this, &APGCharacter::StopAim);
		}
	}

	// Crouch controls.
	// Left Ctrl = segura para agachar.
	// C = alterna agachar/levantar.
	PlayerInputComponent->BindKey(EKeys::LeftControl, IE_Pressed, this, &APGCharacter::StartCrouchAction);
	PlayerInputComponent->BindKey(EKeys::LeftControl, IE_Released, this, &APGCharacter::StopCrouchAction);
	PlayerInputComponent->BindKey(EKeys::C, IE_Pressed, this, &APGCharacter::ToggleCrouchAction);

	// Lean controls.
	// Q = inclinar para a esquerda.
	// E = inclinar para a direita.
	PlayerInputComponent->BindKey(EKeys::Q, IE_Pressed, this, &APGCharacter::StartLeanLeft);
	PlayerInputComponent->BindKey(EKeys::Q, IE_Released, this, &APGCharacter::StopLeanLeft);
	PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &APGCharacter::StartLeanRight);
	PlayerInputComponent->BindKey(EKeys::E, IE_Released, this, &APGCharacter::StopLeanRight);

	// Temporary weapon switching.
	// Tecla 1 = MP7
	// Tecla 2 = Rifle de teste
	PlayerInputComponent->BindKey(EKeys::One, IE_Pressed, this, &APGCharacter::EquipWeaponSlot1);
	PlayerInputComponent->BindKey(EKeys::Two, IE_Pressed, this, &APGCharacter::EquipWeaponSlot2);

	// Mouse wheel weapon switching.
	PlayerInputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &APGCharacter::EquipPreviousWeapon);
	PlayerInputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &APGCharacter::EquipNextWeapon);

	// Fire mode toggle.
	// B = alterna entre AUTO e SEMI na arma atual.
	PlayerInputComponent->BindKey(EKeys::B, IE_Pressed, this, &APGCharacter::ToggleFireMode);

	// Training stats reset.
	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	PlayerInputComponent->BindKey(EKeys::P, IE_Pressed, this, &APGCharacter::ResetCombatStats);

	// Grenade.
	// G = arremessa granada frag.
	PlayerInputComponent->BindKey(EKeys::G, IE_Pressed, this, &APGCharacter::ThrowFragGrenade);
}

void APGCharacter::Move(const FInputActionValue& Value)
{
	if (bIsDead)
	{
		return;
	}

	const FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller)
	{
		const FRotator ControlRotation = Controller->GetControlRotation();
		const FRotator YawRotation(0.0f, ControlRotation.Yaw, 0.0f);

		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void APGCharacter::Look(const FInputActionValue& Value)
{
	if (bIsDead)
	{
		return;
	}

	const FVector2D LookAxisVector = Value.Get<FVector2D>();

	const float CurrentLookSensitivity = bIsAiming ? AimLookSensitivity : LookSensitivity;
	const FVector2D AdjustedLookAxisVector = LookAxisVector * CurrentLookSensitivity;

	AddControllerYawInput(AdjustedLookAxisVector.X);
	AddControllerPitchInput(AdjustedLookAxisVector.Y);

	if (GetWorld() && !LookAxisVector.IsNearlyZero(0.001f))
	{
		LastManualLookInputTime = GetWorld()->GetTimeSeconds();

		if (bADSFireLockActive && IsADSCombatActive() && Controller)
		{
			ADSFireLockRotation = Controller->GetControlRotation();
		}
	}

	// Weapon sway:
	// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
	WeaponSwayTargetYaw = FMath::Clamp(
		-AdjustedLookAxisVector.X * WeaponSwayAmount,
		-WeaponSwayMaxAmount,
		WeaponSwayMaxAmount
	);

	WeaponSwayTargetPitch = FMath::Clamp(
		AdjustedLookAxisVector.Y * WeaponSwayAmount,
		-WeaponSwayMaxAmount,
		WeaponSwayMaxAmount
	);
}

void APGCharacter::StartJump()
{
	if (bIsSliding)
	{
		StopSlide();
	}

	if (bIsCrouched)
	{
		UnCrouch();

		ApplyCurrentMovementSpeed();
	}

	Jump();
}

void APGCharacter::StopJump()
{
	StopJumping();
}

void APGCharacter::StartCrouchAction()
{
	if (bIsReloading || bIsSwitchingWeapon)
	{
		return;
	}

	if (bIsSprinting)
	{
		StartSlide();
		return;
	}

	bIsSprinting = false;

	Crouch();

	ApplyCurrentMovementSpeed();

	UpdateTargetFOV();
	UpdateCrosshairVisibility();
}

void APGCharacter::StopCrouchAction()
{
	if (!bIsCrouched)
	{
		return;
	}

	UnCrouch();

	ApplyCurrentMovementSpeed();

	UpdateTargetFOV();
	UpdateCrosshairVisibility();
}

void APGCharacter::ToggleCrouchAction()
{
	if (bIsCrouched)
	{
		StopCrouchAction();
	}
	else
	{
		StartCrouchAction();
	}
}

void APGCharacter::ApplyCurrentMovementSpeed()
{
	if (!GetCharacterMovement())
	{
		return;
	}

	float DesiredSpeed = WalkSpeed;

	if (bIsSliding)
	{
		DesiredSpeed = SlideSpeed;
	}
	else if (bIsReloading)
	{
		DesiredSpeed = ReloadWalkSpeed;
	}
	else if (bIsSprinting)
	{
		DesiredSpeed = SprintSpeed;
	}
	else if (bIsAiming)
	{
		DesiredSpeed = bIsCrouched
			? FMath::Min(AimWalkSpeed, CrouchWalkSpeed)
			: AimWalkSpeed;
	}
	else if (bIsCrouched)
	{
		DesiredSpeed = CrouchWalkSpeed;
	}

	const bool bIsLeaning = FMath::Abs(TargetLeanDirection) > 0.01f;

	if (bIsLeaning && !bIsSprinting && !bIsReloading)
	{
		DesiredSpeed *= LeanWalkSpeedMultiplier;
	}

	GetCharacterMovement()->MaxWalkSpeed = DesiredSpeed;
}

void APGCharacter::StartLeanLeft()
{
	if (bIsReloading || bIsSwitchingWeapon || bIsSliding)
	{
		return;
	}

	if (bIsSprinting)
	{
		bIsSprinting = false;

		if (GetWorld())
		{
			LastSprintEndTime = GetWorld()->GetTimeSeconds();
		}
	}

	TargetLeanDirection = -1.0f;

	ApplyCurrentMovementSpeed();
	UpdateTargetFOV();
	UpdateCrosshairVisibility();
}

void APGCharacter::StopLeanLeft()
{
	if (TargetLeanDirection < 0.0f)
	{
		TargetLeanDirection = 0.0f;
	}

	ApplyCurrentMovementSpeed();
}

void APGCharacter::StartLeanRight()
{
	if (bIsReloading || bIsSwitchingWeapon || bIsSliding)
	{
		return;
	}

	if (bIsSprinting)
	{
		bIsSprinting = false;

		if (GetWorld())
		{
			LastSprintEndTime = GetWorld()->GetTimeSeconds();
		}
	}

	TargetLeanDirection = 1.0f;

	ApplyCurrentMovementSpeed();
	UpdateTargetFOV();
	UpdateCrosshairVisibility();
}

void APGCharacter::StopLeanRight()
{
	if (TargetLeanDirection > 0.0f)
	{
		TargetLeanDirection = 0.0f;
	}

	ApplyCurrentMovementSpeed();
}

void APGCharacter::StartSprint()
{
	if (bIsDead)
	{
		return;
	}

	if (bIsAiming || bIsReloading || bIsFiring || bIsSwitchingWeapon || bIsSliding)
	{
		return;
	}

	if (bStaminaExhausted || CurrentStamina < MinStaminaToStartSprint)
	{
		return;
	}

	if (bIsCrouched)
	{
		UnCrouch();
	}

	TargetLeanDirection = 0.0f;
	bIsSprinting = true;

	ApplyCurrentMovementSpeed();
	UpdateTargetFOV();
	UpdateCrosshairVisibility();
}

void APGCharacter::StopSprint()
{
	const bool bWasSprinting = bIsSprinting;

	bIsSprinting = false;

	if (bWasSprinting && GetWorld())
	{
		LastSprintEndTime = GetWorld()->GetTimeSeconds();
	}

	ApplyCurrentMovementSpeed();

	UpdateTargetFOV();
	UpdateCrosshairVisibility();

	bIsInvulnerable = true;
	LastDamageFeedbackTime = -999.0f;

	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(InvulnerabilityTimerHandle);
		GetWorldTimerManager().SetTimer(
			InvulnerabilityTimerHandle,
			this,
			&APGCharacter::EndRespawnInvulnerability,
			RespawnInvulnerabilityTime,
			false
		);
	}

	UE_LOG(LogTemp, Warning, TEXT("Respawn protection enabled for %.1f seconds"), RespawnInvulnerabilityTime);
	UpdateAmmoHUD();
}

void APGCharacter::StartAim()
{
	if (bIsDead)
	{
		return;
	}

	if (bIsReloading || bIsSwitchingWeapon || bIsSliding)
	{
		return;
	}

	bIsAiming = true;
	bIsSprinting = false;

	CurrentSpreadBloomDegrees = 0.0f;
	CurrentFireCameraShakeTime = 0.0f;
	ActiveFireCameraShakeDuration = 0.0f;
	PendingRecoilRecoveryPitch = 0.0f;
	PendingRecoilRecoveryYaw = 0.0f;
	LastRecoilTime = -999.0f;
	bADSFireLockActive = false;

	if (CrosshairWidget)
	{
		CrosshairWidget->SetVisibility(ESlateVisibility::Hidden);
	}

	if (WeaponMesh && !bIsReloading && !bIsSwitchingWeapon)
	{
		WeaponMesh->SetRelativeLocation(WeaponAimLocation);
		WeaponMesh->SetRelativeRotation(WeaponAimRotation);
	}

	ApplyCurrentMovementSpeed();
	UpdateTargetFOV();
	UpdateCrosshairVisibility();
}




void APGCharacter::StopAim()
{
	bIsAiming = false;
	bADSFireLockActive = false;
	CurrentSpreadBloomDegrees = 0.0f;
	PendingRecoilRecoveryPitch = 0.0f;
	PendingRecoilRecoveryYaw = 0.0f;
	CurrentFireCameraShakeTime = 0.0f;
	ActiveFireCameraShakeDuration = 0.0f;

	ApplyCurrentMovementSpeed();
	UpdateTargetFOV();
	UpdateCrosshairVisibility();
}



void APGCharacter::UpdateTargetFOV()
{
	if (bIsReloading)
	{
		TargetFOV = NormalFOV;
		return;
	}

	if (bIsAiming)
	{
		TargetFOV = AimFOV;
		return;
	}

	if (bIsSprinting)
	{
		TargetFOV = SprintFOV;
		return;
	}

	TargetFOV = NormalFOV;
}

void APGCharacter::StartSlide()
{
	if (bIsDead)
	{
		return;
	}

	if (!GetWorld() || !GetCharacterMovement())
	{
		return;
	}

	if (bIsSliding || bIsReloading || bIsSwitchingWeapon || bIsAiming)
	{
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();

	if (CurrentTime - LastSlideTime < SlideCooldown)
	{
		return;
	}

	if (CurrentStamina < SlideStaminaCost)
	{
		return;
	}

	const bool bIsOnGround = GetCharacterMovement()->IsMovingOnGround();
	const float HorizontalSpeed = GetVelocity().Size2D();

	if (!bIsOnGround || HorizontalSpeed < WalkSpeed * 0.75f)
	{
		return;
	}

	CurrentStamina = FMath::Clamp(CurrentStamina - SlideStaminaCost, 0.0f, MaxStamina);

	if (CurrentStamina < MinStaminaToStartSprint)
	{
		bStaminaExhausted = true;
	}

	bIsSliding = true;
	bIsSprinting = false;
	bIsAiming = false;
	TargetLeanDirection = 0.0f;

	SlideStartTime = CurrentTime;
	LastSlideTime = CurrentTime;
	LastSprintEndTime = CurrentTime;

	const FVector VelocityDirection = GetVelocity().GetSafeNormal2D();
	SlideDirection = VelocityDirection.IsNearlyZero()
		? GetActorForwardVector().GetSafeNormal2D()
		: VelocityDirection;

	Crouch();

	GetCharacterMovement()->BrakingFrictionFactor = FMath::Max(0.05f, DefaultBrakingFrictionFactor * SlideFrictionMultiplier);
	ApplyCurrentMovementSpeed();

	LaunchCharacter(
		SlideDirection * SlideSpeed,
		true,
		false
	);

	UpdateTargetFOV();
	UpdateCrosshairVisibility();

	bIsInvulnerable = true;
	LastDamageFeedbackTime = -999.0f;

	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(InvulnerabilityTimerHandle);
		GetWorldTimerManager().SetTimer(
			InvulnerabilityTimerHandle,
			this,
			&APGCharacter::EndRespawnInvulnerability,
			RespawnInvulnerabilityTime,
			false
		);
	}

	UE_LOG(LogTemp, Warning, TEXT("Respawn protection enabled for %.1f seconds"), RespawnInvulnerabilityTime);
	UpdateAmmoHUD();

	UE_LOG(LogTemp, Warning, TEXT("Slide started"));
}

void APGCharacter::StopSlide()
{
	if (!bIsSliding)
	{
		return;
	}

	bIsSliding = false;
	SlideDirection = FVector::ZeroVector;

	if (GetCharacterMovement())
	{
		GetCharacterMovement()->BrakingFrictionFactor = DefaultBrakingFrictionFactor;
	}

	if (!bIsCrouched)
	{
		Crouch();
	}

	ApplyCurrentMovementSpeed();
	UpdateTargetFOV();
	UpdateCrosshairVisibility();

	bIsInvulnerable = true;
	LastDamageFeedbackTime = -999.0f;

	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(InvulnerabilityTimerHandle);
		GetWorldTimerManager().SetTimer(
			InvulnerabilityTimerHandle,
			this,
			&APGCharacter::EndRespawnInvulnerability,
			RespawnInvulnerabilityTime,
			false
		);
	}

	UE_LOG(LogTemp, Warning, TEXT("Respawn protection enabled for %.1f seconds"), RespawnInvulnerabilityTime);
	UpdateAmmoHUD();

	UE_LOG(LogTemp, Warning, TEXT("Slide ended"));
}

void APGCharacter::UpdateSlide(float DeltaTime)
{
	if (!bIsSliding || !GetWorld() || !GetCharacterMovement())
	{
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();
	const float SlideElapsed = CurrentTime - SlideStartTime;

	if (SlideElapsed >= SlideDuration || !GetCharacterMovement()->IsMovingOnGround())
	{
		StopSlide();
		return;
	}

	AddMovementInput(SlideDirection, 1.0f, true);
}

void APGCharacter::SetRespawnPoint(const FVector& NewRespawnLocation, const FRotator& NewRespawnRotation)
{
	RespawnLocation = NewRespawnLocation;
	RespawnRotation = NewRespawnRotation;

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Respawn point updated | Location: %s | Rotation: %s"),
		*RespawnLocation.ToString(),
		*RespawnRotation.ToString()
	);
}

void APGCharacter::AddScore(int32 Amount, const FString& Reason)
{
	// Package59: keep PlayerState score in sync with the Character scoring path used by targets/bots.
	// The older HUD polish was reading PlayerState, while GrayWar combat score lives in APGCharacter::AddScore.
	if (Amount > 0)
	{
		if (APlayerState* PS = GetPlayerState())
		{
			PS->SetScore(PS->GetScore() + static_cast<float>(Amount));
		}
	}

	if (Amount == 0)
	{
		return;
	}

	TotalScore = FMath::Max(0, TotalScore + Amount);

	UpdateAmmoHUD();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Score %+d | Total: %d | Reason: %s"),
		Amount,
		TotalScore,
		*Reason
	);
}

bool APGCharacter::AddHealth(float Amount)
{
	if (Amount <= 0.0f || bIsDead)
	{
		return false;
	}

	if (CurrentHealth >= MaxHealth)
	{
		return false;
	}

	const float OldHealth = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth + Amount, 0.0f, MaxHealth);

	const bool bChanged = CurrentHealth != OldHealth;

	if (bChanged)
	{
		UpdateAmmoHUD();

		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Picked health: +%.0f | HP: %.0f/%.0f"),
			CurrentHealth - OldHealth,
			CurrentHealth,
			MaxHealth
		);
	}

	return bChanged;
}

bool APGCharacter::AddArmor(float Amount)
{
	if (Amount <= 0.0f || bIsDead)
	{
		return false;
	}

	if (CurrentArmor >= MaxArmor)
	{
		return false;
	}

	const float OldArmor = CurrentArmor;
	CurrentArmor = FMath::Clamp(CurrentArmor + Amount, 0.0f, MaxArmor);

	const bool bChanged = CurrentArmor != OldArmor;

	if (bChanged)
	{
		UpdateAmmoHUD();

		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Picked armor: +%.0f | ARM: %.0f/%.0f"),
			CurrentArmor - OldArmor,
			CurrentArmor,
			MaxArmor
		);
	}

	return bChanged;
}

bool APGCharacter::ApplyPlayerDamage(float DamageAmount, AActor* DamageCauser)
{
	if (DamageAmount > 0.0f && !bIsDead && bIsInvulnerable)
	{
		UE_LOG(LogTemp, Warning, TEXT("Damage blocked by respawn invulnerability"));
		return false;
	}

	if (DamageAmount > 0.0f && !bIsDead && GetWorld())
	{
		LastDamageFeedbackTime = GetWorld()->GetTimeSeconds();
	}

	if (DamageAmount <= 0.0f || bIsDead)
	{
		return false;
	}

		
	if (const APGMultiplayerGameState* PGGameState = GetWorld() ? GetWorld()->GetGameState<APGMultiplayerGameState>() : nullptr)
	{
		const EPGMultiplayerMatchPhase CurrentPhase = PGGameState->GetMatchPhase();

		if (CurrentPhase != EPGMultiplayerMatchPhase::InProgress && DamageCauser != this)
		{
			// PG TDM phase damage gate
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("TDM damage blocked because match phase is not live | Phase: %d | Damage: %.1f"),
				static_cast<int32>(CurrentPhase),
				DamageAmount
			);

			return false;
		}
	}
if (IsSpawnProtected() && DamageCauser != this)
	{
		// PG spawn protection blocked incoming damage
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Spawn protection blocked damage: %.1f by %s"),
			DamageAmount,
			DamageCauser ? *DamageCauser->GetName() : TEXT("Unknown")
		);

		return false;
	}
	float RemainingDamage = DamageAmount;

	if (CurrentArmor > 0.0f)
	{
		const float DamageToArmor = FMath::Min(CurrentArmor, DamageAmount * ArmorDamageAbsorption);
		CurrentArmor = FMath::Clamp(CurrentArmor - DamageToArmor, 0.0f, MaxArmor);
		RemainingDamage -= DamageToArmor;
	}

	if (RemainingDamage > 0.0f)
	{
		CurrentHealth = FMath::Clamp(CurrentHealth - RemainingDamage, 0.0f, MaxHealth);
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Player damaged: %.1f by %s | HP: %.0f/%.0f | ARM: %.0f/%.0f"),
		DamageAmount,
		DamageCauser ? *DamageCauser->GetName() : TEXT("Unknown"),
		CurrentHealth,
		MaxHealth,
		CurrentArmor,
		MaxArmor
	);

	UpdateAmmoHUD();

		// PG damage combat state replication
	PushCombatStateToPlayerState();
	if (CurrentHealth <= 0.0f)
	{
		// PG multiplayer death notification
		if (GetWorld())
		{
			if (APGMultiplayerGameMode* MultiplayerGameMode = GetWorld()->GetAuthGameMode<APGMultiplayerGameMode>())
			{
				AController* KillerController = nullptr;

				if (APGCharacter* KillerCharacter = Cast<APGCharacter>(DamageCauser))
				{
					KillerController = KillerCharacter->GetController();
				}

				MultiplayerGameMode->NotifyPlayerKilled(KillerController, GetController());
			}
		}

		Die();
	}

	return true;
}

float APGCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const bool bAppliedDamage = ApplyPlayerDamage(DamageAmount, DamageCauser);
	return bAppliedDamage ? DamageAmount : 0.0f;
}

bool APGCharacter::AddReserveAmmoToCurrentWeapon(int32 Amount)
{
	if (Amount <= 0)
	{
		return false;
	}

	ReserveAmmo += Amount;

	SaveCurrentWeaponAmmo();
	UpdateAmmoHUD();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Picked reserve ammo for %s: +%d | Reserve: %d"),
		*CurrentWeaponConfig.WeaponName,
		Amount,
		ReserveAmmo
	);

	return true;
}

bool APGCharacter::AddFragGrenades(int32 Amount)
{
	if (Amount <= 0)
	{
		return false;
	}

	if (FragGrenadeCount >= MaxFragGrenadeCount)
	{
		UE_LOG(LogTemp, Warning, TEXT("Frag grenades already full"));
		return false;
	}

	const int32 OldCount = FragGrenadeCount;
	FragGrenadeCount = FMath::Clamp(FragGrenadeCount + Amount, 0, MaxFragGrenadeCount);

	const bool bChanged = FragGrenadeCount != OldCount;

	if (bChanged)
	{
		UpdateAmmoHUD();

		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Picked frag grenades: +%d | Frags: %d/%d"),
			FragGrenadeCount - OldCount,
			FragGrenadeCount,
			MaxFragGrenadeCount
		);
	}

	return bChanged;
}

void APGCharacter::ThrowFragGrenade()
{
	if (bIsDead)
	{
		return;
	}

	if (!GetWorld() || !FirstPersonCamera || !FragGrenadeClass)
	{
		return;
	}

	if (bIsReloading || bIsSwitchingWeapon || bIsSliding)
	{
		return;
	}

	if (FragGrenadeCount <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("No frag grenades left"));
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();

	if (CurrentTime - LastFragThrowTime < FragThrowCooldown)
	{
		return;
	}

	LastFragThrowTime = CurrentTime;
	FragGrenadeCount--;

	bIsFiring = false;
	bIsSprinting = false;
	TargetLeanDirection = 0.0f;

	ApplyCurrentMovementSpeed();
	UpdateTargetFOV();
	UpdateCrosshairVisibility();

	bIsInvulnerable = true;
	LastDamageFeedbackTime = -999.0f;

	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(InvulnerabilityTimerHandle);
		GetWorldTimerManager().SetTimer(
			InvulnerabilityTimerHandle,
			this,
			&APGCharacter::EndRespawnInvulnerability,
			RespawnInvulnerabilityTime,
			false
		);
	}

	UE_LOG(LogTemp, Warning, TEXT("Respawn protection enabled for %.1f seconds"), RespawnInvulnerabilityTime);
	UpdateAmmoHUD();

	const FVector CameraLocation = FirstPersonCamera->GetComponentLocation();
	const FVector ThrowDirection = FirstPersonCamera->GetForwardVector();

	const FVector SpawnLocation =
		CameraLocation +
		ThrowDirection * 90.0f +
		FirstPersonCamera->GetRightVector() * 14.0f -
		FirstPersonCamera->GetUpVector() * 10.0f;

	const FRotator SpawnRotation = ThrowDirection.Rotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	APGFragGrenade* Grenade = GetWorld()->SpawnActor<APGFragGrenade>(
		FragGrenadeClass,
		SpawnLocation,
		SpawnRotation,
		SpawnParams
	);

	if (Grenade)
	{
		const FVector LaunchVelocity =
			ThrowDirection * FragThrowSpeed +
			FVector(0.0f, 0.0f, FragThrowSpeed * 0.18f);

		Grenade->Launch(LaunchVelocity);

		UE_LOG(LogTemp, Warning, TEXT("Frag grenade thrown. Left: %d"), FragGrenadeCount);
	}
}

void APGCharacter::StartFire()
{
	if (const APGMultiplayerGameState* PGGameState = GetWorld() ? GetWorld()->GetGameState<APGMultiplayerGameState>() : nullptr)
	{
		const EPGMultiplayerMatchPhase CurrentPhase = PGGameState->GetMatchPhase();

		if (CurrentPhase != EPGMultiplayerMatchPhase::InProgress)
		{
			UE_LOG(
				LogTemp,
				Verbose,
				TEXT("TDM start fire blocked because match phase is not live | Phase: %d"),
				static_cast<int32>(CurrentPhase)
			);

			return;
		}
	}

	if (bIsDead)
	{
		return;
	}

	if (bIsReloading || bIsSwitchingWeapon)
	{
		return;
	}

	bIsFiring = true;

	if (IsADSCombatActive() && Controller)
	{
		bADSFireLockActive = true;
		ADSFireLockRotation = Controller->GetControlRotation();
		CurrentSpreadBloomDegrees = 0.0f;
		PendingRecoilRecoveryPitch = 0.0f;
		PendingRecoilRecoveryYaw = 0.0f;
		CurrentFireCameraShakeTime = 0.0f;
		ActiveFireCameraShakeDuration = 0.0f;
	}
	else
	{
		bADSFireLockActive = false;
	}

	if (bIsSprinting)
	{
		bIsSprinting = false;

		if (GetWorld())
		{
			LastSprintEndTime = GetWorld()->GetTimeSeconds();

			GetWorldTimerManager().ClearTimer(SprintOutFireTimerHandle);
			GetWorldTimerManager().SetTimer(
				SprintOutFireTimerHandle,
				this,
				&APGCharacter::FireAfterSprintOutDelay,
				SprintOutFireDelay,
				false
			);
		}

		ApplyCurrentMovementSpeed();
		UpdateTargetFOV();
		UpdateCrosshairVisibility();
		return;
	}

	if (GetWorld())
	{
		const float CurrentTime = GetWorld()->GetTimeSeconds();
		const float TimeSinceSprint = CurrentTime - LastSprintEndTime;

		if (TimeSinceSprint < SprintOutFireDelay)
		{
			const float RemainingDelay = SprintOutFireDelay - TimeSinceSprint;

			GetWorldTimerManager().ClearTimer(SprintOutFireTimerHandle);
			GetWorldTimerManager().SetTimer(
				SprintOutFireTimerHandle,
				this,
				&APGCharacter::FireAfterSprintOutDelay,
				RemainingDelay,
				false
			);

			return;
		}
	}

	TryFire();
}



void APGCharacter::ServerReportPlayerBulletHit_Implementation(APGCharacter* TargetCharacter, float DamageAmount, bool bHeadshot)
{
	ApplyBulletDamageToPlayerTarget(TargetCharacter, DamageAmount, bHeadshot);
}

bool APGCharacter::ApplyBulletDamageToPlayerTarget(APGCharacter* TargetCharacter, float DamageAmount, bool bHeadshot)
{
	if (!TargetCharacter || TargetCharacter == this)
	{
		return false;
	}

	if (DamageAmount <= 0.0f)
	{
		return false;
	}

	const APGMultiplayerPlayerState* ShooterState = GetPlayerState<APGMultiplayerPlayerState>();
	const APGMultiplayerPlayerState* TargetState = TargetCharacter->GetPlayerState<APGMultiplayerPlayerState>();

	if (ShooterState && TargetState)
	{
		const EPGTeam ShooterTeam = ShooterState->GetPlayerTeam();
		const EPGTeam TargetTeam = TargetState->GetPlayerTeam();

		if (ShooterTeam == TargetTeam && ShooterTeam != EPGTeam::Neutral)
		{
			// PG TDM friendly fire damage blocked
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("Friendly fire blocked | ShooterTeam: %d | TargetTeam: %d"),
				static_cast<int32>(ShooterTeam),
				static_cast<int32>(TargetTeam)
			);

			return false;
		}
	}

	const bool bDamageApplied = TargetCharacter->ApplyPlayerDamage(DamageAmount, this);

	if (bDamageApplied)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("PvP damage applied | Shooter: %s | Target: %s | Damage: %.1f | Headshot: %s"),
			*GetName(),
			*TargetCharacter->GetName(),
			DamageAmount,
			bHeadshot ? TEXT("true") : TEXT("false")
		);
	}

	return bDamageApplied;
}
void APGCharacter::StopFire()
{
	bIsFiring = false;
	bADSFireLockActive = false;

	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(SprintOutFireTimerHandle);
	}
}



void APGCharacter::FireAfterSprintOutDelay()
{
	if (!bIsFiring || bIsReloading || bIsSwitchingWeapon)
	{
		return;
	}

	TryFire();
}

void APGCharacter::TryFire()
{
	if (bIsDead)
	{
		return;
	}

	if (!GetWorld() || bIsReloading || bIsSwitchingWeapon)
	{
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();
	const float TimeSinceSprint = CurrentTime - LastSprintEndTime;

	if (TimeSinceSprint < SprintOutFireDelay)
	{
		if (bIsFiring)
		{
			const float RemainingDelay = SprintOutFireDelay - TimeSinceSprint;

			GetWorldTimerManager().ClearTimer(SprintOutFireTimerHandle);
			GetWorldTimerManager().SetTimer(
				SprintOutFireTimerHandle,
				this,
				&APGCharacter::FireAfterSprintOutDelay,
				RemainingDelay,
				false
			);
		}

		return;
	}

	if (CurrentAmmoInMagazine <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Magazine empty"));

		PlayEmptyClickSound();

		if (ReserveAmmo > 0)
		{
			StartReload();
		}

		return;
	}

	if (CurrentTime - LastFireTime < TimeBetweenShots)
	{
		return;
	}

	LastFireTime = CurrentTime;
	Fire();
}

void APGCharacter::Fire()
{
	UWorld* World = GetWorld();
	if (!World || !FirstPersonCamera || bIsDead || bIsReloading || bIsSwitchingWeapon)
	{
		return;
	}

	if (const APGMultiplayerGameState* PGGameState = World->GetGameState<APGMultiplayerGameState>())
	{
		const EPGMultiplayerMatchPhase CurrentPhase = PGGameState->GetMatchPhase();

		if (CurrentPhase != EPGMultiplayerMatchPhase::InProgress)
		{
			UE_LOG(
				LogTemp,
				Verbose,
				TEXT("TDM fire blocked because match phase is not live | Phase: %d"),
				static_cast<int32>(CurrentPhase)
			);

			StopFire();
			return;
		}
	}

	if (CurrentAmmoInMagazine <= 0)
	{
		return;
	}

	const bool bADSCombatActive = IsADSCombatActive();

	if (bADSCombatActive && Controller)
	{
		if (!bADSFireLockActive)
		{
			bADSFireLockActive = true;
			ADSFireLockRotation = Controller->GetControlRotation();
		}

		// Hard reset any old recoil/bloom state before the shot.
		CurrentSpreadBloomDegrees = 0.0f;
		CurrentFireCameraShakeTime = 0.0f;
		ActiveFireCameraShakeDuration = 0.0f;
		PendingRecoilRecoveryPitch = 0.0f;
		PendingRecoilRecoveryYaw = 0.0f;
		LastRecoilTime = -999.0f;
	}

	CurrentAmmoInMagazine--;
	ShotsFired++;

	UE_LOG(LogTemp, Warning, TEXT("Ammo: %d / %d"), CurrentAmmoInMagazine, ReserveAmmo);
	SaveCurrentWeaponAmmo();
	UpdateAmmoHUD();

	ShowMuzzleFlash();

	if (!bADSCombatActive)
	{
		StartFireCameraShake();
	}

	if (FireSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			FireSound,
			FirstPersonCamera->GetComponentLocation(),
			CurrentFireSoundVolume,
			CurrentFireSoundPitch
		);
	}

	FVector TraceStart = FirstPersonCamera->GetComponentLocation();
	FVector ShotDirection = FirstPersonCamera->GetForwardVector().GetSafeNormal();

	if (bADSCombatActive)
	{
		if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
		{
			FRotator ViewRotation;
			PlayerController->GetPlayerViewPoint(TraceStart, ViewRotation);
		}

		ShotDirection = (bADSFireLockActive ? ADSFireLockRotation : (Controller ? Controller->GetControlRotation() : FirstPersonCamera->GetComponentRotation())).Vector().GetSafeNormal();
	}
	else
	{
		float CurrentSpreadDegrees = bIsSliding ? SprintSpreadDegrees : HipFireSpreadDegrees;

		if (bIsSprinting)
		{
			CurrentSpreadDegrees = SprintSpreadDegrees;
		}

		const bool bIsOnGround =
			GetCharacterMovement() &&
			GetCharacterMovement()->IsMovingOnGround();

		const float HorizontalSpeed = GetVelocity().Size2D();
		const bool bIsMovingOnGround = bIsOnGround && HorizontalSpeed > 15.0f;
		const bool bIsInAir = !bIsOnGround;

		if (bIsInAir)
		{
			CurrentSpreadDegrees += AirSpreadPenaltyDegrees;
		}
		else if (bIsMovingOnGround)
		{
			CurrentSpreadDegrees += MoveSpreadPenaltyDegrees;
		}

		if (bIsCrouched && !bIsSprinting)
		{
			CurrentSpreadDegrees *= CrouchSpreadMultiplier;
		}

		CurrentSpreadDegrees += FMath::Abs(CurrentLeanDirection) * LeanSpreadPenaltyDegrees;
		CurrentSpreadDegrees += CurrentSpreadBloomDegrees;

		const float CurrentSpreadRadians = FMath::DegreesToRadians(FMath::Max(0.0f, CurrentSpreadDegrees));
		if (CurrentSpreadRadians > KINDA_SMALL_NUMBER)
		{
			ShotDirection = FMath::VRandCone(ShotDirection, CurrentSpreadRadians).GetSafeNormal();
		}
	}

	const FVector TraceEnd = TraceStart + ShotDirection * FireRange;

	FHitResult HitResult;

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	const bool bHit = World->LineTraceSingleByChannel(
		HitResult,
		TraceStart,
		TraceEnd,
		ECC_Visibility,
		QueryParams
	);

	if (bShowDebugFire)
	{
		const FVector DebugEnd = bHit ? HitResult.ImpactPoint : TraceEnd;

		DrawDebugLine(
			World,
			TraceStart,
			DebugEnd,
			bHit ? FColor::Green : FColor::Red,
			false,
			0.15f,
			0,
			1.5f
		);

		if (bHit)
		{
			DrawDebugPoint(
				World,
				HitResult.ImpactPoint,
				8.0f,
				FColor::Yellow,
				false,
				0.15f
			);
		}
	}

	if (bHit)
	{
		SpawnBulletHole(HitResult);

		if (AActor* HitActor = HitResult.GetActor())
		{
			if (bShowDebugFire)
			{
				UE_LOG(LogTemp, Warning, TEXT("Hit: %s"), *HitActor->GetName());
			}

			if (APGTargetDummy* TargetDummy = Cast<APGTargetDummy>(HitActor))
			{
				const float HitDistance = FVector::Dist(TraceStart, HitResult.ImpactPoint);
				float FinalDamage = CalculateWeaponDamageByDistance(HitDistance);

				const FString HitBoneString = HitResult.BoneName.ToString();
				const FString HitComponentString = HitResult.Component.IsValid()
					? HitResult.Component->GetName()
					: FString(TEXT("None"));

				const bool bHeadshot =
					HitBoneString.Contains(TEXT("head"), ESearchCase::IgnoreCase) ||
					HitComponentString.Contains(TEXT("head"), ESearchCase::IgnoreCase);

				if (bHeadshot)
				{
					FinalDamage *= HeadshotMultiplier;
				}

				if (bShowDebugFire)
				{
					UE_LOG(
						LogTemp,
						Warning,
						TEXT("Damage: %.1f | Distance: %.0f | Bone: %s | Component: %s | Headshot: %s"),
						FinalDamage,
						HitDistance,
						*HitBoneString,
						*HitComponentString,
						bHeadshot ? TEXT("true") : TEXT("false")
					);
				}

				const float DamageApplied = TargetDummy->ApplyBulletDamage(
					FinalDamage,
					bHeadshot,
					GetController(),
					this
				);

				if (DamageApplied > 0.0f)
				{
					const bool bKilledTarget = TargetDummy->WasKilledByLastDamage();

					ShotsHit++;
					TotalDamageDealt += DamageApplied;

					if (bHeadshot)
					{
						HeadshotHits++;
					}

					if (bKilledTarget)
					{
						Kills++;
						CurrentKillStreak++;
						BestKillStreak = FMath::Max(BestKillStreak, CurrentKillStreak);
						AddScore(100 + (bHeadshot ? 50 : 0), TEXT("Target kill"));
					}
					else
					{
						AddScore(bHeadshot ? 25 : 10, bHeadshot ? TEXT("Target headshot") : TEXT("Target hit"));
					}

					ShowHitMarker(bHeadshot, bKilledTarget);
					UpdateAmmoHUD();

					UE_LOG(
						LogTemp,
						Warning,
						TEXT("Combat stats | Shots: %d | Hits: %d | Headshots: %d | Kills: %d | Damage: %.1f"),
						ShotsFired,
						ShotsHit,
						HeadshotHits,
						Kills,
						TotalDamageDealt
					);
				}
			}
			else if (APGDestructibleCover* DestructibleCover = Cast<APGDestructibleCover>(HitActor))
			{
				const float HitDistance = FVector::Dist(TraceStart, HitResult.ImpactPoint);
				const float FinalDamage = CalculateWeaponDamageByDistance(HitDistance);

				const bool bCoverDestroyed = DestructibleCover->ApplyBulletDamage(
					FinalDamage,
					HitResult.ImpactPoint,
					HitResult.ImpactNormal,
					this
				);

				if (FinalDamage > 0.0f)
				{
					ShotsHit++;
					TotalDamageDealt += FinalDamage;
					ShowHitMarker(false, false);
					UpdateAmmoHUD();

					UE_LOG(
						LogTemp,
						Warning,
						TEXT("Destructible cover shot | Damage: %.1f | Destroyed: %s"),
						FinalDamage,
						bCoverDestroyed ? TEXT("true") : TEXT("false")
					);
				}
			}
			else if (APGExplosiveBarrel* ExplosiveBarrel = Cast<APGExplosiveBarrel>(HitActor))
			{
				const float HitDistance = FVector::Dist(TraceStart, HitResult.ImpactPoint);
				const float FinalDamage = CalculateWeaponDamageByDistance(HitDistance);

				const float DamageApplied = UGameplayStatics::ApplyDamage(
					ExplosiveBarrel,
					FinalDamage,
					GetController(),
					this,
					UDamageType::StaticClass()
				);

				if (DamageApplied > 0.0f)
				{
					ShotsHit++;
					TotalDamageDealt += DamageApplied;
					ShowHitMarker(false, false);
					UpdateAmmoHUD();

					UE_LOG(
						LogTemp,
						Warning,
						TEXT("Explosive barrel hit | Damage: %.1f"),
						DamageApplied
					);
				}
			}
			else if (APGCharacter* TargetPlayer = Cast<APGCharacter>(HitActor))
			{
				if (TargetPlayer != this)
				{
					const float HitDistance = FVector::Dist(TraceStart, HitResult.ImpactPoint);
					float FinalDamage = CalculateWeaponDamageByDistance(HitDistance);

					const FString HitBoneString = HitResult.BoneName.ToString();
					const FString HitComponentString = HitResult.Component.IsValid()
						? HitResult.Component->GetName()
						: FString(TEXT("None"));

					const bool bHeadshot =
						HitBoneString.Contains(TEXT("head"), ESearchCase::IgnoreCase) ||
						HitComponentString.Contains(TEXT("head"), ESearchCase::IgnoreCase);

					if (bHeadshot)
					{
						FinalDamage *= HeadshotMultiplier;
					}

					if (HasAuthority())
					{
						const bool bDamageApplied = ApplyBulletDamageToPlayerTarget(TargetPlayer, FinalDamage, bHeadshot);

						if (bDamageApplied)
						{
							ShotsHit++;
							TotalDamageDealt += FinalDamage;
							ShowHitMarker(bHeadshot, false);
							UpdateAmmoHUD();
						}
					}
					else
					{
						ServerReportPlayerBulletHit(TargetPlayer, FinalDamage, bHeadshot);

						ShotsHit++;
						ShowHitMarker(bHeadshot, false);
						UpdateAmmoHUD();
					}

					UE_LOG(
						LogTemp,
						Warning,
						TEXT("PvP player hit | Target: %s | Damage: %.1f | Headshot: %s"),
						*TargetPlayer->GetName(),
						FinalDamage,
						bHeadshot ? TEXT("true") : TEXT("false")
					);
				}
			}
			else if (APGEnemyBot* EnemyBot = Cast<APGEnemyBot>(HitActor))
			{
				const float HitDistance = FVector::Dist(TraceStart, HitResult.ImpactPoint);
				float FinalDamage = CalculateWeaponDamageByDistance(HitDistance);

				const FString HitBoneString = HitResult.BoneName.ToString();
				const FString HitComponentString = HitResult.Component.IsValid()
					? HitResult.Component->GetName()
					: FString(TEXT("None"));

				const bool bHeadshot =
					HitBoneString.Contains(TEXT("head"), ESearchCase::IgnoreCase) ||
					HitComponentString.Contains(TEXT("head"), ESearchCase::IgnoreCase);

				if (bHeadshot)
				{
					FinalDamage *= HeadshotMultiplier;
				}

				const float DamageApplied = EnemyBot->ApplyBulletDamage(
					FinalDamage,
					bHeadshot,
					GetController(),
					this
				);

				if (DamageApplied > 0.0f)
				{
					const bool bKilledEnemy = EnemyBot->WasKilledByLastDamage();

					ShotsHit++;
					TotalDamageDealt += DamageApplied;

					if (bHeadshot)
					{
						HeadshotHits++;
					}

					if (bKilledEnemy)
					{
						Kills++;
						CurrentKillStreak++;
						BestKillStreak = FMath::Max(BestKillStreak, CurrentKillStreak);
						AddScore(125 + (bHeadshot ? 75 : 0), TEXT("Enemy kill"));
					}
					else
					{
						AddScore(bHeadshot ? 30 : 12, bHeadshot ? TEXT("Enemy headshot") : TEXT("Enemy hit"));
					}

					ShowHitMarker(bHeadshot, bKilledEnemy);
					UpdateAmmoHUD();

					UE_LOG(
						LogTemp,
						Warning,
						TEXT("Enemy hit | Damage: %.1f | Headshot: %s | Killed: %s"),
						DamageApplied,
						bHeadshot ? TEXT("true") : TEXT("false"),
						bKilledEnemy ? TEXT("true") : TEXT("false")
					);
				}
			}
		}
	}
	else
	{
		if (bShowDebugFire)
		{
			UE_LOG(LogTemp, Warning, TEXT("Shot missed"));
		}
	}

	if (bADSCombatActive)
	{
		CurrentSpreadBloomDegrees = 0.0f;
		CurrentFireCameraShakeTime = 0.0f;
		ActiveFireCameraShakeDuration = 0.0f;
		PendingRecoilRecoveryPitch = 0.0f;
		PendingRecoilRecoveryYaw = 0.0f;
		LastRecoilTime = -999.0f;

		if (Controller && bADSFireLockActive)
		{
			Controller->SetControlRotation(ADSFireLockRotation);
		}

		if (FirstPersonCamera)
		{
			FirstPersonCamera->SetRelativeLocation(CameraRestLocation + GetLeanCameraOffset());
		}

		if (WeaponMesh && !bIsReloading && !bIsSwitchingWeapon)
		{
			WeaponMesh->SetRelativeLocation(WeaponAimLocation);
			WeaponMesh->SetRelativeRotation(WeaponAimRotation);
		}
	}
	else
	{
		CurrentSpreadBloomDegrees = FMath::Min(
			MaxSpreadBloomDegrees,
			CurrentSpreadBloomDegrees + SpreadIncreasePerShot
		);

		ApplyRecoil();
		ApplyWeaponVisualRecoil();
	}
}




void APGCharacter::UpdateStamina(float DeltaTime)
{
	if (!GetWorld())
	{
		return;
	}

	const bool bIsOnGround =
		GetCharacterMovement() &&
		GetCharacterMovement()->IsMovingOnGround();

	const bool bIsMovingOnGround =
		bIsOnGround &&
		GetVelocity().Size2D() > 20.0f;

	if (bIsSprinting && bIsMovingOnGround)
	{
		const float DrainAmount =
			SprintStaminaDrainPerSecond *
			SprintStaminaDrainMultiplier *
			DeltaTime;

		CurrentStamina = FMath::Clamp(CurrentStamina - DrainAmount, 0.0f, MaxStamina);

		if (CurrentStamina <= 0.0f)
		{
			CurrentStamina = 0.0f;
			bStaminaExhausted = true;
			StopSprint();

			UE_LOG(LogTemp, Warning, TEXT("Stamina exhausted"));
		}

		UpdateAmmoHUD();
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();
	const bool bCanRegen =
		!bIsSprinting &&
		!bIsReloading &&
		(CurrentTime - LastSprintEndTime) >= StaminaRegenDelay;

	if (bCanRegen && CurrentStamina < MaxStamina)
	{
		const float RegenAmount = StaminaRegenPerSecond * DeltaTime;
		CurrentStamina = FMath::Clamp(CurrentStamina + RegenAmount, 0.0f, MaxStamina);

		if (CurrentStamina >= MinStaminaToStartSprint)
		{
			bStaminaExhausted = false;
		}

		UpdateAmmoHUD();
	}
}

void APGCharacter::ResetCombatStats()
{
	ShotsFired = 0;
	ShotsHit = 0;
	HeadshotHits = 0;
	Kills = 0;
	TotalDamageDealt = 0.0f;

	TotalScore = 0;
	CurrentKillStreak = 0;
	BestKillStreak = 0;
	PlayerDeaths = 0;
	bIsInvulnerable = false;
	RespawnInvulnerabilityTime = 2.0f;
	LastDamageFeedbackTime = -999.0f;
	DamageFeedbackDuration = 0.45f;

	UpdateAmmoHUD();

	UE_LOG(LogTemp, Warning, TEXT("Combat stats reset"));
}

float APGCharacter::CalculateWeaponDamageByDistance(float Distance) const
{
	const float SafeFalloffStart = FMath::Max(0.0f, DamageFalloffStart);
	const float SafeFalloffEnd = FMath::Max(SafeFalloffStart + 1.0f, DamageFalloffEnd);

	if (Distance <= SafeFalloffStart)
	{
		return WeaponDamage;
	}

	if (Distance >= SafeFalloffEnd)
	{
		return MinimumWeaponDamage;
	}

	const float Alpha = FMath::Clamp(
		(Distance - SafeFalloffStart) / (SafeFalloffEnd - SafeFalloffStart),
		0.0f,
		1.0f
	);

	return FMath::Lerp(WeaponDamage, MinimumWeaponDamage, Alpha);
}

float APGCharacter::CalculateCurrentSpreadDegreesForCrosshair() const
{
	if (IsADSCombatActive())
	{
		return 0.0f;
	}

	float ResultSpreadDegrees = bIsSliding ? SprintSpreadDegrees : HipFireSpreadDegrees;

	if (bIsSprinting)
	{
		ResultSpreadDegrees = SprintSpreadDegrees;
	}

	const bool bIsOnGround =
		GetCharacterMovement() &&
		GetCharacterMovement()->IsMovingOnGround();

	const float HorizontalSpeed = GetVelocity().Size2D();
	const bool bIsMovingOnGround = bIsOnGround && HorizontalSpeed > 15.0f;
	const bool bIsInAir = !bIsOnGround;

	if (bIsInAir)
	{
		ResultSpreadDegrees += AirSpreadPenaltyDegrees;
	}
	else if (bIsMovingOnGround)
	{
		ResultSpreadDegrees += MoveSpreadPenaltyDegrees;
	}

	if (bIsCrouched && !bIsSprinting)
	{
		ResultSpreadDegrees *= CrouchSpreadMultiplier;
	}

	ResultSpreadDegrees += FMath::Abs(CurrentLeanDirection) * LeanSpreadPenaltyDegrees;
	ResultSpreadDegrees += CurrentSpreadBloomDegrees;

	return FMath::Max(0.0f, ResultSpreadDegrees);
}



bool APGCharacter::IsADSCombatActive() const
{
	if (bIsDead || bIsReloading || bIsSwitchingWeapon || bIsSliding)
	{
		return false;
	}

	// COD Bridge v3: weapon can opt out of ADS true aim, but default GrayWar/COD weapons keep it on.
	if (!CurrentWeaponConfig.bADSUsesTrueAim)
	{
		return false;
	}

	if (bIsAiming)
	{
		return true;
	}

	if (TargetFOV <= AimFOV + 0.5f)
	{
		return true;
	}

	if (FirstPersonCamera)
	{
		const float MidFOV = (NormalFOV + AimFOV) * 0.5f;
		if (FirstPersonCamera->FieldOfView <= MidFOV)
		{
			return true;
		}
	}

	if (WeaponMesh && !bIsSprinting)
	{
		const float AimLocationDistance = FVector::Dist(WeaponMesh->GetRelativeLocation(), WeaponAimLocation);
		const float AimRotationDistance = FMath::Abs((WeaponMesh->GetRelativeRotation() - WeaponAimRotation).GetNormalized().Pitch) +
			FMath::Abs((WeaponMesh->GetRelativeRotation() - WeaponAimRotation).GetNormalized().Yaw) +
			FMath::Abs((WeaponMesh->GetRelativeRotation() - WeaponAimRotation).GetNormalized().Roll);

		if (AimLocationDistance <= 6.0f && AimRotationDistance <= 8.0f)
		{
			return true;
		}
	}

	return false;
}

void APGCharacter::StartSpawnProtection()
{
	if (!GetWorld() || SpawnProtectionDuration <= 0.0f)
	{
		bSpawnProtectionActive = false;
		SpawnProtectionEndTime = -999.0f;
		return;
	}

	bSpawnProtectionActive = true;
	SpawnProtectionEndTime = GetWorld()->GetTimeSeconds() + SpawnProtectionDuration;

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Spawn protection started for %.2f seconds"),
		SpawnProtectionDuration
	);
}

void APGCharacter::UpdateSpawnProtection(float DeltaTime)
{
	if (!bSpawnProtectionActive || !GetWorld())
	{
		return;
	}

	if (GetWorld()->GetTimeSeconds() >= SpawnProtectionEndTime)
	{
		bSpawnProtectionActive = false;
		SpawnProtectionEndTime = -999.0f;

		UE_LOG(LogTemp, Warning, TEXT("Spawn protection ended"));
	}
}

bool APGCharacter::IsSpawnProtected() const
{
	if (!bSpawnProtectionActive || !GetWorld())
	{
		return false;
	}

	return GetWorld()->GetTimeSeconds() < SpawnProtectionEndTime;
}
void APGCharacter::PushRespawnStateToPlayerState(float NewRespawnTimeRemaining)
{
	if (!HasAuthority())
	{
		return;
	}

	if (APGMultiplayerPlayerState* PGPlayerState = GetPlayerState<APGMultiplayerPlayerState>())
	{
		PGPlayerState->SetRespawnState(NewRespawnTimeRemaining);
	}
}

void APGCharacter::UpdateRespawnStateReplication(float DeltaTime)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!bIsDead)
	{
		return;
	}

	float RemainingTime = DeathRespawnDelay;

	if (GetWorld())
	{
		RemainingTime = GetWorldTimerManager().GetTimerRemaining(PlayerRespawnTimerHandle);

		if (RemainingTime < 0.0f)
		{
			RemainingTime = 0.0f;
		}
	}

	PushRespawnStateToPlayerState(RemainingTime);
}
void APGCharacter::PushCombatStateToPlayerState()
{
	if (!HasAuthority())
	{
		return;
	}

	if (APGMultiplayerPlayerState* PGPlayerState = GetPlayerState<APGMultiplayerPlayerState>())
	{
		PGPlayerState->SetCombatState(CurrentHealth, MaxHealth, !bIsDead);
	}
}
void APGCharacter::UpdateMultiplayerVisuals(float DeltaTime)
{
	if (!MultiplayerTeamLight && !MultiplayerNameText)
	{
		return;
	}

	const bool bShouldShowRemoteVisuals = !IsLocallyControlled();

	if (MultiplayerTeamLight)
	{
		MultiplayerTeamLight->SetVisibility(bShouldShowRemoteVisuals, true);
	}

	if (MultiplayerNameText)
	{
		MultiplayerNameText->SetVisibility(bShouldShowRemoteVisuals, true);
	}

	if (!bShouldShowRemoteVisuals)
	{
		return;
	}

	EPGTeam CurrentTeam = EPGTeam::Neutral;
	FString TeamPrefix = TEXT("N");
	FLinearColor TeamColor = FLinearColor(0.80f, 0.80f, 0.80f, 1.0f);

	if (const APGMultiplayerPlayerState* PGPlayerState = GetPlayerState<APGMultiplayerPlayerState>())
	{
		CurrentTeam = PGPlayerState->GetPlayerTeam();
	}

	if (CurrentTeam == EPGTeam::TeamOne)
	{
		TeamPrefix = TEXT("T1");
		TeamColor = FLinearColor(0.05f, 0.35f, 1.0f, 1.0f);
	}
	else if (CurrentTeam == EPGTeam::TeamTwo)
	{
		TeamPrefix = TEXT("T2");
		TeamColor = FLinearColor(1.0f, 0.12f, 0.04f, 1.0f);
	}
	else if (CurrentTeam == EPGTeam::Spectator)
	{
		TeamPrefix = TEXT("SPEC");
		TeamColor = FLinearColor(0.35f, 1.0f, 0.45f, 1.0f);
	}

	if (MultiplayerTeamLight)
	{
		MultiplayerTeamLight->SetLightColor(TeamColor);
	}

	if (MultiplayerNameText)
	{
		const FString PlayerLabel = FString::Printf(
			TEXT("[%s] %s"),
			*TeamPrefix,
			*GetName()
		);

		MultiplayerNameText->SetText(FText::FromString(PlayerLabel));
	}
}
void APGCharacter::UpdateCrosshairVisual(float DeltaTime)
{
	if (!CrosshairWidget)
	{
		return;
	}

	const bool bShouldShowCrosshair =
		!bIsAiming &&
		!bIsSprinting &&
		!bIsSliding &&
		!bIsReloading &&
		!bIsSwitchingWeapon;

	if (!bShouldShowCrosshair)
	{
		CurrentCrosshairScale = FMath::FInterpTo(
			CurrentCrosshairScale,
			CrosshairMinScale,
			DeltaTime,
			CrosshairInterpSpeed
		);

		CrosshairWidget->SetRenderScale(FVector2D(CurrentCrosshairScale, CurrentCrosshairScale));
		return;
	}

	const float VisualSpread = CalculateCurrentSpreadDegreesForCrosshair();

	const float TargetCrosshairScale = FMath::Clamp(
		CrosshairMinScale + VisualSpread * CrosshairSpreadScaleMultiplier,
		CrosshairMinScale,
		CrosshairMaxScale
	);

	CurrentCrosshairScale = FMath::FInterpTo(
		CurrentCrosshairScale,
		TargetCrosshairScale,
		DeltaTime,
		CrosshairInterpSpeed
	);

	CrosshairWidget->SetRenderScale(FVector2D(CurrentCrosshairScale, CurrentCrosshairScale));
}

void APGCharacter::UpdateSpreadBloom(float DeltaTime)
{
	if (IsADSCombatActive())
	{
		CurrentSpreadBloomDegrees = 0.0f;
		return;
	}

	if (CurrentSpreadBloomDegrees <= 0.0f)
	{
		CurrentSpreadBloomDegrees = 0.0f;
		return;
	}

	const float RecoveryAmount = SpreadRecoverySpeed * DeltaTime;

	CurrentSpreadBloomDegrees = FMath::Max(
		0.0f,
		CurrentSpreadBloomDegrees - RecoveryAmount
	);
}




void APGCharacter::UpdateMagazineVisualReload(float DeltaTime)
{
	if (!WeaponMagazine)
	{
		return;
	}

	if (!bIsReloading || !GetWorld())
	{
		const FVector NewMagazineLocation = FMath::VInterpTo(
			WeaponMagazine->GetRelativeLocation(),
			MagazineRestLocation,
			DeltaTime,
			18.0f
		);

		WeaponMagazine->SetRelativeLocation(NewMagazineLocation);
		return;
	}

	const float ReloadElapsed = GetWorld()->GetTimeSeconds() - ReloadStartTime;

	FVector TargetMagazineLocation = MagazineRestLocation;

	// Fase 1: pequeno delay antes do carregador sair
	if (ReloadElapsed < MagazineDropStartTime)
	{
		TargetMagazineLocation = MagazineRestLocation;
	}
	// Fase 2: carregador saindo
	else if (ReloadElapsed < MagazineDropStartTime + MagazineDropDuration)
	{
		const float Alpha = FMath::Clamp(
			(ReloadElapsed - MagazineDropStartTime) / MagazineDropDuration,
			0.0f,
			1.0f
		);

		const float SmoothAlpha = FMath::SmoothStep(0.0f, 1.0f, Alpha);

		TargetMagazineLocation = FMath::Lerp(
			MagazineRestLocation,
			MagazineReloadLocation,
			SmoothAlpha
		);
	}
	// Fase 3: carregador fica fora
	else if (ReloadElapsed < MagazineInsertStartTime)
	{
		TargetMagazineLocation = MagazineReloadLocation;
	}
	// Fase 4: carregador entrando de volta
	else if (ReloadElapsed < MagazineInsertStartTime + MagazineInsertDuration)
	{
		const float Alpha = FMath::Clamp(
			(ReloadElapsed - MagazineInsertStartTime) / MagazineInsertDuration,
			0.0f,
			1.0f
		);

		const float SmoothAlpha = FMath::SmoothStep(0.0f, 1.0f, Alpha);

		TargetMagazineLocation = FMath::Lerp(
			MagazineReloadLocation,
			MagazineRestLocation,
			SmoothAlpha
		);
	}
	// Fase 5: garante que voltou pro lugar certo
	else
	{
		TargetMagazineLocation = MagazineRestLocation;
	}

	WeaponMagazine->SetRelativeLocation(TargetMagazineLocation);
}

void APGCharacter::Die()
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;
	// Package59B: visual combat death sync.
	PGHUDCombatDeaths++;
	PGHUDCombatStreak = 0;
	// Package53D death marker: restore full ammo once the next life starts.
	bPGAmmoResetPendingAfterDeath = true;

	// PG death combat state replication
	PushCombatStateToPlayerState();
	// PG death respawn countdown replication
	PushRespawnStateToPlayerState(DeathRespawnDelay);
	bIsInvulnerable = false;
	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(InvulnerabilityTimerHandle);
	}
	PlayerDeaths++;
	CurrentKillStreak = 0;

	bIsFiring = false;
	bIsSprinting = false;
	bIsAiming = false;
	bIsReloading = false;
	bIsSliding = false;
	TargetLeanDirection = 0.0f;
	CurrentLeanDirection = 0.0f;

	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(ReloadTimerHandle);
		GetWorldTimerManager().ClearTimer(SprintOutFireTimerHandle);
		GetWorldTimerManager().ClearTimer(WeaponSwitchTimerHandle);
	}

	if (GetCharacterMovement())
	{
		GetCharacterMovement()->DisableMovement();
	}

	SetActorEnableCollision(false);

	UpdateTargetFOV();
	UpdateCrosshairVisibility();
	SetReloadHUDVisible(false);
	UpdateAmmoHUD();

	UE_LOG(LogTemp, Error, TEXT("Player died. Respawning in %.1f seconds."), DeathRespawnDelay);

	if (GetWorld())
	{
		GetWorldTimerManager().SetTimer(
			PlayerRespawnTimerHandle,
			this,
			&APGCharacter::RespawnPlayer,
			DeathRespawnDelay,
			false
		);
	}
}

void APGCharacter::ForceMultiplayerRoundReset()
{
	if (!HasAuthority())
	{
		return;
	}

	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(PlayerRespawnTimerHandle);
	}

	bIsDead = false;
	CurrentHealth = MaxHealth;
	CurrentArmor = MaxArmor;

	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);

	if (GetCharacterMovement())
	{
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}

	InitializeWeaponInventory();

	PushCombatStateToPlayerState();
	PushRespawnStateToPlayerState(0.0f);

	StartSpawnProtection();

	UE_LOG(LogTemp, Warning, TEXT("TDM round start reset applied to %s"), *GetName());
}
void APGCharacter::RespawnPlayer()
{
	bIsDead = false;
	// PG respawn spawn protection
	StartSpawnProtection();

	CurrentHealth = MaxHealth;
	CurrentArmor = 0.0f;
	CurrentStamina = MaxStamina;
	bStaminaExhausted = false;

	// PG respawn combat state replication
	PushCombatStateToPlayerState();
	// PG respawn countdown clear replication
	PushRespawnStateToPlayerState(0.0f);

	bIsFiring = false;
	bIsSprinting = false;
	bIsAiming = false;
	bIsReloading = false;
	bIsSliding = false;
	bIsSwitchingWeapon = false;
	TargetLeanDirection = 0.0f;
	CurrentLeanDirection = 0.0f;

		// PG TDM respawn uses team spawn
	bool bUsedTeamSpawnRespawn = false;

	if (GetWorld())
	{
		if (APGMultiplayerGameMode* MultiplayerGameMode = GetWorld()->GetAuthGameMode<APGMultiplayerGameMode>())
		{
			SetActorEnableCollision(true);
			MultiplayerGameMode->MoveControllerToTeamSpawn(GetController());

			RespawnLocation = GetActorLocation();
			RespawnRotation = GetActorRotation();

	// PG initial spawn protection
	StartSpawnProtection();

	// PG initial combat state replication
	PushCombatStateToPlayerState();
			bUsedTeamSpawnRespawn = true;
		}
	}

	if (!bUsedTeamSpawnRespawn)
	{
		SetActorLocationAndRotation(RespawnLocation, RespawnRotation, false, nullptr, ETeleportType::TeleportPhysics);
		SetActorEnableCollision(true);
	}

	if (GetCharacterMovement())
	{
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->BrakingFrictionFactor = DefaultBrakingFrictionFactor;
	}

	ApplyCurrentMovementSpeed();
	UpdateTargetFOV();
	UpdateCrosshairVisibility();

	bIsInvulnerable = true;
	LastDamageFeedbackTime = -999.0f;

	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(InvulnerabilityTimerHandle);
		GetWorldTimerManager().SetTimer(
			InvulnerabilityTimerHandle,
			this,
			&APGCharacter::EndRespawnInvulnerability,
			RespawnInvulnerabilityTime,
			false
		);
	}

	UE_LOG(LogTemp, Warning, TEXT("Respawn protection enabled for %.1f seconds"), RespawnInvulnerabilityTime);
	UpdateAmmoHUD();

	UE_LOG(LogTemp, Warning, TEXT("Player respawned | HP: %.0f/%.0f"), CurrentHealth, MaxHealth);
}

void APGCharacter::EndRespawnInvulnerability()
{
	bIsInvulnerable = false;
	UpdateAmmoHUD();

	UE_LOG(LogTemp, Warning, TEXT("Respawn protection ended"));
}

FPGWeaponConfig APGCharacter::BuildWeaponConfigFromCODWeaponDataAsset(UPGCODWeaponDataAsset* WeaponDataAsset, const FPGWeaponConfig& FallbackConfig) const
{
	FPGWeaponConfig Result = FallbackConfig;

	if (!WeaponDataAsset)
	{
		return Result;
	}

	const FPGWeaponDefinition& Weapon = WeaponDataAsset->Weapon;

	Result.WeaponId = Weapon.WeaponId;
	Result.WeaponName = Weapon.DisplayName.IsEmpty()
		? Weapon.WeaponId.ToString()
		: Weapon.DisplayName;
	Result.WeaponCategory = Weapon.Category;

	Result.Damage = FMath::Max(0.0f, Weapon.Damage.Damage);
	Result.MinimumDamage = FMath::Clamp(Weapon.Damage.MinimumDamage, 0.0f, Result.Damage);
	Result.HeadshotMultiplier = FMath::Max(1.0f, Weapon.Damage.HeadshotMultiplier);
	Result.DamageFalloffStart = FMath::Max(0.0f, Weapon.Damage.DamageFalloffStart);
	Result.DamageFalloffEnd = FMath::Max(Result.DamageFalloffStart + 1.0f, Weapon.Damage.DamageFalloffEnd);

	Result.MagazineSize = FMath::Max(1, Weapon.Ammo.MagazineSize);
	Result.InitialReserveAmmo = FMath::Max(0, Weapon.Ammo.InitialReserveAmmo);
	Result.ReloadDuration = FMath::Max(0.01f, Weapon.Ammo.ReloadDuration);
	Result.TacticalReloadDuration = FMath::Max(0.01f, Weapon.Ammo.TacticalReloadDuration);
	Result.EmptyReloadDuration = FMath::Max(0.01f, Weapon.Ammo.EmptyReloadDuration);

	Result.HipFireSpreadDegrees = FMath::Max(0.0f, Weapon.Accuracy.HipFireSpreadDegrees);
	Result.bADSUsesTrueAim = Weapon.Accuracy.bADSUsesTrueAim;
	Result.AimSpreadDegrees = Result.bADSUsesTrueAim ? 0.0f : FMath::Max(0.0f, Weapon.Accuracy.AimSpreadDegrees);
	Result.SprintSpreadDegrees = FMath::Max(0.0f, Weapon.Accuracy.SprintSpreadDegrees);
	Result.MoveSpreadPenaltyDegrees = FMath::Max(0.0f, Weapon.Accuracy.MoveSpreadPenaltyDegrees);
	Result.AirSpreadPenaltyDegrees = FMath::Max(0.0f, Weapon.Accuracy.AirSpreadPenaltyDegrees);
	Result.SpreadIncreasePerShot = FMath::Max(0.0f, Weapon.Accuracy.SpreadIncreasePerShot);
	Result.MaxSpreadBloomDegrees = FMath::Max(0.0f, Weapon.Accuracy.MaxSpreadBloomDegrees);
	Result.SpreadRecoverySpeed = FMath::Max(0.0f, Weapon.Accuracy.SpreadRecoverySpeed);

	Result.CameraRecoilPitch = FMath::Max(0.0f, Weapon.Recoil.HipCameraRecoilPitch);
	Result.CameraRecoilYawMin = Weapon.Recoil.HipCameraRecoilYawMin;
	Result.CameraRecoilYawMax = Weapon.Recoil.HipCameraRecoilYawMax;

	const float FireRateShotsPerSecond = Weapon.Handling.FireRateRPM > 0.0f
		? Weapon.Handling.FireRateRPM / 60.0f
		: FallbackConfig.FireRate;
	Result.FireRate = FMath::Max(0.01f, FireRateShotsPerSecond);
	Result.DefaultFireMode = Weapon.Handling.DefaultFireMode;
	Result.bSupportsAuto = Weapon.Handling.bSupportsAuto;
	Result.bSupportsSemiAuto = Weapon.Handling.bSupportsSemiAuto;
	Result.bSupportsBurst = Weapon.Handling.bSupportsBurst;
	Result.bAutomaticFire = Result.DefaultFireMode == EPGFireMode::Auto && Result.bSupportsAuto;

	if (!Result.bSupportsAuto && Result.bSupportsSemiAuto)
	{
		Result.bAutomaticFire = false;
	}
	else if (Result.bSupportsAuto && !Result.bSupportsSemiAuto)
	{
		Result.bAutomaticFire = true;
	}

	Result.WeaponWalkSpeed = FMath::Max(1.0f, Weapon.Handling.WeaponWalkSpeed);
	Result.WeaponSprintSpeed = FMath::Max(1.0f, Weapon.Handling.WeaponSprintSpeed);
	Result.WeaponAimWalkSpeed = FMath::Max(1.0f, Weapon.Handling.WeaponAimWalkSpeed);
	Result.WeaponSwitchDuration = FMath::Max(0.01f, Weapon.Handling.WeaponSwitchDuration);

	const float AimInTime = FMath::Max(0.01f, Weapon.Handling.AimInTime);
	Result.WeaponAimInterpSpeed = FMath::Clamp(2.0f / AimInTime, 6.0f, 24.0f);

	return Result;
}

bool APGCharacter::RebuildWeaponInventoryFromCODAssets()
{
	TArray<UPGCODWeaponDataAsset*> CODWeapons;

	if (PrimaryCODWeaponDataAsset)
	{
		CODWeapons.Add(PrimaryCODWeaponDataAsset);
	}

	if (SecondaryCODWeaponDataAsset)
	{
		CODWeapons.Add(SecondaryCODWeaponDataAsset);
	}

	if (CODWeapons.Num() == 0 && CODLoadoutComponent && CODLoadoutComponent->IsCurrentLoadoutUsable())
	{
		const FPGPlayerLoadout Loadout = CODLoadoutComponent->GetCurrentLoadout();

		if (UPGCODWeaponDataAsset* PrimaryWeapon = CODLoadoutComponent->FindWeapon(Loadout.PrimaryWeaponId))
		{
			CODWeapons.Add(PrimaryWeapon);
		}

		if (UPGCODWeaponDataAsset* SecondaryWeapon = CODLoadoutComponent->FindWeapon(Loadout.SecondaryWeaponId))
		{
			CODWeapons.Add(SecondaryWeapon);
		}
	}

	if (CODWeapons.Num() == 0)
	{
		return false;
	}

	const FPGWeaponConfig FallbackPrimary = WeaponInventory.IsValidIndex(0) ? WeaponInventory[0] : CurrentWeaponConfig;
	const FPGWeaponConfig FallbackSecondary = WeaponInventory.IsValidIndex(1) ? WeaponInventory[1] : FallbackPrimary;

	WeaponInventory.Empty();
	SavedMagazineAmmoByWeapon.Empty();
	SavedReserveAmmoByWeapon.Empty();

	for (int32 Index = 0; Index < CODWeapons.Num(); ++Index)
	{
		const FPGWeaponConfig& FallbackConfig = (Index == 0) ? FallbackPrimary : FallbackSecondary;
		WeaponInventory.Add(BuildWeaponConfigFromCODWeaponDataAsset(CODWeapons[Index], FallbackConfig));
	}

	if (!WeaponInventory.IsValidIndex(0))
	{
		return false;
	}

	CurrentWeaponSlotIndex = 0;
	CurrentWeaponConfig = WeaponInventory[CurrentWeaponSlotIndex];
	PendingWeaponConfig = CurrentWeaponConfig;

	ApplyWeaponConfig();
	RestoreCurrentWeaponAmmoOrInitialize();
	ApplyCurrentMovementSpeed();
	UpdateTargetFOV();
	UpdateCrosshairVisibility();

	UE_LOG(LogTemp, Warning, TEXT("COD loadout bridge active | Weapons loaded: %d | Primary: %s"), WeaponInventory.Num(), *CurrentWeaponConfig.WeaponName);
	return true;
}
void APGCharacter::InitializeWeaponInventory()
{
	WeaponInventory.Empty();

	FPGWeaponConfig MP7Config;

	MP7Config.WeaponName = TEXT("MP7");
	MP7Config.FireRate = 10.0f;
	MP7Config.bAutomaticFire = true;
	MP7Config.WeaponId = TEXT("MP7_TEST");
	MP7Config.WeaponCategory = EPGWeaponCategory::SubmachineGun;
	MP7Config.DefaultFireMode = EPGFireMode::Auto;
	MP7Config.bSupportsAuto = true;
	MP7Config.bSupportsSemiAuto = true;
	MP7Config.bSupportsBurst = false;
	MP7Config.bADSUsesTrueAim = true;

	MP7Config.WeaponWalkSpeed = 610.0f;
	MP7Config.WeaponSprintSpeed = 840.0f;
	MP7Config.WeaponAimWalkSpeed = 455.0f;
	MP7Config.WeaponReloadWalkSpeed = 470.0f;
	MP7Config.WeaponCrouchWalkSpeed = 330.0f;
	MP7Config.SprintOutFireDelay = 0.10f;
	MP7Config.WeaponAimInterpSpeed = 17.0f;
	MP7Config.WeaponSwitchDuration = 0.34f;
	MP7Config.WeaponSwitchInterpSpeed = 14.5f;

	MP7Config.LeanCameraRollDegrees = 7.0f;
	MP7Config.LeanCameraSideOffset = 15.0f;
	MP7Config.LeanWeaponSideOffset = 2.5f;
	MP7Config.LeanWeaponRollDegrees = -5.0f;
	MP7Config.LeanInterpSpeed = 12.5f;
	MP7Config.LeanWalkSpeedMultiplier = 0.84f;
	MP7Config.LeanSpreadPenaltyDegrees = 0.22f;

	MP7Config.SprintStaminaDrainMultiplier = 0.90f;

	MP7Config.SlideSpeed = 1120.0f;
	MP7Config.SlideDuration = 0.58f;
	MP7Config.SlideCooldown = 0.55f;
	MP7Config.SlideStaminaCost = 16.0f;
	MP7Config.SlideFrictionMultiplier = 0.30f;

	MP7Config.MagazineSize = 30;
	MP7Config.InitialReserveAmmo = 90;
	MP7Config.ReloadDuration = 2.2f;
	MP7Config.TacticalReloadDuration = 1.8f;
	MP7Config.EmptyReloadDuration = 2.35f;

	MP7Config.Damage = 34.0f;
	MP7Config.MinimumDamage = 18.0f;
	MP7Config.DamageFalloffStart = 1800.0f;
	MP7Config.DamageFalloffEnd = 6500.0f;
	MP7Config.HeadshotMultiplier = 2.0f;

	MP7Config.HipFireSpreadDegrees = 2.0f;
	MP7Config.AimSpreadDegrees =  0.0f;
	MP7Config.SprintSpreadDegrees = 5.0f;

	MP7Config.MoveSpreadPenaltyDegrees = 0.95f;
	MP7Config.AirSpreadPenaltyDegrees = 3.0f;
	MP7Config.AimMovementSpreadMultiplier = 0.35f;
	MP7Config.CrouchSpreadMultiplier = 0.74f;

	MP7Config.CrosshairMinScale = 1.0f;
	MP7Config.CrosshairMaxScale = 1.95f;
	MP7Config.CrosshairSpreadScaleMultiplier = 0.17f;

	MP7Config.SpreadIncreasePerShot = 0.18f;
	MP7Config.MaxSpreadBloomDegrees = 3.0f;
	MP7Config.SpreadRecoverySpeed = 5.5f;

	MP7Config.CameraRecoilPitch = 0.38f;
	MP7Config.CameraRecoilYawMin = -0.13f;
	MP7Config.CameraRecoilYawMax = 0.13f;
	MP7Config.VisualKickBack = -3.2f;
	MP7Config.VisualKickUp = 1.6f;
	MP7Config.VisualPitchKick = -1.6f;
	MP7Config.VisualYawKick = 0.55f;

	MP7Config.RecoilRecoveryPercent = 0.50f;
	MP7Config.RecoilRecoveryDelay = 0.055f;
	MP7Config.RecoilRecoverySpeed = 7.5f;

	MP7Config.FireSoundVolume = 0.34f;
	MP7Config.FireSoundPitch = 1.08f;
	MP7Config.MuzzleFlashIntensity = 4200.0f;
	MP7Config.MuzzleFlashRadius = 75.0f;
	MP7Config.MuzzleFlashTime = 0.035f;

	MP7Config.FireCameraShakeDuration = 0.055f;
	MP7Config.FireCameraShakeAmount = 0.28f;
	MP7Config.FireCameraShakeFrequency = 58.0f;

	WeaponInventory.Add(MP7Config);

	FPGWeaponConfig RifleConfig;

	RifleConfig.WeaponName = TEXT("Rifle Test");
	RifleConfig.FireRate = 7.0f;
	RifleConfig.bAutomaticFire = false;
	RifleConfig.WeaponId = TEXT("RIFLE_TEST");
	RifleConfig.WeaponCategory = EPGWeaponCategory::AssaultRifle;
	RifleConfig.DefaultFireMode = EPGFireMode::SemiAuto;
	RifleConfig.bSupportsAuto = true;
	RifleConfig.bSupportsSemiAuto = true;
	RifleConfig.bSupportsBurst = false;
	RifleConfig.bADSUsesTrueAim = true;

	RifleConfig.WeaponWalkSpeed = 570.0f;
	RifleConfig.WeaponSprintSpeed = 790.0f;
	RifleConfig.WeaponAimWalkSpeed = 360.0f;
	RifleConfig.WeaponReloadWalkSpeed = 390.0f;
	RifleConfig.WeaponCrouchWalkSpeed = 275.0f;
	RifleConfig.SprintOutFireDelay = 0.18f;
	RifleConfig.WeaponAimInterpSpeed = 10.5f;
	RifleConfig.WeaponSwitchDuration = 0.56f;
	RifleConfig.WeaponSwitchInterpSpeed = 9.5f;

	RifleConfig.LeanCameraRollDegrees = 6.0f;
	RifleConfig.LeanCameraSideOffset = 12.0f;
	RifleConfig.LeanWeaponSideOffset = 2.0f;
	RifleConfig.LeanWeaponRollDegrees = -4.0f;
	RifleConfig.LeanInterpSpeed = 8.5f;
	RifleConfig.LeanWalkSpeedMultiplier = 0.76f;
	RifleConfig.LeanSpreadPenaltyDegrees = 0.32f;

	RifleConfig.SprintStaminaDrainMultiplier = 1.15f;

	RifleConfig.SlideSpeed = 980.0f;
	RifleConfig.SlideDuration = 0.48f;
	RifleConfig.SlideCooldown = 0.75f;
	RifleConfig.SlideStaminaCost = 24.0f;
	RifleConfig.SlideFrictionMultiplier = 0.45f;

	RifleConfig.MagazineSize = 25;
	RifleConfig.InitialReserveAmmo = 75;
	RifleConfig.ReloadDuration = 2.45f;
	RifleConfig.TacticalReloadDuration = 2.05f;
	RifleConfig.EmptyReloadDuration = 2.75f;

	RifleConfig.Damage = 42.0f;
	RifleConfig.MinimumDamage = 28.0f;
	RifleConfig.DamageFalloffStart = 3200.0f;
	RifleConfig.DamageFalloffEnd = 9000.0f;
	RifleConfig.HeadshotMultiplier = 2.0f;

	RifleConfig.HipFireSpreadDegrees = 1.35f;
	RifleConfig.AimSpreadDegrees =  0.0f;
	RifleConfig.SprintSpreadDegrees = 4.0f;

	RifleConfig.MoveSpreadPenaltyDegrees = 0.55f;
	RifleConfig.AirSpreadPenaltyDegrees = 2.0f;
	RifleConfig.AimMovementSpreadMultiplier = 0.25f;
	RifleConfig.CrouchSpreadMultiplier = 0.68f;

	RifleConfig.CrosshairMinScale = 0.92f;
	RifleConfig.CrosshairMaxScale = 1.45f;
	RifleConfig.CrosshairSpreadScaleMultiplier = 0.12f;

	RifleConfig.SpreadIncreasePerShot = 0.08f;
	RifleConfig.MaxSpreadBloomDegrees = 1.15f;
	RifleConfig.SpreadRecoverySpeed = 6.5f;

	RifleConfig.CameraRecoilPitch = 0.68f;
	RifleConfig.CameraRecoilYawMin = -0.22f;
	RifleConfig.CameraRecoilYawMax = 0.22f;
	RifleConfig.VisualKickBack = -5.4f;
	RifleConfig.VisualKickUp = 2.8f;
	RifleConfig.VisualPitchKick = -3.0f;
	RifleConfig.VisualYawKick = 0.95f;

	RifleConfig.RecoilRecoveryPercent = 0.62f;
	RifleConfig.RecoilRecoveryDelay = 0.085f;
	RifleConfig.RecoilRecoverySpeed = 6.2f;

	RifleConfig.FireSoundVolume = 0.48f;
	RifleConfig.FireSoundPitch = 0.88f;
	RifleConfig.MuzzleFlashIntensity = 6800.0f;
	RifleConfig.MuzzleFlashRadius = 105.0f;
	RifleConfig.MuzzleFlashTime = 0.045f;

	RifleConfig.FireCameraShakeDuration = 0.085f;
	RifleConfig.FireCameraShakeAmount = 0.70f;
	RifleConfig.FireCameraShakeFrequency = 44.0f;

	WeaponInventory.Add(RifleConfig);

	CurrentWeaponSlotIndex = 0;

	if (WeaponInventory.IsValidIndex(CurrentWeaponSlotIndex))
	{
		CurrentWeaponConfig = WeaponInventory[CurrentWeaponSlotIndex];
	}

	UE_LOG(LogTemp, Warning, TEXT("Weapon inventory initialized with %d weapon(s)"), WeaponInventory.Num());


	// Package54: apply COD Weapon Data Assets after fallback inventory is built.

	PGApplyCODWeaponDataAssetsToRuntimeInventory();

}

void APGCharacter::EquipWeaponSlot1()
{
	EquipWeaponSlot(0);
}

void APGCharacter::EquipWeaponSlot2()
{
	EquipWeaponSlot(1);
}

void APGCharacter::EquipNextWeapon()
{
	if (WeaponInventory.Num() <= 0 || bIsSwitchingWeapon)
	{
		return;
	}

	const int32 NextSlotIndex = (CurrentWeaponSlotIndex + 1) % WeaponInventory.Num();
	EquipWeaponSlot(NextSlotIndex);
}

void APGCharacter::EquipPreviousWeapon()
{
	if (WeaponInventory.Num() <= 0 || bIsSwitchingWeapon)
	{
		return;
	}

	const int32 PreviousSlotIndex =
		(CurrentWeaponSlotIndex - 1 + WeaponInventory.Num()) % WeaponInventory.Num();

	EquipWeaponSlot(PreviousSlotIndex);
}

void APGCharacter::EquipWeaponSlot(int32 SlotIndex)
{
	if (bIsSwitchingWeapon)
	{
		return;
	}

	if (!WeaponInventory.IsValidIndex(SlotIndex))
	{
		UE_LOG(LogTemp, Warning, TEXT("Invalid weapon slot: %d"), SlotIndex);
		return;
	}

	if (SlotIndex == CurrentWeaponSlotIndex && !bIsSwitchingWeapon)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Weapon slot already equipped: %d | %s"),
			SlotIndex + 1,
			*CurrentWeaponConfig.WeaponName
		);
		return;
	}

	CurrentWeaponSlotIndex = SlotIndex;
	EquipWeaponConfig(WeaponInventory[SlotIndex]);
}

void APGCharacter::ToggleFireMode()
{
	if (bIsSwitchingWeapon || bIsReloading)
	{
		return;
	}

	const bool bCanAuto = CurrentWeaponConfig.bSupportsAuto;
	const bool bCanSemi = CurrentWeaponConfig.bSupportsSemiAuto;

	if (bCanAuto && bCanSemi)
	{
		CurrentWeaponConfig.bAutomaticFire = !CurrentWeaponConfig.bAutomaticFire;
	}
	else if (bCanAuto)
	{
		CurrentWeaponConfig.bAutomaticFire = true;
	}
	else if (bCanSemi)
	{
		CurrentWeaponConfig.bAutomaticFire = false;
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Weapon has no supported fire mode: %s"), *CurrentWeaponConfig.WeaponName);
		return;
	}

	bCurrentWeaponAutomaticFire = CurrentWeaponConfig.bAutomaticFire;
	CurrentWeaponConfig.DefaultFireMode = bCurrentWeaponAutomaticFire ? EPGFireMode::Auto : EPGFireMode::SemiAuto;

	if (WeaponInventory.IsValidIndex(CurrentWeaponSlotIndex))
	{
		WeaponInventory[CurrentWeaponSlotIndex].bAutomaticFire = CurrentWeaponConfig.bAutomaticFire;
		WeaponInventory[CurrentWeaponSlotIndex].DefaultFireMode = CurrentWeaponConfig.DefaultFireMode;
	}

	bIsFiring = false;

	UpdateAmmoHUD();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Fire mode changed: %s | %s"),
		*CurrentWeaponConfig.WeaponName,
		bCurrentWeaponAutomaticFire ? TEXT("AUTO") : TEXT("SEMI")
	);
}


void APGCharacter::EquipMP7()
{
	EquipWeaponSlot(0);
}

void APGCharacter::EquipRifleTest()
{
	EquipWeaponSlot(1);
}


void APGCharacter::EquipWeaponConfig(const FPGWeaponConfig& NewWeaponConfig)
{
	if (NewWeaponConfig.WeaponName == CurrentWeaponConfig.WeaponName && !bIsSwitchingWeapon)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Weapon already equipped: %s"),
			*CurrentWeaponConfig.WeaponName
		);
		return;
	}

	// Save current weapon ammo before changing weapon.
	SaveCurrentWeaponAmmo();

	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(ReloadTimerHandle);
		GetWorldTimerManager().ClearTimer(WeaponSwitchTimerHandle);
		WeaponSwitchStartTime = GetWorld()->GetTimeSeconds();
	}

	PendingWeaponConfig = NewWeaponConfig;

	WeaponSwitchDuration = FMath::Max(0.01f, PendingWeaponConfig.WeaponSwitchDuration);
	WeaponSwitchInterpSpeed = FMath::Max(0.01f, PendingWeaponConfig.WeaponSwitchInterpSpeed);

	bIsSwitchingWeapon = true;
	bIsReloading = false;
	bIsEmptyReload = false;
	bIsFiring = false;
	bIsAiming = false;
	bIsSprinting = false;
	bIsSliding = false;
	UnCrouch();
	GetCharacterMovement()->BrakingFrictionFactor = DefaultBrakingFrictionFactor;
	TargetLeanDirection = 0.0f;
	CurrentFireCameraShakeTime = 0.0f;
	PendingRecoilRecoveryPitch = 0.0f;
	PendingRecoilRecoveryYaw = 0.0f;
	CurrentSpreadBloomDegrees = 0.0f;

	ApplyCurrentMovementSpeed();

	SetReloadHUDVisible(false);
	UpdateTargetFOV();
	UpdateCrosshairVisibility();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Switching weapon to: %s"),
		*PendingWeaponConfig.WeaponName
	);

	if (GetWorld())
	{
		GetWorldTimerManager().SetTimer(
			WeaponSwitchTimerHandle,
			this,
			&APGCharacter::FinishWeaponSwitch,
			WeaponSwitchDuration,
			false
		);
	}
	else
	{
		FinishWeaponSwitch();
	}
}

void APGCharacter::FinishWeaponSwitch()
{
	CurrentWeaponConfig = PendingWeaponConfig;

	ApplyWeaponConfig();
	RestoreCurrentWeaponAmmoOrInitialize();

	bIsSwitchingWeapon = false;
	bIsReloading = false;
	bIsEmptyReload = false;
	bIsFiring = false;
	bIsAiming = false;
	bIsSprinting = false;
	bIsSliding = false;
	UnCrouch();
	GetCharacterMovement()->BrakingFrictionFactor = DefaultBrakingFrictionFactor;
	TargetLeanDirection = 0.0f;
	CurrentSpreadBloomDegrees = 0.0f;
	PendingRecoilRecoveryPitch = 0.0f;
	PendingRecoilRecoveryYaw = 0.0f;

	ApplyCurrentMovementSpeed();

	LastFireTime = -TimeBetweenShots;

	SetReloadHUDVisible(false);
	UpdateAmmoHUD();
	UpdateTargetFOV();
	UpdateCrosshairVisibility();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Equipped weapon: %s | Ammo: %d / %d"),
		*CurrentWeaponConfig.WeaponName,
		CurrentAmmoInMagazine,
		ReserveAmmo
	);
}


void APGCharacter::SaveCurrentWeaponAmmo()
{
	const FString WeaponKey = CurrentWeaponConfig.WeaponName;

	if (WeaponKey.IsEmpty())
	{
		return;
	}

	SavedMagazineAmmoByWeapon.FindOrAdd(WeaponKey) = CurrentAmmoInMagazine;
	SavedReserveAmmoByWeapon.FindOrAdd(WeaponKey) = ReserveAmmo;
}

void APGCharacter::RestoreCurrentWeaponAmmoOrInitialize()
{
	const FString WeaponKey = CurrentWeaponConfig.WeaponName;

	if (WeaponKey.IsEmpty())
	{
		CurrentAmmoInMagazine = MaxAmmoInMagazine;
		ReserveAmmo = FMath::Max(0, CurrentWeaponConfig.InitialReserveAmmo);
		return;
	}

	const int32* SavedMagazineAmmo = SavedMagazineAmmoByWeapon.Find(WeaponKey);
	const int32* SavedReserveAmmo = SavedReserveAmmoByWeapon.Find(WeaponKey);

	if (SavedMagazineAmmo && SavedReserveAmmo)
	{
		CurrentAmmoInMagazine = FMath::Clamp(*SavedMagazineAmmo, 0, MaxAmmoInMagazine);
		ReserveAmmo = FMath::Max(0, *SavedReserveAmmo);
		return;
	}

	CurrentAmmoInMagazine = MaxAmmoInMagazine;
	ReserveAmmo = FMath::Max(0, CurrentWeaponConfig.InitialReserveAmmo);

	SavedMagazineAmmoByWeapon.Add(WeaponKey, CurrentAmmoInMagazine);
	SavedReserveAmmoByWeapon.Add(WeaponKey, ReserveAmmo);
}

void APGCharacter::ApplyWeaponConfig()
{
	FireRate = FMath::Max(0.01f, CurrentWeaponConfig.FireRate);

	if (CurrentWeaponConfig.bAutomaticFire && !CurrentWeaponConfig.bSupportsAuto)
	{
		CurrentWeaponConfig.bAutomaticFire = false;
	}
	else if (!CurrentWeaponConfig.bAutomaticFire && !CurrentWeaponConfig.bSupportsSemiAuto && CurrentWeaponConfig.bSupportsAuto)
	{
		CurrentWeaponConfig.bAutomaticFire = true;
	}

	bCurrentWeaponAutomaticFire = CurrentWeaponConfig.bAutomaticFire;
	TimeBetweenShots = 1.0f / FireRate;

	WalkSpeed = FMath::Max(1.0f, CurrentWeaponConfig.WeaponWalkSpeed);
	SprintSpeed = FMath::Max(1.0f, CurrentWeaponConfig.WeaponSprintSpeed);
	AimWalkSpeed = FMath::Max(1.0f, CurrentWeaponConfig.WeaponAimWalkSpeed);
	ReloadWalkSpeed = FMath::Max(1.0f, CurrentWeaponConfig.WeaponReloadWalkSpeed);
	CrouchWalkSpeed = FMath::Max(1.0f, CurrentWeaponConfig.WeaponCrouchWalkSpeed);
	GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchWalkSpeed;
	SprintOutFireDelay = FMath::Max(0.0f, CurrentWeaponConfig.SprintOutFireDelay);
	WeaponAimInterpSpeed = FMath::Max(0.01f, CurrentWeaponConfig.WeaponAimInterpSpeed);
	WeaponSwitchDuration = FMath::Max(0.01f, CurrentWeaponConfig.WeaponSwitchDuration);
	WeaponSwitchInterpSpeed = FMath::Max(0.01f, CurrentWeaponConfig.WeaponSwitchInterpSpeed);

	LeanCameraRollDegrees = FMath::Max(0.0f, CurrentWeaponConfig.LeanCameraRollDegrees);
	LeanCameraSideOffset = FMath::Max(0.0f, CurrentWeaponConfig.LeanCameraSideOffset);
	LeanWeaponSideOffset = CurrentWeaponConfig.LeanWeaponSideOffset;
	LeanWeaponRollDegrees = CurrentWeaponConfig.LeanWeaponRollDegrees;
	LeanInterpSpeed = FMath::Max(0.01f, CurrentWeaponConfig.LeanInterpSpeed);
	LeanWalkSpeedMultiplier = FMath::Clamp(CurrentWeaponConfig.LeanWalkSpeedMultiplier, 0.2f, 1.0f);
	LeanSpreadPenaltyDegrees = FMath::Max(0.0f, CurrentWeaponConfig.LeanSpreadPenaltyDegrees);
	SprintStaminaDrainMultiplier = FMath::Max(0.1f, CurrentWeaponConfig.SprintStaminaDrainMultiplier);

	SlideSpeed = FMath::Max(1.0f, CurrentWeaponConfig.SlideSpeed);
	SlideDuration = FMath::Max(0.05f, CurrentWeaponConfig.SlideDuration);
	SlideCooldown = FMath::Max(0.0f, CurrentWeaponConfig.SlideCooldown);
	SlideStaminaCost = FMath::Max(0.0f, CurrentWeaponConfig.SlideStaminaCost);
	SlideFrictionMultiplier = FMath::Clamp(CurrentWeaponConfig.SlideFrictionMultiplier, 0.05f, 1.0f);

	MaxAmmoInMagazine = FMath::Max(1, CurrentWeaponConfig.MagazineSize);
	CurrentAmmoInMagazine = MaxAmmoInMagazine;
	ReserveAmmo = FMath::Max(0, CurrentWeaponConfig.InitialReserveAmmo);

	TacticalReloadDuration = FMath::Max(0.01f, CurrentWeaponConfig.TacticalReloadDuration);
	EmptyReloadDuration = FMath::Max(TacticalReloadDuration, CurrentWeaponConfig.EmptyReloadDuration);
	ReloadDuration = FMath::Max(0.01f, CurrentWeaponConfig.ReloadDuration);

	WeaponDamage = FMath::Max(0.0f, CurrentWeaponConfig.Damage);
	MinimumWeaponDamage = FMath::Clamp(CurrentWeaponConfig.MinimumDamage, 0.0f, WeaponDamage);
	DamageFalloffStart = FMath::Max(0.0f, CurrentWeaponConfig.DamageFalloffStart);
	DamageFalloffEnd = FMath::Max(DamageFalloffStart + 1.0f, CurrentWeaponConfig.DamageFalloffEnd);
	HeadshotMultiplier = FMath::Max(1.0f, CurrentWeaponConfig.HeadshotMultiplier);

	HipFireSpreadDegrees = FMath::Max(0.0f, CurrentWeaponConfig.HipFireSpreadDegrees);
	AimSpreadDegrees =  0.0f;
	SprintSpreadDegrees = FMath::Max(0.0f, CurrentWeaponConfig.SprintSpreadDegrees);
	MoveSpreadPenaltyDegrees = FMath::Max(0.0f, CurrentWeaponConfig.MoveSpreadPenaltyDegrees);
	AirSpreadPenaltyDegrees = FMath::Max(0.0f, CurrentWeaponConfig.AirSpreadPenaltyDegrees);
	AimMovementSpreadMultiplier = FMath::Clamp(CurrentWeaponConfig.AimMovementSpreadMultiplier, 0.0f, 1.0f);
	CrouchSpreadMultiplier = FMath::Clamp(CurrentWeaponConfig.CrouchSpreadMultiplier, 0.25f, 1.0f);

	CrosshairMinScale = FMath::Max(0.01f, CurrentWeaponConfig.CrosshairMinScale);
	CrosshairMaxScale = FMath::Max(CrosshairMinScale, CurrentWeaponConfig.CrosshairMaxScale);
	CrosshairSpreadScaleMultiplier = FMath::Max(0.0f, CurrentWeaponConfig.CrosshairSpreadScaleMultiplier);

	SpreadIncreasePerShot = FMath::Max(0.0f, CurrentWeaponConfig.SpreadIncreasePerShot);
	MaxSpreadBloomDegrees = FMath::Max(0.0f, CurrentWeaponConfig.MaxSpreadBloomDegrees);
	SpreadRecoverySpeed = FMath::Max(0.0f, CurrentWeaponConfig.SpreadRecoverySpeed);

	RecoilPitch = FMath::Max(0.0f, CurrentWeaponConfig.CameraRecoilPitch);
	RecoilYawMin = CurrentWeaponConfig.CameraRecoilYawMin;
	RecoilYawMax = CurrentWeaponConfig.CameraRecoilYawMax;

	RecoilRecoveryPercent = FMath::Clamp(CurrentWeaponConfig.RecoilRecoveryPercent, 0.0f, 1.0f);
	RecoilRecoveryDelay = FMath::Max(0.0f, CurrentWeaponConfig.RecoilRecoveryDelay);
	RecoilRecoverySpeed = FMath::Max(0.0f, CurrentWeaponConfig.RecoilRecoverySpeed);

	WeaponVisualKickBack = CurrentWeaponConfig.VisualKickBack;
	WeaponVisualKickUp = CurrentWeaponConfig.VisualKickUp;
	WeaponVisualPitchKick = CurrentWeaponConfig.VisualPitchKick;
	WeaponVisualYawKick = FMath::Max(0.0f, CurrentWeaponConfig.VisualYawKick);

	CurrentFireSoundVolume = FMath::Max(0.0f, CurrentWeaponConfig.FireSoundVolume);
	CurrentFireSoundPitch = FMath::Max(0.01f, CurrentWeaponConfig.FireSoundPitch);
	CurrentMuzzleFlashIntensity = FMath::Max(0.0f, CurrentWeaponConfig.MuzzleFlashIntensity);
	CurrentMuzzleFlashRadius = FMath::Max(1.0f, CurrentWeaponConfig.MuzzleFlashRadius);
	MuzzleFlashDuration = FMath::Max(0.001f, CurrentWeaponConfig.MuzzleFlashTime);

	FireCameraShakeDuration = FMath::Max(0.0f, CurrentWeaponConfig.FireCameraShakeDuration);
	FireCameraShakeAmount = FMath::Max(0.0f, CurrentWeaponConfig.FireCameraShakeAmount);
	FireCameraShakeFrequency = FMath::Max(0.0f, CurrentWeaponConfig.FireCameraShakeFrequency);

	if (MuzzleFlashLight)
	{
		MuzzleFlashLight->SetIntensity(CurrentMuzzleFlashIntensity);
		MuzzleFlashLight->SetAttenuationRadius(CurrentMuzzleFlashRadius);
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Weapon config applied: %s | Mode: %s | Damage: %.1f-%.1f | FireRate: %.1f | Mag: %d | Reserve: %d | Speeds W/S/A/R/C: %.0f/%.0f/%.0f/%.0f/%.0f | SprintOut: %.2f | Switch: %.2f | Reload: %.2f/%.2f | RecoilPitch: %.2f | RecoilRecovery: %.2f | MoveSpread: %.2f | BloomMax: %.2f | SoundPitch: %.2f | StaminaDrain: %.2f"),
		*CurrentWeaponConfig.WeaponName,
		bCurrentWeaponAutomaticFire ? TEXT("AUTO") : TEXT("SEMI"),
		WeaponDamage,
		MinimumWeaponDamage,
		FireRate,
		MaxAmmoInMagazine,
		ReserveAmmo,
		WalkSpeed,
		SprintSpeed,
		AimWalkSpeed,
		ReloadWalkSpeed,
		CrouchWalkSpeed,
		SprintOutFireDelay,
		WeaponSwitchDuration,
		TacticalReloadDuration,
		EmptyReloadDuration,
		RecoilPitch,
		RecoilRecoveryPercent,
		MoveSpreadPenaltyDegrees,
		MaxSpreadBloomDegrees,
		CurrentFireSoundPitch,
		SprintStaminaDrainMultiplier
	);
}

void APGCharacter::StartReload()
{
	if (const APGMultiplayerGameState* PGGameState = GetWorld() ? GetWorld()->GetGameState<APGMultiplayerGameState>() : nullptr)
	{
		const EPGMultiplayerMatchPhase CurrentPhase = PGGameState->GetMatchPhase();

		if (CurrentPhase != EPGMultiplayerMatchPhase::InProgress)
		{
			// PG TDM reload phase gate
			UE_LOG(
				LogTemp,
				Verbose,
				TEXT("TDM reload blocked because match phase is not live | Phase: %d"),
				static_cast<int32>(CurrentPhase)
			);

			return;
		}
	}

	if (bIsDead)
	{
		return;
	}

	if (bIsReloading || bIsSwitchingWeapon)
	{
		return;
	}

	if (CurrentAmmoInMagazine >= MaxAmmoInMagazine)
	{
		UE_LOG(LogTemp, Warning, TEXT("Magazine already full"));
		return;
	}

	if (ReserveAmmo <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("No reserve ammo"));
		return;
	}

	bIsEmptyReload = CurrentAmmoInMagazine <= 0;
	ReloadDuration = bIsEmptyReload ? EmptyReloadDuration : TacticalReloadDuration;

	bIsAiming = false;
	StopSlide();
	bIsSprinting = false;
	bIsReloading = true;
	bIsFiring = false;
	TargetLeanDirection = 0.0f;

	UpdateCrosshairVisibility();

	if (GetWorld())
	{
		ReloadStartTime = GetWorld()->GetTimeSeconds();
	}

	ApplyCurrentMovementSpeed();
	UpdateTargetFOV();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("%s reload... Duration: %.2f"),
		bIsEmptyReload ? TEXT("Empty") : TEXT("Tactical"),
		ReloadDuration
	);

	SetReloadHUDVisible(true);
	PlayReloadSound();

	GetWorldTimerManager().SetTimer(
		ReloadTimerHandle,
		this,
		&APGCharacter::FinishReload,
		ReloadDuration,
		false
	);
}


void APGCharacter::FinishReload()
{
	const int32 AmmoNeeded = MaxAmmoInMagazine - CurrentAmmoInMagazine;
	const int32 AmmoToLoad = FMath::Min(AmmoNeeded, ReserveAmmo);

	CurrentAmmoInMagazine += AmmoToLoad;
	ReserveAmmo -= AmmoToLoad;

	bIsReloading = false;
	bIsEmptyReload = false;

	UE_LOG(LogTemp, Warning, TEXT("Reload complete. Ammo: %d / %d"), CurrentAmmoInMagazine, ReserveAmmo);

	SaveCurrentWeaponAmmo();

	ApplyCurrentMovementSpeed();

	SetReloadHUDVisible(false);
	UpdateAmmoHUD();
	UpdateCrosshairVisibility();
}

void APGCharacter::ApplyRecoil()
{
	if (IsADSCombatActive())
	{
		PendingRecoilRecoveryPitch = 0.0f;
		PendingRecoilRecoveryYaw = 0.0f;
		LastRecoilTime = -999.0f;
		return;
	}

	const float AppliedPitchRecoil = RecoilPitch;
	const float AppliedYawRecoil = FMath::FRandRange(RecoilYawMin, RecoilYawMax);

	AddControllerPitchInput(-AppliedPitchRecoil);
	AddControllerYawInput(AppliedYawRecoil);

	PendingRecoilRecoveryPitch += AppliedPitchRecoil * RecoilRecoveryPercent;
	PendingRecoilRecoveryYaw += -AppliedYawRecoil * RecoilRecoveryPercent;

	if (GetWorld())
	{
		LastRecoilTime = GetWorld()->GetTimeSeconds();
	}
}




void APGCharacter::ApplyWeaponVisualRecoil()
{
	if (IsADSCombatActive())
	{
		if (WeaponMesh && !bIsReloading && !bIsSwitchingWeapon)
		{
			WeaponMesh->SetRelativeLocation(WeaponAimLocation);
			WeaponMesh->SetRelativeRotation(WeaponAimRotation);
		}
		return;
	}

	if (!WeaponMesh || bIsReloading || bIsSwitchingWeapon)
	{
		return;
	}

	const bool bUseSprintPose = bIsSprinting;

	FVector BaseLocation = WeaponRestLocation;
	FRotator BaseRotation = WeaponRestRotation;

	if (bUseSprintPose)
	{
		BaseLocation = WeaponSprintLocation;
		BaseRotation = WeaponSprintRotation;
	}

	const FVector RecoilLocation = BaseLocation + FVector(
		WeaponVisualKickBack,
		0.0f,
		WeaponVisualKickUp
	);

	const float RandomYaw = FMath::FRandRange(
		-WeaponVisualYawKick,
		WeaponVisualYawKick
	);

	const FRotator RecoilRotation = BaseRotation + FRotator(
		WeaponVisualPitchKick,
		RandomYaw,
		0.0f
	);

	WeaponMesh->SetRelativeLocation(RecoilLocation);
	WeaponMesh->SetRelativeRotation(RecoilRotation);
}




void APGCharacter::PlayReloadSound()
{
	if (!ReloadSound || !FirstPersonCamera)
	{
		return;
	}

	UGameplayStatics::PlaySoundAtLocation(
		this,
		ReloadSound,
		FirstPersonCamera->GetComponentLocation(),
		0.8f,
		1.0f
	);
}

void APGCharacter::PlayEmptyClickSound()
{
	if (!GetWorld() || !EmptyClickSound || !FirstPersonCamera)
	{
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();

	if (CurrentTime - LastEmptyClickTime < EmptyClickCooldown)
	{
		return;
	}

	LastEmptyClickTime = CurrentTime;

	UGameplayStatics::PlaySoundAtLocation(
		this,
		EmptyClickSound,
		FirstPersonCamera->GetComponentLocation(),
		0.7f,
		1.0f
	);
}

void APGCharacter::InitializeAmmoHUD()
{
	if (!AmmoHUDWidgetClass)
	{
		AmmoHUDWidgetClass = LoadClass<UUserWidget>(
			nullptr,
			TEXT("/Game/UI/WBP_AmmoHUD.WBP_AmmoHUD_C")
		);
	}

	if (AmmoHUDWidgetClass)
	{
		AmmoHUDWidget = CreateWidget<UUserWidget>(GetWorld(), AmmoHUDWidgetClass);

		if (AmmoHUDWidget)
		{
			AmmoHUDWidget->AddToViewport(5);

			AmmoText = Cast<UTextBlock>(AmmoHUDWidget->GetWidgetFromName(TEXT("AmmoText")));
			ReloadText = Cast<UTextBlock>(AmmoHUDWidget->GetWidgetFromName(TEXT("ReloadText")));

			if (!AmmoText)
			{
				UE_LOG(LogTemp, Error, TEXT("AmmoText not found in WBP_AmmoHUD"));
			}

			if (!ReloadText)
			{
				UE_LOG(LogTemp, Error, TEXT("ReloadText not found in WBP_AmmoHUD"));
			}

			SetReloadHUDVisible(false);
			UpdateAmmoHUD();

			UE_LOG(LogTemp, Warning, TEXT("Ammo HUD loaded and added to viewport"));
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Failed to create AmmoHUDWidget"));
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to load WBP_AmmoHUD at /Game/UI/WBP_AmmoHUD.WBP_AmmoHUD_C"));
	}
}
void APGCharacter::UpdateAmmoHUD()
{
	// Package52D Clean HUD:
	// Do not update old UMG ammo widgets. They caused duplicated/frozen overlays such as "30 / 90".
	// APGTDMPlayerHUD now reads CurrentAmmoInMagazine / ReserveAmmo directly every frame.
	if (AmmoText)
	{
		AmmoText->SetText(FText::GetEmpty());
		AmmoText->SetVisibility(ESlateVisibility::Collapsed);
	}

	UWidgetLayoutLibrary::RemoveAllWidgets(this);
}











void APGCharacter::SetReloadHUDVisible(bool bVisible)
{
	if (ReloadText)
	{
		if (bVisible)
		{
			const FString ReloadString = bIsEmptyReload
				? FString(TEXT("Empty Reloading..."))
				: FString(TEXT("Reloading..."));

			ReloadText->SetText(FText::FromString(ReloadString));
		}

		ReloadText->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	}
}

void APGCharacter::SetCrosshairVisible(bool bVisible)
{
	if (CrosshairWidget)
	{
		CrosshairWidget->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	}
}

void APGCharacter::UpdateCrosshairVisibility()
{
	if (bIsAiming)
	{
		// PG COD visibility update hides WBP_Crosshair during ADS
		if (UClass* PGCrosshairWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_Crosshair.WBP_Crosshair_C")))
		{
			TArray<UUserWidget*> PGCrosshairWidgets;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetWorld(), PGCrosshairWidgets, PGCrosshairWidgetClass, false);

			for (UUserWidget* PGCrosshairWidget : PGCrosshairWidgets)
			{
				if (PGCrosshairWidget)
				{
					PGCrosshairWidget->SetVisibility(ESlateVisibility::Hidden);
				}
			}
		}

		return;
	}
	if (bIsAiming)
	{
		// PG COD hide crosshair in visibility update definitive
	if (CrosshairWidget)
	{
		CrosshairWidget->SetVisibility(ESlateVisibility::Hidden);
	}
		return;
	}
	if (bIsAiming)
	{
		// PG COD hide all crosshair layers during ADS
	if (CrosshairWidget)
	{
		CrosshairWidget->SetVisibility(ESlateVisibility::Hidden);
	}
		return;
	}
	if (CrosshairWidget && bIsAiming)
	{
		// PG ADS hard crosshair gate
		CrosshairWidget->SetVisibility(ESlateVisibility::Hidden);
		return;
	}
	const bool bShouldShowCrosshair =
		!bIsAiming &&
		!bIsSprinting &&
		!bIsSliding &&
		!bIsReloading &&
		!bIsSwitchingWeapon;

	SetCrosshairVisible(bShouldShowCrosshair);
}

void APGCharacter::ShowHitMarker(bool bHeadshot, bool bKilled)
{
	// Package59B: reliable visual combat scoring.
	// ShowHitMarker is the most reliable signal right now because it is called from the confirmed hit path.
	const int32 PG59BScoreGain = bKilled ? (bHeadshot ? 150 : 100) : (bHeadshot ? 25 : 10);
	PGHUDCombatScore += PG59BScoreGain;

	if (bKilled)
	{
		PGHUDCombatKills++;
		PGHUDCombatStreak++;
	}
	else if (PGHUDCombatStreak < 0)
	{
		PGHUDCombatStreak = 0;
	}

	if (APlayerState* PS = GetPlayerState())
	{
		PS->SetScore(static_cast<float>(PGHUDCombatScore));
	}

	UE_LOG(LogTemp, Warning, TEXT("Package59B visual score event | Gain=%d Total=%d Kills=%d Headshot=%s Kill=%s"), PG59BScoreGain, PGHUDCombatScore, PGHUDCombatKills, bHeadshot ? TEXT("true") : TEXT("false"), bKilled ? TEXT("true") : TEXT("false"));

	// Package59: feed the Canvas HUD hitmarker. This does not depend on old UMG widgets.
	PGHUDHitMarkerStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	PGHUDHitMarkerDuration = bKilled ? 0.42f : 0.26f;
	bPGHUDHitMarkerHeadshot = bHeadshot;
	bPGHUDHitMarkerKill = bKilled;
	UE_LOG(LogTemp, Verbose, TEXT("Package59 hitmarker armed | Headshot=%s Kill=%s"), bHeadshot ? TEXT("true") : TEXT("false"), bKilled ? TEXT("true") : TEXT("false"));

	if (!HitMarkerWidget || !GetWorld())
	{
		return;
	}

	HitMarkerWidget->SetVisibility(ESlateVisibility::Visible);

	const float TargetScale = bKilled
		? KillHitMarkerScale
		: (bHeadshot ? HeadshotHitMarkerScale : NormalHitMarkerScale);

	HitMarkerWidget->SetRenderScale(FVector2D(TargetScale, TargetScale));

	if (HitMarkerSound && FirstPersonCamera)
	{
		const float SoundPitch = bKilled
			? 1.38f
			: (bHeadshot ? 1.22f : 1.0f);

		const float SoundVolume = bKilled
			? 1.25f
			: (bHeadshot ? 1.15f : 1.0f);

		UGameplayStatics::PlaySoundAtLocation(
			this,
			HitMarkerSound,
			FirstPersonCamera->GetComponentLocation(),
			SoundVolume,
			SoundPitch
		);
	}

	GetWorldTimerManager().ClearTimer(HitMarkerTimerHandle);

	const float DisplayTime = bKilled
		? KillHitMarkerDisplayTime
		: (bHeadshot ? HeadshotHitMarkerDisplayTime : HitMarkerDisplayTime);

	GetWorldTimerManager().SetTimer(
		HitMarkerTimerHandle,
		this,
		&APGCharacter::HideHitMarker,
		DisplayTime,
		false
	);
}

void APGCharacter::HideHitMarker()
{
	if (HitMarkerWidget)
	{
		HitMarkerWidget->SetRenderScale(FVector2D(NormalHitMarkerScale, NormalHitMarkerScale));
		HitMarkerWidget->SetVisibility(ESlateVisibility::Hidden);
	}
}

void APGCharacter::SpawnBulletHole(const FHitResult& HitResult)
{
	if (!BulletHoleDecal || !GetWorld())
	{
		return;
	}

	const FVector DecalLocation = HitResult.ImpactPoint + HitResult.ImpactNormal * 1.0f;
	const FRotator DecalRotation = HitResult.ImpactNormal.Rotation();

	UDecalComponent* BulletHole = UGameplayStatics::SpawnDecalAtLocation(
		GetWorld(),
		BulletHoleDecal,
		BulletHoleSize,
		DecalLocation,
		DecalRotation,
		BulletHoleLifeSpan
	);

	if (BulletHole)
	{
		// GrayWar: comentario corrompido/duplicado compactado pelo patch ADS no-spray.
		BulletHole->SetFadeScreenSize(0.0001f);
	}
}

void APGCharacter::ShowMuzzleFlash()
{
	if (!MuzzleFlashLight || !GetWorld())
	{
		return;
	}

	MuzzleFlashLight->SetVisibility(true);

	GetWorldTimerManager().ClearTimer(MuzzleFlashTimerHandle);

	GetWorldTimerManager().SetTimer(
		MuzzleFlashTimerHandle,
		this,
		&APGCharacter::HideMuzzleFlash,
		MuzzleFlashDuration,
		false
	);
}

void APGCharacter::HideMuzzleFlash()
{
	if (MuzzleFlashLight)
	{
		MuzzleFlashLight->SetVisibility(false);
	}
}

void APGCharacter::StartFireCameraShake()
{
	if (IsADSCombatActive())
	{
		CurrentFireCameraShakeTime = 0.0f;
		ActiveFireCameraShakeDuration = 0.0f;
		return;
	}

	if (FireCameraShakeDuration <= 0.0f || FireCameraShakeAmount <= 0.0f)
	{
		return;
	}

	ActiveFireCameraShakeDuration = FireCameraShakeDuration;
	CurrentFireCameraShakeTime = FireCameraShakeDuration;
}




void APGCharacter::UpdateRecoilRecovery(float DeltaTime)
{
	if (IsADSCombatActive())
	{
		PendingRecoilRecoveryPitch = 0.0f;
		PendingRecoilRecoveryYaw = 0.0f;
		LastRecoilTime = -999.0f;

		if (Controller && bADSFireLockActive)
		{
			Controller->SetControlRotation(ADSFireLockRotation);
		}

		return;
	}

	if (!GetWorld())
	{
		return;
	}

	if (bIsReloading || bIsSwitchingWeapon)
	{
		PendingRecoilRecoveryPitch = 0.0f;
		PendingRecoilRecoveryYaw = 0.0f;
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();

	if (CurrentTime - LastRecoilTime < RecoilRecoveryDelay)
	{
		return;
	}

	if (FMath::IsNearlyZero(PendingRecoilRecoveryPitch, 0.001f) &&
		FMath::IsNearlyZero(PendingRecoilRecoveryYaw, 0.001f))
	{
		PendingRecoilRecoveryPitch = 0.0f;
		PendingRecoilRecoveryYaw = 0.0f;
		return;
	}

	const float MaxRecoveryThisFrame = RecoilRecoverySpeed * DeltaTime;

	const float PitchRecovery = FMath::Clamp(
		PendingRecoilRecoveryPitch,
		-MaxRecoveryThisFrame,
		MaxRecoveryThisFrame
	);

	const float YawRecovery = FMath::Clamp(
		PendingRecoilRecoveryYaw,
		-MaxRecoveryThisFrame,
		MaxRecoveryThisFrame
	);

	if (!FMath::IsNearlyZero(PitchRecovery, 0.0001f))
	{
		AddControllerPitchInput(PitchRecovery);
		PendingRecoilRecoveryPitch -= PitchRecovery;
	}

	if (!FMath::IsNearlyZero(YawRecovery, 0.0001f))
	{
		AddControllerYawInput(YawRecovery);
		PendingRecoilRecoveryYaw -= YawRecovery;
	}
}




void APGCharacter::UpdateLean(float DeltaTime)
{
	CurrentLeanDirection = FMath::FInterpTo(
		CurrentLeanDirection,
		TargetLeanDirection,
		DeltaTime,
		LeanInterpSpeed
	);

	if (FirstPersonCamera)
	{
		const float TargetRoll = CurrentLeanDirection * LeanCameraRollDegrees;
		FirstPersonCamera->SetRelativeRotation(FRotator(0.0f, 0.0f, TargetRoll));
	}
}

FVector APGCharacter::GetLeanCameraOffset() const
{
	return FVector(
		0.0f,
		CurrentLeanDirection * LeanCameraSideOffset,
		0.0f
	);
}

void APGCharacter::UpdateFireCameraShake(float DeltaTime)
{
	if (IsADSCombatActive())
	{
		CurrentFireCameraShakeTime = 0.0f;
		ActiveFireCameraShakeDuration = 0.0f;

		if (FirstPersonCamera)
		{
			FirstPersonCamera->SetRelativeLocation(CameraRestLocation + GetLeanCameraOffset());
		}

		return;
	}

	if (!FirstPersonCamera)
	{
		return;
	}

	if (CurrentFireCameraShakeTime <= 0.0f || ActiveFireCameraShakeDuration <= 0.0f)
	{
		const FVector CurrentCameraLocation = FirstPersonCamera->GetRelativeLocation();

		const FVector NewCameraLocation = FMath::VInterpTo(
			CurrentCameraLocation,
			CameraRestLocation + GetLeanCameraOffset(),
			DeltaTime,
			18.0f
		);

		FirstPersonCamera->SetRelativeLocation(NewCameraLocation);
		return;
	}

	CurrentFireCameraShakeTime = FMath::Max(0.0f, CurrentFireCameraShakeTime - DeltaTime);

	const float ShakeElapsed = ActiveFireCameraShakeDuration - CurrentFireCameraShakeTime;
	const float ShakeFade = FMath::Clamp(
		CurrentFireCameraShakeTime / ActiveFireCameraShakeDuration,
		0.0f,
		1.0f
	);

	const float ShakePhase = ShakeElapsed * FireCameraShakeFrequency * 6.28318530718f;

	const float ShakeRight = FMath::Sin(ShakePhase) * FireCameraShakeAmount * ShakeFade;
	const float ShakeUp = FMath::Sin(ShakePhase * 1.37f) * FireCameraShakeAmount * 0.65f * ShakeFade;

	const FVector ShakeLocationOffset(
		0.0f,
		ShakeRight,
		ShakeUp
	);

	FirstPersonCamera->SetRelativeLocation(CameraRestLocation + GetLeanCameraOffset() + ShakeLocationOffset);
}

void APGCharacter::PGResetAmmoForNewLife()
{
	// Package53E Client Respawn Ammo Sync:
	// Called once after a death/respawn cycle. Server also syncs the owning client.
	const int32 NewMagazineAmmo = FMath::Max(1, FMath::RoundToInt(static_cast<float>(CurrentWeaponConfig.MagazineSize)));
	const int32 NewReserveAmmo = FMath::Max(0, FMath::RoundToInt(static_cast<float>(CurrentWeaponConfig.InitialReserveAmmo)));

	CurrentAmmoInMagazine = NewMagazineAmmo;
	ReserveAmmo = NewReserveAmmo;
	UpdateAmmoHUD();

	if (HasAuthority() && IsPlayerControlled())
	{
		ClientPGApplyAmmoResetForNewLife(NewMagazineAmmo, NewReserveAmmo);
	}
}


void APGCharacter::ClientPGApplyAmmoResetForNewLife_Implementation(int32 NewMagazineAmmo, int32 NewReserveAmmo)
{
	// Package53E: owning client receives the server-approved respawn ammo.
	CurrentAmmoInMagazine = FMath::Max(1, NewMagazineAmmo);
	ReserveAmmo = FMath::Max(0, NewReserveAmmo);
	UpdateAmmoHUD();
}

namespace
{
	FString PG54CleanAssetName(const UObject* Asset)
	{
		if (!Asset)
		{
			return TEXT("Weapon");
		}

		FString Name = Asset->GetName();
		Name.RemoveFromStart(TEXT("DA_"));
		Name.RemoveFromStart(TEXT("BP_"));
		Name = Name.Replace(TEXT("_"), TEXT(" "));
		return Name;
	}

	UObject* PG54GetObjectAssetProperty(const UObject* Owner, std::initializer_list<const TCHAR*> PropertyNames)
	{
		if (!Owner)
		{
			return nullptr;
		}

		for (const TCHAR* Name : PropertyNames)
		{
			if (!Name)
			{
				continue;
			}

			FProperty* Property = FindFProperty<FProperty>(Owner->GetClass(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FObjectPropertyBase* ObjectProperty = CastField<FObjectPropertyBase>(Property))
			{
				return ObjectProperty->GetObjectPropertyValue_InContainer(Owner);
			}

			if (FSoftObjectProperty* SoftObjectProperty = CastField<FSoftObjectProperty>(Property))
			{
				const FSoftObjectPtr SoftObject = SoftObjectProperty->GetPropertyValue_InContainer(Owner);
				return SoftObject.LoadSynchronous();
			}
		}

		return nullptr;
	}

	FString PG54ReadStringFromObject(const UObject* Object, std::initializer_list<const TCHAR*> PropertyNames, const FString& DefaultValue)
	{
		if (!Object)
		{
			return DefaultValue;
		}

		for (const TCHAR* Name : PropertyNames)
		{
			FProperty* Property = FindFProperty<FProperty>(Object->GetClass(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FStrProperty* StringProperty = CastField<FStrProperty>(Property))
			{
				const FString Value = StringProperty->GetPropertyValue_InContainer(Object);
				if (!Value.IsEmpty())
				{
					return Value;
				}
			}
			else if (FNameProperty* NameProperty = CastField<FNameProperty>(Property))
			{
				const FString Value = NameProperty->GetPropertyValue_InContainer(Object).ToString();
				if (!Value.IsEmpty() && Value != TEXT("None"))
				{
					return Value;
				}
			}
			else if (FTextProperty* TextProperty = CastField<FTextProperty>(Property))
			{
				const FString Value = TextProperty->GetPropertyValue_InContainer(Object).ToString();
				if (!Value.IsEmpty())
				{
					return Value;
				}
			}
		}

		return DefaultValue;
	}

	float PG54ReadFloatFromObject(const UObject* Object, std::initializer_list<const TCHAR*> PropertyNames, float DefaultValue, bool& bFound)
	{
		bFound = false;

		if (!Object)
		{
			return DefaultValue;
		}

		for (const TCHAR* Name : PropertyNames)
		{
			FProperty* Property = FindFProperty<FProperty>(Object->GetClass(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
			{
				bFound = true;
				return FloatProperty->GetPropertyValue_InContainer(Object);
			}
			if (FDoubleProperty* DoubleProperty = CastField<FDoubleProperty>(Property))
			{
				bFound = true;
				return static_cast<float>(DoubleProperty->GetPropertyValue_InContainer(Object));
			}
			if (FIntProperty* IntProperty = CastField<FIntProperty>(Property))
			{
				bFound = true;
				return static_cast<float>(IntProperty->GetPropertyValue_InContainer(Object));
			}
			if (FUInt32Property* UIntProperty = CastField<FUInt32Property>(Property))
			{
				bFound = true;
				return static_cast<float>(UIntProperty->GetPropertyValue_InContainer(Object));
			}
		}

		return DefaultValue;
	}

	int32 PG54ReadIntFromObject(const UObject* Object, std::initializer_list<const TCHAR*> PropertyNames, int32 DefaultValue, bool& bFound)
	{
		bool bFloatFound = false;
		const float Value = PG54ReadFloatFromObject(Object, PropertyNames, static_cast<float>(DefaultValue), bFloatFound);
		bFound = bFloatFound;
		return FMath::RoundToInt(Value);
	}

	bool PG54ReadBoolFromObject(const UObject* Object, std::initializer_list<const TCHAR*> PropertyNames, bool DefaultValue, bool& bFound)
	{
		bFound = false;

		if (!Object)
		{
			return DefaultValue;
		}

		for (const TCHAR* Name : PropertyNames)
		{
			FProperty* Property = FindFProperty<FProperty>(Object->GetClass(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FBoolProperty* BoolProperty = CastField<FBoolProperty>(Property))
			{
				bFound = true;
				return BoolProperty->GetPropertyValue_InContainer(Object);
			}
		}

		return DefaultValue;
	}

	bool PG54SetConfigString(FPGWeaponConfig& Config, std::initializer_list<const TCHAR*> PropertyNames, const FString& Value)
	{
		for (const TCHAR* Name : PropertyNames)
		{
			FProperty* Property = FindFProperty<FProperty>(FPGWeaponConfig::StaticStruct(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FStrProperty* StringProperty = CastField<FStrProperty>(Property))
			{
				StringProperty->SetPropertyValue_InContainer(&Config, Value);
				return true;
			}
			if (FNameProperty* NameProperty = CastField<FNameProperty>(Property))
			{
				NameProperty->SetPropertyValue_InContainer(&Config, FName(*Value));
				return true;
			}
			if (FTextProperty* TextProperty = CastField<FTextProperty>(Property))
			{
				TextProperty->SetPropertyValue_InContainer(&Config, FText::FromString(Value));
				return true;
			}
		}

		return false;
	}

	bool PG54SetConfigFloat(FPGWeaponConfig& Config, std::initializer_list<const TCHAR*> PropertyNames, float Value)
	{
		for (const TCHAR* Name : PropertyNames)
		{
			FProperty* Property = FindFProperty<FProperty>(FPGWeaponConfig::StaticStruct(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
			{
				FloatProperty->SetPropertyValue_InContainer(&Config, Value);
				return true;
			}
			if (FDoubleProperty* DoubleProperty = CastField<FDoubleProperty>(Property))
			{
				DoubleProperty->SetPropertyValue_InContainer(&Config, static_cast<double>(Value));
				return true;
			}
			if (FIntProperty* IntProperty = CastField<FIntProperty>(Property))
			{
				IntProperty->SetPropertyValue_InContainer(&Config, FMath::RoundToInt(Value));
				return true;
			}
		}

		return false;
	}

	bool PG54SetConfigBool(FPGWeaponConfig& Config, std::initializer_list<const TCHAR*> PropertyNames, bool Value)
	{
		for (const TCHAR* Name : PropertyNames)
		{
			FProperty* Property = FindFProperty<FProperty>(FPGWeaponConfig::StaticStruct(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FBoolProperty* BoolProperty = CastField<FBoolProperty>(Property))
			{
				BoolProperty->SetPropertyValue_InContainer(&Config, Value);
				return true;
			}
		}

		return false;
	}

	int32 PG54ReadIntFromConfig(const FPGWeaponConfig& Config, std::initializer_list<const TCHAR*> PropertyNames, int32 DefaultValue)
	{
		for (const TCHAR* Name : PropertyNames)
		{
			FProperty* Property = FindFProperty<FProperty>(FPGWeaponConfig::StaticStruct(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FIntProperty* IntProperty = CastField<FIntProperty>(Property))
			{
				return IntProperty->GetPropertyValue_InContainer(&Config);
			}
			if (FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
			{
				return FMath::RoundToInt(FloatProperty->GetPropertyValue_InContainer(&Config));
			}
			if (FDoubleProperty* DoubleProperty = CastField<FDoubleProperty>(Property))
			{
				return FMath::RoundToInt(static_cast<float>(DoubleProperty->GetPropertyValue_InContainer(&Config)));
			}
		}

		return DefaultValue;
	}

	void PG54ApplyWeaponDataAssetToConfig(const UObject* WeaponAsset, FPGWeaponConfig& Config, int32 SlotIndex)
	{
		if (!WeaponAsset)
		{
			return;
		}

		const FString FallbackName = PG54CleanAssetName(WeaponAsset);
		const FString WeaponName = PG54ReadStringFromObject(
			WeaponAsset,
			{ TEXT("WeaponName"), TEXT("DisplayName"), TEXT("Name"), TEXT("WeaponId"), TEXT("ItemName"), TEXT("Id") },
			FallbackName
		);
		PG54SetConfigString(Config, { TEXT("WeaponName"), TEXT("DisplayName"), TEXT("Name") }, WeaponName);

		bool bFound = false;

		const float CloseDamage = PG54ReadFloatFromObject(WeaponAsset, { TEXT("CloseDamage"), TEXT("DamageClose"), TEXT("MaxDamage"), TEXT("Damage"), TEXT("BaseDamage"), TEXT("NearDamage") }, 0.0f, bFound);
		if (bFound)
		{
			PG54SetConfigFloat(Config, { TEXT("CloseDamage"), TEXT("DamageClose"), TEXT("MaxDamage"), TEXT("Damage"), TEXT("BaseDamage"), TEXT("NearDamage") }, CloseDamage);
		}

		const float FarDamage = PG54ReadFloatFromObject(WeaponAsset, { TEXT("FarDamage"), TEXT("DamageFar"), TEXT("MinDamage"), TEXT("MinimumDamage"), TEXT("LongDamage") }, 0.0f, bFound);
		if (bFound)
		{
			PG54SetConfigFloat(Config, { TEXT("FarDamage"), TEXT("DamageFar"), TEXT("MinDamage"), TEXT("MinimumDamage"), TEXT("LongDamage") }, FarDamage);
		}

		float FireRate = PG54ReadFloatFromObject(WeaponAsset, { TEXT("FireRate"), TEXT("RoundsPerSecond"), TEXT("FireRateRPS"), TEXT("ShotsPerSecond") }, 0.0f, bFound);
		if (!bFound)
		{
			FireRate = PG54ReadFloatFromObject(WeaponAsset, { TEXT("FireRateRPM"), TEXT("RoundsPerMinute"), TEXT("RPM") }, 0.0f, bFound);
			if (bFound)
			{
				FireRate = FireRate / 60.0f;
			}
		}
		if (bFound)
		{
			PG54SetConfigFloat(Config, { TEXT("FireRate"), TEXT("RoundsPerSecond"), TEXT("FireRateRPS"), TEXT("ShotsPerSecond") }, FireRate);
		}

		const int32 MagazineSize = PG54ReadIntFromObject(WeaponAsset, { TEXT("MagazineSize"), TEXT("MagSize"), TEXT("MagCapacity"), TEXT("MaxAmmoInMagazine"), TEXT("AmmoPerMagazine"), TEXT("ClipSize"), TEXT("MagazineAmmo") }, 0, bFound);
		if (bFound)
		{
			PG54SetConfigFloat(Config, { TEXT("MagazineSize"), TEXT("MagSize"), TEXT("MagCapacity"), TEXT("MaxAmmoInMagazine"), TEXT("AmmoPerMagazine"), TEXT("ClipSize"), TEXT("MagazineAmmo") }, static_cast<float>(MagazineSize));
		}

		const int32 ReserveAmmo = PG54ReadIntFromObject(WeaponAsset, { TEXT("InitialReserveAmmo"), TEXT("StartingReserveAmmo"), TEXT("ReserveAmmo"), TEXT("MaxReserveAmmo"), TEXT("AmmoReserve"), TEXT("StartingAmmo"), TEXT("ReserveSize") }, 0, bFound);
		if (bFound)
		{
			PG54SetConfigFloat(Config, { TEXT("InitialReserveAmmo"), TEXT("StartingReserveAmmo"), TEXT("ReserveAmmo"), TEXT("MaxReserveAmmo"), TEXT("AmmoReserve"), TEXT("StartingAmmo"), TEXT("ReserveSize") }, static_cast<float>(ReserveAmmo));
		}

		const float ReloadTime = PG54ReadFloatFromObject(WeaponAsset, { TEXT("ReloadTime"), TEXT("FullReloadTime"), TEXT("ReloadDuration") }, 0.0f, bFound);
		if (bFound)
		{
			PG54SetConfigFloat(Config, { TEXT("ReloadTime"), TEXT("FullReloadTime"), TEXT("ReloadDuration") }, ReloadTime);
		}

		const float TacticalReloadTime = PG54ReadFloatFromObject(WeaponAsset, { TEXT("TacticalReloadTime"), TEXT("ReloadAddTime"), TEXT("PartialReloadTime"), TEXT("TacReloadTime") }, 0.0f, bFound);
		if (bFound)
		{
			PG54SetConfigFloat(Config, { TEXT("TacticalReloadTime"), TEXT("ReloadAddTime"), TEXT("PartialReloadTime"), TEXT("TacReloadTime") }, TacticalReloadTime);
		}

		const float ADSTime = PG54ReadFloatFromObject(WeaponAsset, { TEXT("ADSTime"), TEXT("AimDownSightsTime"), TEXT("ADSInTime"), TEXT("ADSDuration") }, 0.0f, bFound);
		if (bFound)
		{
			PG54SetConfigFloat(Config, { TEXT("ADSTime"), TEXT("AimDownSightsTime"), TEXT("ADSInTime"), TEXT("ADSDuration") }, ADSTime);
		}

		const float RecoilPitch = PG54ReadFloatFromObject(WeaponAsset, { TEXT("RecoilPitch"), TEXT("VerticalRecoil"), TEXT("KickPitch") }, 0.0f, bFound);
		if (bFound)
		{
			PG54SetConfigFloat(Config, { TEXT("RecoilPitch"), TEXT("VerticalRecoil"), TEXT("KickPitch") }, RecoilPitch);
		}

		const float RecoilRecovery = PG54ReadFloatFromObject(WeaponAsset, { TEXT("RecoilRecovery"), TEXT("RecoilRecoverySpeed"), TEXT("RecoveryRate") }, 0.0f, bFound);
		if (bFound)
		{
			PG54SetConfigFloat(Config, { TEXT("RecoilRecovery"), TEXT("RecoilRecoverySpeed"), TEXT("RecoveryRate") }, RecoilRecovery);
		}

		const bool bAutomatic = PG54ReadBoolFromObject(WeaponAsset, { TEXT("bAutomatic"), TEXT("bIsAutomatic"), TEXT("bAutomaticFire"), TEXT("bFullAuto"), TEXT("bCanAutoFire") }, false, bFound);
		if (bFound)
		{
			PG54SetConfigBool(Config, { TEXT("bAutomatic"), TEXT("bIsAutomatic"), TEXT("bAutomaticFire"), TEXT("bFullAuto"), TEXT("bCanAutoFire") }, bAutomatic);
		}

		UE_LOG(LogTemp, Warning, TEXT("Package54 weapon data applied: Slot %d | Asset %s | RuntimeName %s"), SlotIndex, *WeaponAsset->GetName(), *WeaponName);
	}
}

void APGCharacter::PGApplyCODWeaponDataAssetsToRuntimeInventory()
{
	UObject* PrimaryWeaponAsset = PG54GetObjectAssetProperty(this, { TEXT("PrimaryCODWeaponDataAsset"), TEXT("PrimaryWeaponDataAsset"), TEXT("PrimaryWeaponData") });
	UObject* SecondaryWeaponAsset = PG54GetObjectAssetProperty(this, { TEXT("SecondaryCODWeaponDataAsset"), TEXT("SecondaryWeaponDataAsset"), TEXT("SecondaryWeaponData") });

	bool bAppliedAnyWeaponData = false;

	if (WeaponInventory.IsValidIndex(0) && PrimaryWeaponAsset)
	{
		PG54ApplyWeaponDataAssetToConfig(PrimaryWeaponAsset, WeaponInventory[0], 0);
		bAppliedAnyWeaponData = true;
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Package54: PrimaryCODWeaponDataAsset not assigned or inventory slot 0 missing. Fallback weapon remains active."));
	}

	if (WeaponInventory.IsValidIndex(1) && SecondaryWeaponAsset)
	{
		PG54ApplyWeaponDataAssetToConfig(SecondaryWeaponAsset, WeaponInventory[1], 1);
		bAppliedAnyWeaponData = true;
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Package54: SecondaryCODWeaponDataAsset not assigned or inventory slot 1 missing. Fallback secondary remains active."));
	}

	if (!bAppliedAnyWeaponData || WeaponInventory.Num() <= 0)
	{
		return;
	}

	
	// Package55: apply configured attachments/perks after weapon data assets, before current config is finalized.
	PG55ApplyAttachmentAndPerkModifiersToRuntimeInventory();
CurrentWeaponSlotIndex = FMath::Clamp(CurrentWeaponSlotIndex, 0, WeaponInventory.Num() - 1);
	CurrentWeaponConfig = WeaponInventory[CurrentWeaponSlotIndex];

	CurrentAmmoInMagazine = FMath::Max(1, PG54ReadIntFromConfig(CurrentWeaponConfig, { TEXT("MagazineSize"), TEXT("MagSize"), TEXT("MagCapacity"), TEXT("MaxAmmoInMagazine"), TEXT("AmmoPerMagazine"), TEXT("ClipSize"), TEXT("MagazineAmmo") }, CurrentAmmoInMagazine));
	ReserveAmmo = FMath::Max(0, PG54ReadIntFromConfig(CurrentWeaponConfig, { TEXT("InitialReserveAmmo"), TEXT("StartingReserveAmmo"), TEXT("ReserveAmmo"), TEXT("MaxReserveAmmo"), TEXT("AmmoReserve"), TEXT("StartingAmmo"), TEXT("ReserveSize") }, ReserveAmmo));

	UpdateAmmoHUD();

	UE_LOG(LogTemp, Warning, TEXT("Package54 COD Weapon Data Runtime Bridge active. Current slot: %d | Ammo: %d / %d"), CurrentWeaponSlotIndex, CurrentAmmoInMagazine, ReserveAmmo);
}

namespace
{
	void PG55AddUniqueObject(TArray<UObject*>& OutObjects, UObject* Object)
	{
		if (Object)
		{
			OutObjects.AddUnique(Object);
		}
	}

	UObject* PG55LoadAssetByPath(const TCHAR* Path)
	{
		return StaticLoadObject(UObject::StaticClass(), nullptr, Path);
	}

	UObject* PG55GetObjectAssetProperty(const UObject* Owner, std::initializer_list<const TCHAR*> PropertyNames)
	{
		if (!Owner)
		{
			return nullptr;
		}

		for (const TCHAR* Name : PropertyNames)
		{
			if (!Name)
			{
				continue;
			}

			FProperty* Property = FindFProperty<FProperty>(Owner->GetClass(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FObjectPropertyBase* ObjectProperty = CastField<FObjectPropertyBase>(Property))
			{
				return ObjectProperty->GetObjectPropertyValue_InContainer(Owner);
			}

			if (FSoftObjectProperty* SoftObjectProperty = CastField<FSoftObjectProperty>(Property))
			{
				const FSoftObjectPtr SoftObject = SoftObjectProperty->GetPropertyValue_InContainer(Owner);
				return SoftObject.LoadSynchronous();
			}
		}

		return nullptr;
	}

	void PG55CollectObjectArrayProperty(const UObject* Owner, std::initializer_list<const TCHAR*> PropertyNames, TArray<UObject*>& OutObjects)
	{
		if (!Owner)
		{
			return;
		}

		for (const TCHAR* Name : PropertyNames)
		{
			if (!Name)
			{
				continue;
			}

			FProperty* Property = FindFProperty<FProperty>(Owner->GetClass(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FArrayProperty* ArrayProperty = CastField<FArrayProperty>(Property))
			{
				FScriptArrayHelper Helper(ArrayProperty, ArrayProperty->ContainerPtrToValuePtr<void>(Owner));

				if (FObjectPropertyBase* InnerObjectProperty = CastField<FObjectPropertyBase>(ArrayProperty->Inner))
				{
					for (int32 Index = 0; Index < Helper.Num(); ++Index)
					{
						PG55AddUniqueObject(OutObjects, InnerObjectProperty->GetObjectPropertyValue(Helper.GetRawPtr(Index)));
					}
				}
				else if (FSoftObjectProperty* InnerSoftObjectProperty = CastField<FSoftObjectProperty>(ArrayProperty->Inner))
				{
					for (int32 Index = 0; Index < Helper.Num(); ++Index)
					{
						const FSoftObjectPtr SoftObject = InnerSoftObjectProperty->GetPropertyValue(Helper.GetRawPtr(Index));
						PG55AddUniqueObject(OutObjects, SoftObject.LoadSynchronous());
					}
				}
			}
		}
	}

	float PG55ReadFloatFromObject(const UObject* Object, std::initializer_list<const TCHAR*> PropertyNames, float DefaultValue, bool& bFound)
	{
		bFound = false;

		if (!Object)
		{
			return DefaultValue;
		}

		for (const TCHAR* Name : PropertyNames)
		{
			FProperty* Property = FindFProperty<FProperty>(Object->GetClass(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
			{
				bFound = true;
				return FloatProperty->GetPropertyValue_InContainer(Object);
			}
			if (FDoubleProperty* DoubleProperty = CastField<FDoubleProperty>(Property))
			{
				bFound = true;
				return static_cast<float>(DoubleProperty->GetPropertyValue_InContainer(Object));
			}
			if (FIntProperty* IntProperty = CastField<FIntProperty>(Property))
			{
				bFound = true;
				return static_cast<float>(IntProperty->GetPropertyValue_InContainer(Object));
			}
		}

		return DefaultValue;
	}

	bool PG55GetConfigFloat(const FPGWeaponConfig& Config, std::initializer_list<const TCHAR*> PropertyNames, float& OutValue)
	{
		for (const TCHAR* Name : PropertyNames)
		{
			FProperty* Property = FindFProperty<FProperty>(FPGWeaponConfig::StaticStruct(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
			{
				OutValue = FloatProperty->GetPropertyValue_InContainer(&Config);
				return true;
			}
			if (FDoubleProperty* DoubleProperty = CastField<FDoubleProperty>(Property))
			{
				OutValue = static_cast<float>(DoubleProperty->GetPropertyValue_InContainer(&Config));
				return true;
			}
			if (FIntProperty* IntProperty = CastField<FIntProperty>(Property))
			{
				OutValue = static_cast<float>(IntProperty->GetPropertyValue_InContainer(&Config));
				return true;
			}
		}

		return false;
	}

	bool PG55SetConfigFloat(FPGWeaponConfig& Config, std::initializer_list<const TCHAR*> PropertyNames, float Value)
	{
		for (const TCHAR* Name : PropertyNames)
		{
			FProperty* Property = FindFProperty<FProperty>(FPGWeaponConfig::StaticStruct(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
			{
				FloatProperty->SetPropertyValue_InContainer(&Config, Value);
				return true;
			}
			if (FDoubleProperty* DoubleProperty = CastField<FDoubleProperty>(Property))
			{
				DoubleProperty->SetPropertyValue_InContainer(&Config, static_cast<double>(Value));
				return true;
			}
			if (FIntProperty* IntProperty = CastField<FIntProperty>(Property))
			{
				IntProperty->SetPropertyValue_InContainer(&Config, FMath::RoundToInt(Value));
				return true;
			}
		}

		return false;
	}

	bool PG55ScaleConfigFloat(FPGWeaponConfig& Config, std::initializer_list<const TCHAR*> PropertyNames, float Multiplier)
	{
		float Value = 0.0f;
		if (!PG55GetConfigFloat(Config, PropertyNames, Value))
		{
			return false;
		}

		return PG55SetConfigFloat(Config, PropertyNames, Value * Multiplier);
	}

	bool PG55AddConfigFloat(FPGWeaponConfig& Config, std::initializer_list<const TCHAR*> PropertyNames, float Addend)
	{
		float Value = 0.0f;
		if (!PG55GetConfigFloat(Config, PropertyNames, Value))
		{
			return false;
		}

		return PG55SetConfigFloat(Config, PropertyNames, Value + Addend);
	}

	void PG55ApplyModifierAssetToConfig(UObject* ModifierAsset, FPGWeaponConfig& Config, int32 SlotIndex, bool bPerk)
	{
		if (!ModifierAsset)
		{
			return;
		}

		const FString AssetName = ModifierAsset->GetName();
		bool bFound = false;
		bool bApplied = false;

		const float DamageMultiplier = PG55ReadFloatFromObject(ModifierAsset, { TEXT("DamageMultiplier"), TEXT("DamageScale"), TEXT("DamageMod") }, 1.0f, bFound);
		if (bFound && !FMath::IsNearlyEqual(DamageMultiplier, 1.0f))
		{
			bApplied |= PG55ScaleConfigFloat(Config, { TEXT("CloseDamage"), TEXT("DamageClose"), TEXT("MaxDamage"), TEXT("Damage"), TEXT("BaseDamage") }, DamageMultiplier);
			bApplied |= PG55ScaleConfigFloat(Config, { TEXT("FarDamage"), TEXT("DamageFar"), TEXT("MinDamage"), TEXT("MinimumDamage") }, DamageMultiplier);
		}

		const float FireRateMultiplier = PG55ReadFloatFromObject(ModifierAsset, { TEXT("FireRateMultiplier"), TEXT("FireRateScale"), TEXT("RPMMultiplier") }, 1.0f, bFound);
		if (bFound && !FMath::IsNearlyEqual(FireRateMultiplier, 1.0f))
		{
			bApplied |= PG55ScaleConfigFloat(Config, { TEXT("FireRate"), TEXT("RoundsPerSecond"), TEXT("FireRateRPS"), TEXT("ShotsPerSecond") }, FireRateMultiplier);
		}

		const float ADSMultiplier = PG55ReadFloatFromObject(ModifierAsset, { TEXT("ADSMultiplier"), TEXT("ADSTimeMultiplier"), TEXT("AimSpeedMultiplier"), TEXT("ADSScale") }, 1.0f, bFound);
		if (bFound && !FMath::IsNearlyEqual(ADSMultiplier, 1.0f))
		{
			bApplied |= PG55ScaleConfigFloat(Config, { TEXT("ADSTime"), TEXT("AimDownSightsTime"), TEXT("ADSInTime"), TEXT("ADSDuration") }, ADSMultiplier);
		}

		const float ReloadMultiplier = PG55ReadFloatFromObject(ModifierAsset, { TEXT("ReloadMultiplier"), TEXT("ReloadTimeMultiplier"), TEXT("ReloadSpeedMultiplier") }, 1.0f, bFound);
		if (bFound && !FMath::IsNearlyEqual(ReloadMultiplier, 1.0f))
		{
			bApplied |= PG55ScaleConfigFloat(Config, { TEXT("ReloadTime"), TEXT("FullReloadTime"), TEXT("ReloadDuration") }, ReloadMultiplier);
			bApplied |= PG55ScaleConfigFloat(Config, { TEXT("TacticalReloadTime"), TEXT("ReloadAddTime"), TEXT("PartialReloadTime"), TEXT("TacReloadTime") }, ReloadMultiplier);
		}

		const float RecoilMultiplier = PG55ReadFloatFromObject(ModifierAsset, { TEXT("RecoilMultiplier"), TEXT("RecoilScale"), TEXT("VerticalRecoilMultiplier") }, 1.0f, bFound);
		if (bFound && !FMath::IsNearlyEqual(RecoilMultiplier, 1.0f))
		{
			bApplied |= PG55ScaleConfigFloat(Config, { TEXT("RecoilPitch"), TEXT("VerticalRecoil"), TEXT("KickPitch") }, RecoilMultiplier);
			bApplied |= PG55ScaleConfigFloat(Config, { TEXT("RecoilRecovery"), TEXT("RecoilRecoverySpeed"), TEXT("RecoveryRate") }, RecoilMultiplier);
		}

		const float MagazineBonus = PG55ReadFloatFromObject(ModifierAsset, { TEXT("MagazineSizeBonus"), TEXT("MagBonus"), TEXT("ExtraMagazineAmmo"), TEXT("AmmoBonus") }, 0.0f, bFound);
		if (bFound && !FMath::IsNearlyZero(MagazineBonus))
		{
			bApplied |= PG55AddConfigFloat(Config, { TEXT("MagazineSize"), TEXT("MagSize"), TEXT("MagCapacity"), TEXT("MaxAmmoInMagazine"), TEXT("AmmoPerMagazine"), TEXT("ClipSize"), TEXT("MagazineAmmo") }, MagazineBonus);
		}

		const float ReserveBonus = PG55ReadFloatFromObject(ModifierAsset, { TEXT("ReserveAmmoBonus"), TEXT("ExtraReserveAmmo"), TEXT("ReserveBonus") }, 0.0f, bFound);
		if (bFound && !FMath::IsNearlyZero(ReserveBonus))
		{
			bApplied |= PG55AddConfigFloat(Config, { TEXT("InitialReserveAmmo"), TEXT("StartingReserveAmmo"), TEXT("ReserveAmmo"), TEXT("MaxReserveAmmo"), TEXT("AmmoReserve"), TEXT("StartingAmmo"), TEXT("ReserveSize") }, ReserveBonus);
		}

		// Sensible fallbacks for the test assets if they have no explicit modifier fields yet.
		if (!bApplied)
		{
			if (AssetName.Contains(TEXT("Quickdraw")))
			{
				bApplied |= PG55ScaleConfigFloat(Config, { TEXT("ADSTime"), TEXT("AimDownSightsTime"), TEXT("ADSInTime"), TEXT("ADSDuration") }, 0.85f);
				bApplied |= PG55ScaleConfigFloat(Config, { TEXT("SwitchTime"), TEXT("WeaponSwitchTime"), TEXT("EquipTime") }, 0.85f);
			}
			else if (AssetName.Contains(TEXT("RedDot")) || AssetName.Contains(TEXT("Red_Dot")))
			{
				bApplied |= PG55ScaleConfigFloat(Config, { TEXT("MoveSpread"), TEXT("HipSpread"), TEXT("Spread"), TEXT("BloomMax") }, 0.95f);
			}
			else if (AssetName.Contains(TEXT("FastHands")))
			{
				bApplied |= PG55ScaleConfigFloat(Config, { TEXT("ReloadTime"), TEXT("FullReloadTime"), TEXT("ReloadDuration") }, 0.75f);
				bApplied |= PG55ScaleConfigFloat(Config, { TEXT("TacticalReloadTime"), TEXT("ReloadAddTime"), TEXT("PartialReloadTime"), TEXT("TacReloadTime") }, 0.75f);
				bApplied |= PG55ScaleConfigFloat(Config, { TEXT("SwitchTime"), TEXT("WeaponSwitchTime"), TEXT("EquipTime") }, 0.80f);
			}
		}

		UE_LOG(LogTemp, Warning, TEXT("Package55 %s applied to slot %d: %s | ChangedStats: %s"), bPerk ? TEXT("perk") : TEXT("attachment"), SlotIndex, *AssetName, bApplied ? TEXT("YES") : TEXT("NO_RECOGNIZED_FIELDS"));
	}

	void PG55CollectConfiguredModifiers(const UObject* Character, int32 SlotIndex, TArray<UObject*>& OutAttachments, TArray<UObject*>& OutPerks)
	{
		if (!Character)
		{
			return;
		}

		if (SlotIndex == 0)
		{
			PG55CollectObjectArrayProperty(Character, { TEXT("PrimaryCODAttachmentDataAssets"), TEXT("PrimaryAttachmentDataAssets"), TEXT("PrimaryAttachments"), TEXT("PrimaryAttachmentAssets"), TEXT("EquippedPrimaryAttachments") }, OutAttachments);
			PG55AddUniqueObject(OutAttachments, PG55GetObjectAssetProperty(Character, { TEXT("PrimaryCODAttachmentDataAsset"), TEXT("PrimaryAttachmentDataAsset") }));
		}
		else
		{
			PG55CollectObjectArrayProperty(Character, { TEXT("SecondaryCODAttachmentDataAssets"), TEXT("SecondaryAttachmentDataAssets"), TEXT("SecondaryAttachments"), TEXT("SecondaryAttachmentAssets"), TEXT("EquippedSecondaryAttachments") }, OutAttachments);
			PG55AddUniqueObject(OutAttachments, PG55GetObjectAssetProperty(Character, { TEXT("SecondaryCODAttachmentDataAsset"), TEXT("SecondaryAttachmentDataAsset") }));
		}

		PG55CollectObjectArrayProperty(Character, { TEXT("CODPerkDataAssets"), TEXT("PerkDataAssets"), TEXT("Perks"), TEXT("EquippedPerks"), TEXT("SelectedPerks") }, OutPerks);
		PG55AddUniqueObject(OutPerks, PG55GetObjectAssetProperty(Character, { TEXT("CODPerkDataAsset"), TEXT("PerkDataAsset"), TEXT("SelectedPerk") }));

		UObject* LoadoutAsset = PG55GetObjectAssetProperty(Character, { TEXT("CurrentLoadout"), TEXT("CurrentCODLoadout"), TEXT("CreateAClassPreset"), TEXT("CODCreateAClassPreset"), TEXT("CreateAClassPresetDataAsset"), TEXT("LoadoutDataAsset") });
		if (LoadoutAsset)
		{
			if (SlotIndex == 0)
			{
				PG55CollectObjectArrayProperty(LoadoutAsset, { TEXT("PrimaryAttachments"), TEXT("PrimaryAttachmentDataAssets"), TEXT("PrimaryCODAttachmentDataAssets") }, OutAttachments);
			}
			else
			{
				PG55CollectObjectArrayProperty(LoadoutAsset, { TEXT("SecondaryAttachments"), TEXT("SecondaryAttachmentDataAssets"), TEXT("SecondaryCODAttachmentDataAssets") }, OutAttachments);
			}

			PG55CollectObjectArrayProperty(LoadoutAsset, { TEXT("Perks"), TEXT("PerkDataAssets"), TEXT("CODPerkDataAssets"), TEXT("SelectedPerks") }, OutPerks);
		}
	}
}

void APGCharacter::PG55ApplyAttachmentAndPerkModifiersToRuntimeInventory()
{
	TArray<UObject*> PrimaryAttachments;
	TArray<UObject*> SecondaryAttachments;
	TArray<UObject*> Perks;

	PG55CollectConfiguredModifiers(this, 0, PrimaryAttachments, Perks);
	PG55CollectConfiguredModifiers(this, 1, SecondaryAttachments, Perks);

	// Package55 fallback test assets. This keeps the package testable even before a full Create-a-Class UI exists.
	if (PrimaryAttachments.Num() == 0)
	{
		PG55AddUniqueObject(PrimaryAttachments, PG55LoadAssetByPath(TEXT("/Game/GrayWar/Data/Attachments/DA_Attach_RedDot_Test.DA_Attach_RedDot_Test")));
		PG55AddUniqueObject(PrimaryAttachments, PG55LoadAssetByPath(TEXT("/Game/GrayWar/Data/Attachments/DA_Attach_Quickdraw_Test.DA_Attach_Quickdraw_Test")));
	}

	if (Perks.Num() == 0)
	{
		PG55AddUniqueObject(Perks, PG55LoadAssetByPath(TEXT("/Game/GrayWar/Data/Perks/DA_Perk_FastHands_Test.DA_Perk_FastHands_Test")));
	}

	if (WeaponInventory.IsValidIndex(0))
	{
		for (UObject* Attachment : PrimaryAttachments)
		{
			PG55BApplyModifierAssetToConfig(Attachment, WeaponInventory[0], 0, false);
		}

		for (UObject* Perk : Perks)
		{
			PG55BApplyModifierAssetToConfig(Perk, WeaponInventory[0], 0, true);
		}
	}

	if (WeaponInventory.IsValidIndex(1))
	{
		for (UObject* Attachment : SecondaryAttachments)
		{
			PG55BApplyModifierAssetToConfig(Attachment, WeaponInventory[1], 1, false);
		}

		for (UObject* Perk : Perks)
		{
			PG55BApplyModifierAssetToConfig(Perk, WeaponInventory[1], 1, true);
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("Package55 attachment/perk runtime bridge active. PrimaryAttachments=%d SecondaryAttachments=%d Perks=%d"), PrimaryAttachments.Num(), SecondaryAttachments.Num(), Perks.Num());
}
int32 APGCharacter::GetHUDCombatScore() const
{
	return PGHUDCombatScore;
}
int32 APGCharacter::GetHUDCombatKills() const
{
	return PGHUDCombatKills;
}
int32 APGCharacter::GetHUDCombatDeaths() const
{
	return PGHUDCombatDeaths;
}
int32 APGCharacter::GetHUDCombatStreak() const
{
	return PGHUDCombatStreak;
}


float APGCharacter::GetHUDHitMarkerAlpha() const
{
	if (!GetWorld() || PGHUDHitMarkerDuration <= 0.0f)
	{
		return 0.0f;
	}

	const float Age = GetWorld()->GetTimeSeconds() - PGHUDHitMarkerStartTime;
	if (Age < 0.0f || Age > PGHUDHitMarkerDuration)
	{
		return 0.0f;
	}

	const float FadeStart = PGHUDHitMarkerDuration * 0.45f;
	if (Age <= FadeStart)
	{
		return 1.0f;
	}

	const float FadeT = (Age - FadeStart) / FMath::Max(0.01f, PGHUDHitMarkerDuration - FadeStart);
	return FMath::Clamp(1.0f - FadeT, 0.0f, 1.0f);
}

bool APGCharacter::IsHUDHitMarkerKill() const
{
	return bPGHUDHitMarkerKill;
}

bool APGCharacter::IsHUDHitMarkerHeadshot() const
{
	return bPGHUDHitMarkerHeadshot;
}

