#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PGCODTypes.h"
#include "PGCODCreateAClassPresetDataAsset.generated.h"

UCLASS(BlueprintType)
class PROJECTGRAYWAR_API UPGCODCreateAClassPresetDataAsset : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GrayWar|CreateAClass")
    FPGPlayerLoadout Loadout;
};
