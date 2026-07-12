#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGConcreteCoverBlock.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGConcreteCoverBlock : public AActor
{
	GENERATED_BODY()

public:

	APGConcreteCoverBlock();

	virtual void BeginPlay() override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* CoverMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* CoverText;

	UPROPERTY(EditAnywhere, Category = "Cover")
	FString CoverName;

	UPROPERTY(EditAnywhere, Category = "Cover")
	FVector CoverScale;

	UPROPERTY(EditAnywhere, Category = "Cover")
	bool bShowText;

	void UpdateCoverText();
};
