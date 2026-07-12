#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGWarzoneGuideSpawner.generated.h"

class UTextRenderComponent;
class APGNavigationBeacon;

UCLASS()
class PROJECTGRAYWAR_API APGWarzoneGuideSpawner : public AActor
{
	GENERATED_BODY()

public:

	APGWarzoneGuideSpawner();

	virtual void BeginPlay() override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* GuideText;

	UPROPERTY(EditAnywhere, Category = "Guide")
	bool bSpawnOnBeginPlay;

	UPROPERTY(EditAnywhere, Category = "Guide")
	bool bSpawnStartBeacon;

	UPROPERTY(EditAnywhere, Category = "Guide")
	bool bSpawnResupplyBeacon;

	UPROPERTY(EditAnywhere, Category = "Guide")
	bool bSpawnObjectiveBeacon;

	UPROPERTY(EditAnywhere, Category = "Guide")
	bool bSpawnExtractionBeacon;

	UPROPERTY(EditAnywhere, Category = "Guide")
	bool bSpawnHazardBeacons;

	UPROPERTY(EditAnywhere, Category = "Guide")
	bool bSpawnEnemyDirectionBeacons;

	UPROPERTY(EditAnywhere, Category = "Guide")
	float GuideScale;

	void SpawnGuideBeacons();
	APGNavigationBeacon* SpawnBeacon(
		const FString& MainLabel,
		const FString& SubLabel,
		const FVector& LocalLocation,
		const FLinearColor& LightColor
	);

	FVector ToWorld(const FVector& LocalLocation) const;
};
