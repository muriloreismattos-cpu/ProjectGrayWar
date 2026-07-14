#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGTDMMatchRulesBoard.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGTDMMatchRulesBoard : public AActor
{
	GENERATED_BODY()

public:
	APGTDMMatchRulesBoard();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* BoardMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* HeaderText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* RulesText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* FooterText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* BoardLight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Rules Board")
	FString BoardHeader;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Rules Board")
	FString BoardFooter;

	void UpdateBoardVisuals();
};
