#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PGCODTypes.h"
#include "PGCODWeaponDataAsset.generated.h"

UCLASS(BlueprintType)
class PROJECTGRAYWAR_API UPGCODWeaponDataAsset : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GrayWar|Weapon")
    FPGWeaponDefinition Weapon;

    UFUNCTION(BlueprintPure, Category = "GrayWar|Weapon")
    FName GetWeaponId() const { return Weapon.WeaponId; }

    UFUNCTION(BlueprintPure, Category = "GrayWar|Weapon")
    FString GetDisplayName() const { return Weapon.DisplayName; }
};
