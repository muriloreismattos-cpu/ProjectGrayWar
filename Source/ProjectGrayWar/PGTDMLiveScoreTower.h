#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGTDMLiveScoreTower.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGTDMLiveScoreTower : public AActor
{
	GENERATED_BODY()

public:
	APGTDMLiveScoreTower();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* TowerMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* HeaderText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* ScoreText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* GoalText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* LeaderText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* TowerLight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Live Score")
	float UpdateInterval;

	float UpdateAccumulator;

	void UpdateScoreTowerVisuals();
};
