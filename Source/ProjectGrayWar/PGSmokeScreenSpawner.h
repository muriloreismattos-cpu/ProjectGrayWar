#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGSmokeScreenSpawner.generated.h"

class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGSmokeScreenSpawner : public AActor
{
	GENERATED_BODY()

public:

	APGSmokeScreenSpawner();

	virtual void BeginPlay() override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* SpawnerText;

	UPROPERTY(EditAnywhere, Category = "Smoke Spawner")
	bool bSpawnOnBeginPlay;

	UPROPERTY(EditAnywhere, Category = "Smoke Spawner")
	bool bSpawnObjectiveSmoke;

	UPROPERTY(EditAnywhere, Category = "Smoke Spawner")
	bool bSpawnRouteSmoke;

	UPROPERTY(EditAnywhere, Category = "Smoke Spawner")
	bool bSpawnFlankSmoke;

	UPROPERTY(EditAnywhere, Category = "Smoke Spawner")
	float SmokeScale;

	void SpawnSmokeScreens();
	void SpawnSmoke(const FVector& LocalLocation, const FRotator& LocalRotation, const FString& Label);
	FVector ToWorld(const FVector& LocalLocation) const;
	FRotator ToWorldRotation(const FRotator& LocalRotation) const;
};
