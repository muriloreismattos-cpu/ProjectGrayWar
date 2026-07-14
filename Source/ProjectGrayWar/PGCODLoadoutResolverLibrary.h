#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PGCODTypes.h"
#include "PGCODWeaponDataAsset.h"
#include "PGCODAttachmentDataAsset.h"
#include "PGCODPerkDataAsset.h"
#include "PGCODLoadoutResolverLibrary.generated.h"

/**
 * GrayWar COD Loadout Resolver v1c
 *
 * Safe foundation layer for old-COD-style create-a-class math.
 * This library does not modify APGCharacter or current gunplay by itself.
 */
UCLASS()
class PROJECTGRAYWAR_API UPGCODLoadoutResolverLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Attachments")
    static bool IsAttachmentAllowedForWeapon(const FPGWeaponDefinition& Weapon, const FPGAttachmentDefinition& Attachment);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Attachments")
    static bool IsAttachmentAssetAllowedForWeapon(const UPGCODWeaponDataAsset* WeaponDataAsset, const UPGCODAttachmentDataAsset* AttachmentDataAsset);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Attachments")
    static bool HasDuplicateAttachmentSlots(const TArray<UPGCODAttachmentDataAsset*>& Attachments);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Attachments")
    static int32 CountValidAttachments(const TArray<UPGCODAttachmentDataAsset*>& Attachments);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Attachments")
    static bool AttachmentsSuppressMuzzleFlash(const TArray<UPGCODAttachmentDataAsset*>& Attachments);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Attachments")
    static bool AttachmentsSuppressShotSound(const TArray<UPGCODAttachmentDataAsset*>& Attachments);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Weapon")
    static FPGWeaponDefinition ResolveWeaponWithAttachments(const UPGCODWeaponDataAsset* WeaponDataAsset, const TArray<UPGCODAttachmentDataAsset*>& Attachments);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Weapon")
    static FPGWeaponDefinition ResolveWeaponDefinitionWithAttachments(const FPGWeaponDefinition& BaseWeapon, const TArray<UPGCODAttachmentDataAsset*>& Attachments);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Weapon")
    static float GetEffectiveDamageAtDistance(const FPGWeaponDefinition& Weapon, float DistanceUnrealUnits);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Weapon")
    static bool WeaponUsesOldCODHitscan(const FPGWeaponDefinition& Weapon);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Weapon")
    static bool WeaponUsesADSTrueAim(const FPGWeaponDefinition& Weapon);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Perks")
    static bool IsPerkAllowedInSlot(const UPGCODPerkDataAsset* PerkDataAsset, EPGPerkSlot Slot);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Perks")
    static float GetPerkMoveSpeedMultiplier(const TArray<UPGCODPerkDataAsset*>& Perks);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Perks")
    static float GetPerkSprintStaminaMultiplier(const TArray<UPGCODPerkDataAsset*>& Perks);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Perks")
    static float GetPerkReloadSpeedMultiplier(const TArray<UPGCODPerkDataAsset*>& Perks);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Perks")
    static float GetPerkWeaponSwitchSpeedMultiplier(const TArray<UPGCODPerkDataAsset*>& Perks);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Perks")
    static float GetPerkExplosiveDamageMultiplier(const TArray<UPGCODPerkDataAsset*>& Perks);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Perks")
    static bool HasRadarHidePerk(const TArray<UPGCODPerkDataAsset*>& Perks);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Perks")
    static bool HasFasterObjectiveUsePerk(const TArray<UPGCODPerkDataAsset*>& Perks);

    UFUNCTION(BlueprintPure, Category = "GrayWar|COD|Perks")
    static bool HasTacticalImmunityPerk(const TArray<UPGCODPerkDataAsset*>& Perks);
};