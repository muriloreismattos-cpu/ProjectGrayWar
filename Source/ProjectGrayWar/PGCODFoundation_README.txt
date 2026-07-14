GrayWar COD Foundation v1

This patch is a foundation patch. It does not add fixed weapons to PGCharacter.

What it adds:
- PGCODTypes.h: data structs/enums for old-school COD-like systems.
- UPGCODWeaponDataAsset: create unlimited weapon definitions as Unreal Data Assets.
- UPGCODAttachmentDataAsset: create attachments as data.
- UPGCODPerkDataAsset: create perks as data.
- UPGCODCreateAClassPresetDataAsset: create saved classes/loadouts as data.
- UPGCODLoadoutComponent: future component that stores the selected class and can validate weapons/perks/attachments.

Design rule:
- Weapons are data, not hardcoded slots.
- ADS true aim is preserved by default.
- Default weapon behavior is hitscan/direct-hit, not bullet trajectory/drop.
- Multiplayer/server integration should come after the character reads weapons from these data assets.

Next safe step:
- Connect APGCharacter's current FPGWeaponConfig to FPGWeaponDefinition, without changing the gunplay behavior.
