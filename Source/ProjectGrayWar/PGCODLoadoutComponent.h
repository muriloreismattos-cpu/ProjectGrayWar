#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PGCODTypes.h"
#include "PGCODWeaponDataAsset.h"
#include "PGCODAttachmentDataAsset.h"
#include "PGCODPerkDataAsset.h"
#include "PGCODLoadoutComponent.generated.h"

UCLASS(ClassGroup=(GrayWar), meta=(BlueprintSpawnableComponent))
class PROJECTGRAYWAR_API UPGCODLoadoutComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPGCODLoadoutComponent();

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GrayWar|CreateAClass")
    FPGPlayerLoadout CurrentLoadout;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GrayWar|CreateAClass|Database")
    TMap<FName, TObjectPtr<UPGCODWeaponDataAsset>> WeaponDatabase;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GrayWar|CreateAClass|Database")
    TMap<FName, TObjectPtr<UPGCODAttachmentDataAsset>> AttachmentDatabase;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GrayWar|CreateAClass|Database")
    TMap<FName, TObjectPtr<UPGCODPerkDataAsset>> PerkDatabase;

    UFUNCTION(BlueprintCallable, Category = "GrayWar|CreateAClass")
    void SetCurrentLoadout(const FPGPlayerLoadout& NewLoadout);

    UFUNCTION(BlueprintPure, Category = "GrayWar|CreateAClass")
    FPGPlayerLoadout GetCurrentLoadout() const;

    UFUNCTION(BlueprintPure, Category = "GrayWar|CreateAClass")
    bool HasWeapon(FName WeaponId) const;

    UFUNCTION(BlueprintPure, Category = "GrayWar|CreateAClass")
    bool HasAttachment(FName AttachmentId) const;

    UFUNCTION(BlueprintPure, Category = "GrayWar|CreateAClass")
    bool HasPerk(FName PerkId) const;

    UFUNCTION(BlueprintPure, Category = "GrayWar|CreateAClass")
    UPGCODWeaponDataAsset* FindWeapon(FName WeaponId) const;

    UFUNCTION(BlueprintPure, Category = "GrayWar|CreateAClass")
    UPGCODAttachmentDataAsset* FindAttachment(FName AttachmentId) const;

    UFUNCTION(BlueprintPure, Category = "GrayWar|CreateAClass")
    UPGCODPerkDataAsset* FindPerk(FName PerkId) const;

    UFUNCTION(BlueprintPure, Category = "GrayWar|CreateAClass")
    bool IsCurrentLoadoutUsable() const;
};
