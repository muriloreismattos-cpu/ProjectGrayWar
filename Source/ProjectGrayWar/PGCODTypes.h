#pragma once

#include "CoreMinimal.h"
#include "PGCODTypes.generated.h"

UENUM(BlueprintType)
enum class EPGWeaponCategory : uint8
{
    AssaultRifle    UMETA(DisplayName = "Assault Rifle"),
    SubmachineGun   UMETA(DisplayName = "Submachine Gun"),
    LightMachineGun UMETA(DisplayName = "Light Machine Gun"),
    MarksmanRifle   UMETA(DisplayName = "Marksman Rifle"),
    SniperRifle     UMETA(DisplayName = "Sniper Rifle"),
    Shotgun         UMETA(DisplayName = "Shotgun"),
    Pistol          UMETA(DisplayName = "Pistol"),
    Launcher        UMETA(DisplayName = "Launcher"),
    Melee           UMETA(DisplayName = "Melee")
};

UENUM(BlueprintType)
enum class EPGFireMode : uint8
{
    Auto      UMETA(DisplayName = "Auto"),
    SemiAuto  UMETA(DisplayName = "Semi Auto"),
    Burst     UMETA(DisplayName = "Burst")
};

UENUM(BlueprintType)
enum class EPGAttachmentSlot : uint8
{
    Optic       UMETA(DisplayName = "Optic"),
    Muzzle      UMETA(DisplayName = "Muzzle"),
    Barrel      UMETA(DisplayName = "Barrel"),
    Underbarrel UMETA(DisplayName = "Underbarrel"),
    Magazine    UMETA(DisplayName = "Magazine"),
    RearGrip    UMETA(DisplayName = "Rear Grip"),
    Stock       UMETA(DisplayName = "Stock"),
    Ammo        UMETA(DisplayName = "Ammo")
};

UENUM(BlueprintType)
enum class EPGPerkSlot : uint8
{
    Slot1 UMETA(DisplayName = "Perk Slot 1"),
    Slot2 UMETA(DisplayName = "Perk Slot 2"),
    Slot3 UMETA(DisplayName = "Perk Slot 3")
};

UENUM(BlueprintType)
enum class EPGLethalEquipment : uint8
{
    FragGrenade       UMETA(DisplayName = "Frag Grenade"),
    StickyGrenade     UMETA(DisplayName = "Sticky Grenade"),
    Claymore          UMETA(DisplayName = "Claymore"),
    ThrowingKnife     UMETA(DisplayName = "Throwing Knife"),
    None              UMETA(DisplayName = "None")
};

UENUM(BlueprintType)
enum class EPGTacticalEquipment : uint8
{
    Flashbang         UMETA(DisplayName = "Flashbang"),
    StunGrenade       UMETA(DisplayName = "Stun Grenade"),
    SmokeGrenade      UMETA(DisplayName = "Smoke Grenade"),
    Concussion        UMETA(DisplayName = "Concussion"),
    None              UMETA(DisplayName = "None")
};

UENUM(BlueprintType)
enum class EPGHitMarkerType : uint8
{
    Normal       UMETA(DisplayName = "Normal"),
    Headshot     UMETA(DisplayName = "Headshot"),
    Armor        UMETA(DisplayName = "Armor"),
    Kill         UMETA(DisplayName = "Kill"),
    Longshot     UMETA(DisplayName = "Longshot")
};

USTRUCT(BlueprintType)
struct PROJECTGRAYWAR_API FPGWeaponDamageProfile
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Damage")
    float Damage = 34.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Damage")
    float MinimumDamage = 20.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Damage")
    float HeadshotMultiplier = 1.4f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Damage")
    float DamageFalloffStart = 2500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Damage")
    float DamageFalloffEnd = 7500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Damage")
    bool bHitscanDirectHit = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Damage")
    bool bUsesBulletDrop = false;
};

USTRUCT(BlueprintType)
struct PROJECTGRAYWAR_API FPGWeaponAmmoProfile
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Ammo")
    int32 MagazineSize = 30;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Ammo")
    int32 InitialReserveAmmo = 90;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Ammo")
    float ReloadDuration = 2.2f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Ammo")
    float TacticalReloadDuration = 1.8f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Ammo")
    float EmptyReloadDuration = 2.35f;
};

USTRUCT(BlueprintType)
struct PROJECTGRAYWAR_API FPGWeaponAccuracyProfile
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Accuracy")
    float HipFireSpreadDegrees = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Accuracy")
    float AimSpreadDegrees = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Accuracy")
    float SprintSpreadDegrees = 5.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Accuracy")
    float MoveSpreadPenaltyDegrees = 0.85f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Accuracy")
    float AirSpreadPenaltyDegrees = 2.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Accuracy")
    float SpreadIncreasePerShot = 0.18f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Accuracy")
    float MaxSpreadBloomDegrees = 3.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Accuracy")
    float SpreadRecoverySpeed = 5.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Accuracy")
    bool bADSUsesTrueAim = true;
};

USTRUCT(BlueprintType)
struct PROJECTGRAYWAR_API FPGWeaponRecoilProfile
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Recoil")
    float HipCameraRecoilPitch = 0.45f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Recoil")
    float HipCameraRecoilYawMin = -0.15f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Recoil")
    float HipCameraRecoilYawMax = 0.15f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Recoil")
    float ADSCameraRecoilPitch = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Recoil")
    float ADSCameraRecoilYawMin = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Recoil")
    float ADSCameraRecoilYawMax = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Recoil")
    bool bDisableCameraRecoilInADS = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Recoil")
    bool bDisableVisualRecoilInADS = true;
};

USTRUCT(BlueprintType)
struct PROJECTGRAYWAR_API FPGWeaponHandlingProfile
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Handling")
    float FireRateRPM = 750.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Handling")
    EPGFireMode DefaultFireMode = EPGFireMode::Auto;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Handling")
    bool bSupportsAuto = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Handling")
    bool bSupportsSemiAuto = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Handling")
    bool bSupportsBurst = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Handling")
    float WeaponWalkSpeed = 600.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Handling")
    float WeaponSprintSpeed = 820.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Handling")
    float WeaponAimWalkSpeed = 420.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Handling")
    float WeaponSwitchDuration = 0.45f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Handling")
    float AimInTime = 0.16f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Handling")
    float AimOutTime = 0.12f;
};

USTRUCT(BlueprintType)
struct PROJECTGRAYWAR_API FPGWeaponDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon")
    FName WeaponId = TEXT("UNASSIGNED_WEAPON");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon")
    FString DisplayName = TEXT("Unnamed Weapon");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon")
    EPGWeaponCategory Category = EPGWeaponCategory::AssaultRifle;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon")
    FPGWeaponDamageProfile Damage;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon")
    FPGWeaponAmmoProfile Ammo;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon")
    FPGWeaponAccuracyProfile Accuracy;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon")
    FPGWeaponRecoilProfile Recoil;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon")
    FPGWeaponHandlingProfile Handling;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Weapon|Attachments")
    TArray<EPGAttachmentSlot> AllowedAttachmentSlots;
};

USTRUCT(BlueprintType)
struct PROJECTGRAYWAR_API FPGAttachmentDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Attachment")
    FName AttachmentId = TEXT("UNASSIGNED_ATTACHMENT");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Attachment")
    FString DisplayName = TEXT("Unnamed Attachment");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Attachment")
    EPGAttachmentSlot Slot = EPGAttachmentSlot::Optic;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Attachment")
    FString Description;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Attachment|Modifiers")
    float DamageMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Attachment|Modifiers")
    float RangeMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Attachment|Modifiers")
    float FireRateMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Attachment|Modifiers")
    float HipSpreadMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Attachment|Modifiers")
    float ADSInTimeMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Attachment|Modifiers")
    float RecoilMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Attachment|Modifiers")
    int32 MagazineSizeBonus = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Attachment|Rules")
    bool bSuppressesMuzzleFlash = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Attachment|Rules")
    bool bSuppressesShotSound = false;
};

USTRUCT(BlueprintType)
struct PROJECTGRAYWAR_API FPGPerkDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Perk")
    FName PerkId = TEXT("UNASSIGNED_PERK");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Perk")
    FString DisplayName = TEXT("Unnamed Perk");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Perk")
    EPGPerkSlot Slot = EPGPerkSlot::Slot1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Perk")
    FString Description;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Perk|Modifiers")
    float MoveSpeedMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Perk|Modifiers")
    float SprintStaminaMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Perk|Modifiers")
    float ReloadSpeedMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Perk|Modifiers")
    float WeaponSwitchSpeedMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Perk|Modifiers")
    float ExplosiveDamageMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Perk|Rules")
    bool bHideFromEnemyRadar = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Perk|Rules")
    bool bFasterObjectiveUse = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Perk|Rules")
    bool bImmuneToTacticalEffects = false;
};

USTRUCT(BlueprintType)
struct PROJECTGRAYWAR_API FPGPlayerLoadout
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|CreateAClass")
    FString LoadoutName = TEXT("Custom Class");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|CreateAClass|Weapons")
    FName PrimaryWeaponId = TEXT("UNASSIGNED_PRIMARY");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|CreateAClass|Weapons")
    FName SecondaryWeaponId = TEXT("UNASSIGNED_SECONDARY");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|CreateAClass|Attachments")
    TArray<FName> PrimaryAttachmentIds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|CreateAClass|Attachments")
    TArray<FName> SecondaryAttachmentIds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|CreateAClass|Perks")
    FName PerkSlot1Id = TEXT("UNASSIGNED_PERK_1");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|CreateAClass|Perks")
    FName PerkSlot2Id = TEXT("UNASSIGNED_PERK_2");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|CreateAClass|Perks")
    FName PerkSlot3Id = TEXT("UNASSIGNED_PERK_3");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|CreateAClass|Equipment")
    EPGLethalEquipment Lethal = EPGLethalEquipment::FragGrenade;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|CreateAClass|Equipment")
    EPGTacticalEquipment Tactical = EPGTacticalEquipment::Flashbang;
};
