#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGIntelObjectiveSpawner.generated.h"

class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGIntelObjectiveSpawner : public AActor
{
	GENERATED_BODY()

public:

	APGIntelObjectiveSpawner();

	virtual void BeginPlay() override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* SpawnerText;

	UPROPERTY(EditAnywhere, Category = "Intel Objectives")
	bool bSpawnOnBeginPlay;

	UPROPERTY(EditAnywhere, Category = "Intel Objectives")
	bool bSpawnIntelPickups;

	UPROPERTY(EditAnywhere, Category = "Intel Objectives")
	bool bSpawnSecondaryObjectives;

	UPROPERTY(EditAnywhere, Category = "Intel Objectives")
	float ObjectiveScale;

	void SpawnIntelObjectives();
	void SpawnIntel(const FVector& LocalLocation, const FRotator& LocalRotation);
	void SpawnSecondaryObjective(const FVector& LocalLocation, const FRotator& LocalRotation);
	FVector ToWorld(const FVector& LocalLocation) const;
	FRotator ToWorldRotation(const FRotator& LocalRotation) const;
};
