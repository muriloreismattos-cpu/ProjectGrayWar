#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PGCODTypes.h"
#include "PGCODPerkDataAsset.generated.h"

UCLASS(BlueprintType)
class PROJECTGRAYWAR_API UPGCODPerkDataAsset : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GrayWar|Perk")
    FPGPerkDefinition Perk;

    UFUNCTION(BlueprintPure, Category = "GrayWar|Perk")
    FName GetPerkId() const { return Perk.PerkId; }

    UFUNCTION(BlueprintPure, Category = "GrayWar|Perk")
    EPGPerkSlot GetPerkSlot() const { return Perk.Slot; }
};
