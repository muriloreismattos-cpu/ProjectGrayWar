#include "PGCODLoadoutComponent.h"

UPGCODLoadoutComponent::UPGCODLoadoutComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UPGCODLoadoutComponent::SetCurrentLoadout(const FPGPlayerLoadout& NewLoadout)
{
    CurrentLoadout = NewLoadout;
}

FPGPlayerLoadout UPGCODLoadoutComponent::GetCurrentLoadout() const
{
    return CurrentLoadout;
}

bool UPGCODLoadoutComponent::HasWeapon(FName WeaponId) const
{
    return !WeaponId.IsNone() && WeaponDatabase.Contains(WeaponId) && WeaponDatabase[WeaponId] != nullptr;
}

bool UPGCODLoadoutComponent::HasAttachment(FName AttachmentId) const
{
    return !AttachmentId.IsNone() && AttachmentDatabase.Contains(AttachmentId) && AttachmentDatabase[AttachmentId] != nullptr;
}

bool UPGCODLoadoutComponent::HasPerk(FName PerkId) const
{
    return !PerkId.IsNone() && PerkDatabase.Contains(PerkId) && PerkDatabase[PerkId] != nullptr;
}

UPGCODWeaponDataAsset* UPGCODLoadoutComponent::FindWeapon(FName WeaponId) const
{
    if (const TObjectPtr<UPGCODWeaponDataAsset>* FoundWeapon = WeaponDatabase.Find(WeaponId))
    {
        return FoundWeapon->Get();
    }

    return nullptr;
}

UPGCODAttachmentDataAsset* UPGCODLoadoutComponent::FindAttachment(FName AttachmentId) const
{
    if (const TObjectPtr<UPGCODAttachmentDataAsset>* FoundAttachment = AttachmentDatabase.Find(AttachmentId))
    {
        return FoundAttachment->Get();
    }

    return nullptr;
}

UPGCODPerkDataAsset* UPGCODLoadoutComponent::FindPerk(FName PerkId) const
{
    if (const TObjectPtr<UPGCODPerkDataAsset>* FoundPerk = PerkDatabase.Find(PerkId))
    {
        return FoundPerk->Get();
    }

    return nullptr;
}

bool UPGCODLoadoutComponent::IsCurrentLoadoutUsable() const
{
    // A loadout becomes usable when it has at least a valid primary weapon.
    // This intentionally does not require perks/attachments, because early test classes may be minimal.
    return HasWeapon(CurrentLoadout.PrimaryWeaponId);
}
