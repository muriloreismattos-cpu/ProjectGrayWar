#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGBattlefieldHazardSpawner.generated.h"

class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGBattlefieldHazardSpawner : public AActor
{
	GENERATED_BODY()

public:

	APGBattlefieldHazardSpawner();

	virtual void BeginPlay() override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* SpawnerText;

	UPROPERTY(EditAnywhere, Category = "Hazard Spawner")
	bool bSpawnOnBeginPlay;

	UPROPERTY(EditAnywhere, Category = "Hazard Spawner")
	bool bSpawnMines;

	UPROPERTY(EditAnywhere, Category = "Hazard Spawner")
	bool bSpawnFireZones;

	UPROPERTY(EditAnywhere, Category = "Hazard Spawner")
	bool bSpawnTurrets;

	UPROPERTY(EditAnywhere, Category = "Hazard Spawner")
	float HazardScale;

	void SpawnHazards();
	FVector ToWorld(const FVector& LocalLocation) const;
};
