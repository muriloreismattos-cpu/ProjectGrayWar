#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PGCODTypes.h"
#include "PGCODAttachmentDataAsset.generated.h"

UCLASS(BlueprintType)
class PROJECTGRAYWAR_API UPGCODAttachmentDataAsset : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GrayWar|Attachment")
    FPGAttachmentDefinition Attachment;

    UFUNCTION(BlueprintPure, Category = "GrayWar|Attachment")
    FName GetAttachmentId() const { return Attachment.AttachmentId; }

    UFUNCTION(BlueprintPure, Category = "GrayWar|Attachment")
    EPGAttachmentSlot GetAttachmentSlot() const { return Attachment.Slot; }
};
