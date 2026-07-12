#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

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
	bool bSpawnDestructibleCover;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnMissionDirector;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnWarRadioController;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnMissionTimerController;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnAfterActionReportController;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnExtractionDefenseDirector;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnExtractionSignalController;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnObjectiveSignalController;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnSecondaryObjectiveSignalController;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnEmergencySupplyDropController;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnCombatIntensityDirector;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnTacticalCompassController;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnDynamicCombatDirector;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bSpawnBattlefieldEventDirector;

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

	UPROPERTY(EditAnywhere, Category = "Arena Builder|Player Start")
	bool bMovePlayerToArenaStart;

	UPROPERTY(EditAnywhere, Category = "Arena Builder|Player Start")
	FVector PlayerStartLocalLocation;

	UPROPERTY(EditAnywhere, Category = "Arena Builder|Player Start")
	float PlayerStartYaw;

	UPROPERTY(EditAnywhere, Category = "Arena Builder|Player Start")
	int32 MaxPlayerStartMoveAttempts;

	UPROPERTY(EditAnywhere, Category = "Arena Builder|Player Start")
	float PlayerStartMoveRetryDelay;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	bool bShowDebugLabels;

	UPROPERTY(EditAnywhere, Category = "Arena Builder")
	float ArenaScale;

	UPROPERTY()
	UStaticMesh* CubeMesh;

	bool bHasBuilt;

	FTimerHandle PlayerStartMoveTimerHandle;
	int32 CurrentPlayerStartMoveAttempts;

	void BuildArena();
	bool ShouldSkipBecauseAnotherBuilderExists() const;

	void BuildBlockout();
	void BuildDestructibleCover();
	void BuildMissionActors();
	void BuildEnemySystem();
	void BuildExplosivesAndPickups();
	void BuildDirectorAtmosphereAndHazards();
	void TryMovePlayerToArenaStart();

	AActor* SpawnBlock(const FString& Name, const FVector& LocalLocation, const FVector& Scale);
	void SpawnLabel(const FString& Label, const FVector& LocalLocation, float WorldSize = 32.0f);
	FVector ToWorld(const FVector& LocalLocation) const;
	FRotator GetYawRotation(float YawDegrees) const;
};
