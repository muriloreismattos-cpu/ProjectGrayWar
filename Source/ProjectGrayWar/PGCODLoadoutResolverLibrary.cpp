#include "PGCODLoadoutResolverLibrary.h"

bool UPGCODLoadoutResolverLibrary::IsAttachmentAllowedForWeapon(const FPGWeaponDefinition& Weapon, const FPGAttachmentDefinition& Attachment)
{
    if (Attachment.AttachmentId.IsNone())
    {
        return false;
    }

    // During prototyping, an empty AllowedAttachmentSlots list means "allow any slot".
    // Later we can tighten this for strict create-a-class validation.
    if (Weapon.AllowedAttachmentSlots.Num() == 0)
    {
        return true;
    }

    return Weapon.AllowedAttachmentSlots.Contains(Attachment.Slot);
}

bool UPGCODLoadoutResolverLibrary::IsAttachmentAssetAllowedForWeapon(const UPGCODWeaponDataAsset* WeaponDataAsset, const UPGCODAttachmentDataAsset* AttachmentDataAsset)
{
    if (!WeaponDataAsset || !AttachmentDataAsset)
    {
        return false;
    }

    return IsAttachmentAllowedForWeapon(WeaponDataAsset->Weapon, AttachmentDataAsset->Attachment);
}

bool UPGCODLoadoutResolverLibrary::HasDuplicateAttachmentSlots(const TArray<UPGCODAttachmentDataAsset*>& Attachments)
{
    TSet<EPGAttachmentSlot> UsedSlots;

    for (const UPGCODAttachmentDataAsset* AttachmentDataAsset : Attachments)
    {
        if (!AttachmentDataAsset)
        {
            continue;
        }

        const EPGAttachmentSlot Slot = AttachmentDataAsset->Attachment.Slot;
        if (UsedSlots.Contains(Slot))
        {
            return true;
        }

        UsedSlots.Add(Slot);
    }

    return false;
}

int32 UPGCODLoadoutResolverLibrary::CountValidAttachments(const TArray<UPGCODAttachmentDataAsset*>& Attachments)
{
    int32 Count = 0;
    for (const UPGCODAttachmentDataAsset* AttachmentDataAsset : Attachments)
    {
        if (AttachmentDataAsset && !AttachmentDataAsset->Attachment.AttachmentId.IsNone())
        {
            ++Count;
        }
    }
    return Count;
}

bool UPGCODLoadoutResolverLibrary::AttachmentsSuppressMuzzleFlash(const TArray<UPGCODAttachmentDataAsset*>& Attachments)
{
    for (const UPGCODAttachmentDataAsset* AttachmentDataAsset : Attachments)
    {
        if (AttachmentDataAsset && AttachmentDataAsset->Attachment.bSuppressesMuzzleFlash)
        {
            return true;
        }
    }
    return false;
}

bool UPGCODLoadoutResolverLibrary::AttachmentsSuppressShotSound(const TArray<UPGCODAttachmentDataAsset*>& Attachments)
{
    for (const UPGCODAttachmentDataAsset* AttachmentDataAsset : Attachments)
    {
        if (AttachmentDataAsset && AttachmentDataAsset->Attachment.bSuppressesShotSound)
        {
            return true;
        }
    }
    return false;
}

FPGWeaponDefinition UPGCODLoadoutResolverLibrary::ResolveWeaponWithAttachments(const UPGCODWeaponDataAsset* WeaponDataAsset, const TArray<UPGCODAttachmentDataAsset*>& Attachments)
{
    if (!WeaponDataAsset)
    {
        return FPGWeaponDefinition();
    }

    return ResolveWeaponDefinitionWithAttachments(WeaponDataAsset->Weapon, Attachments);
}

FPGWeaponDefinition UPGCODLoadoutResolverLibrary::ResolveWeaponDefinitionWithAttachments(const FPGWeaponDefinition& BaseWeapon, const TArray<UPGCODAttachmentDataAsset*>& Attachments)
{
    FPGWeaponDefinition ResolvedWeapon = BaseWeapon;

    for (const UPGCODAttachmentDataAsset* AttachmentDataAsset : Attachments)
    {
        if (!AttachmentDataAsset)
        {
            continue;
        }

        const FPGAttachmentDefinition& Attachment = AttachmentDataAsset->Attachment;
        if (!IsAttachmentAllowedForWeapon(BaseWeapon, Attachment))
        {
            continue;
        }

        const float DamageMultiplier = FMath::Max(0.01f, Attachment.DamageMultiplier);
        const float RangeMultiplier = FMath::Max(0.01f, Attachment.RangeMultiplier);
        const float FireRateMultiplier = FMath::Max(0.01f, Attachment.FireRateMultiplier);
        const float HipSpreadMultiplier = FMath::Max(0.01f, Attachment.HipSpreadMultiplier);
        const float ADSInTimeMultiplier = FMath::Max(0.01f, Attachment.ADSInTimeMultiplier);
        const float RecoilMultiplier = FMath::Max(0.0f, Attachment.RecoilMultiplier);

        ResolvedWeapon.Damage.Damage *= DamageMultiplier;
        ResolvedWeapon.Damage.MinimumDamage *= DamageMultiplier;
        ResolvedWeapon.Damage.DamageFalloffStart *= RangeMultiplier;
        ResolvedWeapon.Damage.DamageFalloffEnd *= RangeMultiplier;

        ResolvedWeapon.Handling.FireRateRPM *= FireRateMultiplier;
        ResolvedWeapon.Handling.AimInTime *= ADSInTimeMultiplier;
        ResolvedWeapon.Handling.AimOutTime *= ADSInTimeMultiplier;

        ResolvedWeapon.Accuracy.HipFireSpreadDegrees *= HipSpreadMultiplier;
        ResolvedWeapon.Accuracy.SprintSpreadDegrees *= HipSpreadMultiplier;
        ResolvedWeapon.Accuracy.MoveSpreadPenaltyDegrees *= HipSpreadMultiplier;
        ResolvedWeapon.Accuracy.AirSpreadPenaltyDegrees *= HipSpreadMultiplier;
        ResolvedWeapon.Accuracy.SpreadIncreasePerShot *= HipSpreadMultiplier;
        ResolvedWeapon.Accuracy.MaxSpreadBloomDegrees *= HipSpreadMultiplier;

        ResolvedWeapon.Recoil.HipCameraRecoilPitch *= RecoilMultiplier;
        ResolvedWeapon.Recoil.HipCameraRecoilYawMin *= RecoilMultiplier;
        ResolvedWeapon.Recoil.HipCameraRecoilYawMax *= RecoilMultiplier;
        ResolvedWeapon.Recoil.ADSCameraRecoilPitch *= RecoilMultiplier;
        ResolvedWeapon.Recoil.ADSCameraRecoilYawMin *= RecoilMultiplier;
        ResolvedWeapon.Recoil.ADSCameraRecoilYawMax *= RecoilMultiplier;

        ResolvedWeapon.Ammo.MagazineSize = FMath::Max(1, ResolvedWeapon.Ammo.MagazineSize + Attachment.MagazineSizeBonus);
    }

    ResolvedWeapon.Damage.Damage = FMath::Max(1.0f, ResolvedWeapon.Damage.Damage);
    ResolvedWeapon.Damage.MinimumDamage = FMath::Clamp(ResolvedWeapon.Damage.MinimumDamage, 1.0f, ResolvedWeapon.Damage.Damage);
    ResolvedWeapon.Damage.DamageFalloffStart = FMath::Max(0.0f, ResolvedWeapon.Damage.DamageFalloffStart);
    ResolvedWeapon.Damage.DamageFalloffEnd = FMath::Max(ResolvedWeapon.Damage.DamageFalloffStart + 1.0f, ResolvedWeapon.Damage.DamageFalloffEnd);
    ResolvedWeapon.Handling.FireRateRPM = FMath::Clamp(ResolvedWeapon.Handling.FireRateRPM, 1.0f, 2000.0f);
    ResolvedWeapon.Accuracy.AimSpreadDegrees = ResolvedWeapon.Accuracy.bADSUsesTrueAim ? 0.0f : FMath::Max(0.0f, ResolvedWeapon.Accuracy.AimSpreadDegrees);

    // GrayWar rule: old-COD style direct hit by default. Data can still be inspected later,
    // but this resolver keeps the preferred current direction intact.
    ResolvedWeapon.Damage.bHitscanDirectHit = true;
    ResolvedWeapon.Damage.bUsesBulletDrop = false;

    return ResolvedWeapon;
}

float UPGCODLoadoutResolverLibrary::GetEffectiveDamageAtDistance(const FPGWeaponDefinition& Weapon, float DistanceUnrealUnits)
{
    if (DistanceUnrealUnits <= Weapon.Damage.DamageFalloffStart)
    {
        return FMath::Max(1.0f, Weapon.Damage.Damage);
    }

    if (DistanceUnrealUnits >= Weapon.Damage.DamageFalloffEnd)
    {
        return FMath::Max(1.0f, Weapon.Damage.MinimumDamage);
    }

    const float Alpha = FMath::Clamp(
        (DistanceUnrealUnits - Weapon.Damage.DamageFalloffStart) / FMath::Max(1.0f, Weapon.Damage.DamageFalloffEnd - Weapon.Damage.DamageFalloffStart),
        0.0f,
        1.0f
    );

    return FMath::Lerp(Weapon.Damage.Damage, Weapon.Damage.MinimumDamage, Alpha);
}

bool UPGCODLoadoutResolverLibrary::WeaponUsesOldCODHitscan(const FPGWeaponDefinition& Weapon)
{
    return Weapon.Damage.bHitscanDirectHit && !Weapon.Damage.bUsesBulletDrop;
}

bool UPGCODLoadoutResolverLibrary::WeaponUsesADSTrueAim(const FPGWeaponDefinition& Weapon)
{
    return Weapon.Accuracy.bADSUsesTrueAim && FMath::IsNearlyZero(Weapon.Accuracy.AimSpreadDegrees);
}

bool UPGCODLoadoutResolverLibrary::IsPerkAllowedInSlot(const UPGCODPerkDataAsset* PerkDataAsset, EPGPerkSlot Slot)
{
    return PerkDataAsset && PerkDataAsset->Perk.Slot == Slot;
}

float UPGCODLoadoutResolverLibrary::GetPerkMoveSpeedMultiplier(const TArray<UPGCODPerkDataAsset*>& Perks)
{
    float Multiplier = 1.0f;
    for (const UPGCODPerkDataAsset* PerkDataAsset : Perks)
    {
        if (PerkDataAsset)
        {
            Multiplier *= FMath::Max(0.01f, PerkDataAsset->Perk.MoveSpeedMultiplier);
        }
    }
    return Multiplier;
}

float UPGCODLoadoutResolverLibrary::GetPerkSprintStaminaMultiplier(const TArray<UPGCODPerkDataAsset*>& Perks)
{
    float Multiplier = 1.0f;
    for (const UPGCODPerkDataAsset* PerkDataAsset : Perks)
    {
        if (PerkDataAsset)
        {
            Multiplier *= FMath::Max(0.01f, PerkDataAsset->Perk.SprintStaminaMultiplier);
        }
    }
    return Multiplier;
}

float UPGCODLoadoutResolverLibrary::GetPerkReloadSpeedMultiplier(const TArray<UPGCODPerkDataAsset*>& Perks)
{
    float Multiplier = 1.0f;
    for (const UPGCODPerkDataAsset* PerkDataAsset : Perks)
    {
        if (PerkDataAsset)
        {
            Multiplier *= FMath::Max(0.01f, PerkDataAsset->Perk.ReloadSpeedMultiplier);
        }
    }
    return Multiplier;
}

float UPGCODLoadoutResolverLibrary::GetPerkWeaponSwitchSpeedMultiplier(const TArray<UPGCODPerkDataAsset*>& Perks)
{
    float Multiplier = 1.0f;
    for (const UPGCODPerkDataAsset* PerkDataAsset : Perks)
    {
        if (PerkDataAsset)
        {
            Multiplier *= FMath::Max(0.01f, PerkDataAsset->Perk.WeaponSwitchSpeedMultiplier);
        }
    }
    return Multiplier;
}

float UPGCODLoadoutResolverLibrary::GetPerkExplosiveDamageMultiplier(const TArray<UPGCODPerkDataAsset*>& Perks)
{
    float Multiplier = 1.0f;
    for (const UPGCODPerkDataAsset* PerkDataAsset : Perks)
    {
        if (PerkDataAsset)
        {
            Multiplier *= FMath::Max(0.01f, PerkDataAsset->Perk.ExplosiveDamageMultiplier);
        }
    }
    return Multiplier;
}

bool UPGCODLoadoutResolverLibrary::HasRadarHidePerk(const TArray<UPGCODPerkDataAsset*>& Perks)
{
    for (const UPGCODPerkDataAsset* PerkDataAsset : Perks)
    {
        if (PerkDataAsset && PerkDataAsset->Perk.bHideFromEnemyRadar)
        {
            return true;
        }
    }
    return false;
}

bool UPGCODLoadoutResolverLibrary::HasFasterObjectiveUsePerk(const TArray<UPGCODPerkDataAsset*>& Perks)
{
    for (const UPGCODPerkDataAsset* PerkDataAsset : Perks)
    {
        if (PerkDataAsset && PerkDataAsset->Perk.bFasterObjectiveUse)
        {
            return true;
        }
    }
    return false;
}

bool UPGCODLoadoutResolverLibrary::HasTacticalImmunityPerk(const TArray<UPGCODPerkDataAsset*>& Perks)
{
    for (const UPGCODPerkDataAsset* PerkDataAsset : Perks)
    {
        if (PerkDataAsset && PerkDataAsset->Perk.bImmuneToTacticalEffects)
        {
            return true;
        }
    }
    return false;
}