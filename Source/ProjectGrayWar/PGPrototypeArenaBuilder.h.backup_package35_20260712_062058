#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGPrototypeArenaBuilder.generated.h"

class UStaticMesh;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGPrototypeArenaBuilder : public AActor
{
	GENERATED_BODY()

public:

	APGPrototypeArenaBuilder();

	virtual void BeginPlay() override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* BuilderText;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bBuildOnBeginPlay;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bPreventDuplicateArenaBuilders;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnBlockout;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnMissionActors;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnEnemySystem;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnExplosiveBarrels;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnPickups;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnMissionDirector;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnAtmosphereDecorator;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnBattlefieldHazards;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnBattlefieldProps;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnGuideBeacons;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnArtilleryStrikeZone;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnSmokeScreens;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnIntelObjectives;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bShowDebugLabels;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	float ArenaScale;

	UPROPERTY()
	UStaticMesh* CubeMesh;

	bool bHasBuilt;

	void BuildArena();
	bool ShouldSkipBecauseAnotherBuilderExists() const;

	void BuildBlockout();
	void BuildMissionActors();
	void BuildEnemySystem();
	void BuildExplosivesAndPickups();
	void BuildDirectorAtmosphereAndHazards();

	AActor* SpawnBlock(const FString& Name, const FVector& LocalLocation, const FVector& Scale);
	void SpawnLabel(const FString& Label, const FVector& LocalLocation, float WorldSize = 32.0f);
	FVector ToWorld(const FVector& LocalLocation) const;
	FRotator GetYawRotation(float YawDegrees) const;
};
