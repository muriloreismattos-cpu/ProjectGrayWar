#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGDynamicCombatDirector.generated.h"

class UPointLightComponent;
class USceneComponent;
class UTextRenderComponent;

class APGEnemyBot;
class APGEnemySpawnPoint;
class APGExtractionZone;
class APGObjectiveZone;

UCLASS()
class PROJECTGRAYWAR_API APGDynamicCombatDirector : public AActor
{
	GENERATED_BODY()

public:

	APGDynamicCombatDirector();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* DirectorLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* DirectorText;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	bool bEnableDynamicCombat;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	bool bStopAfterExtractionComplete;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	bool bUseEnemySpawnPoints;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	bool bPreferSpawnFarFromPlayer;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	bool bShowText;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	bool bLogDirectorEvents;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	float InitialDelaySeconds;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	float ScanInterval;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	float ObjectiveReinforcementCooldown;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	float ExtractionReinforcementCooldown;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	float MinimumSpawnDistanceFromPlayer;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	float FallbackSpawnRadius;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	float NearbyEnemyDistance;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	int32 ObjectiveMinimumAliveEnemies;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	int32 ExtractionMinimumAliveEnemies;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	int32 MaxAliveEnemiesObjectivePhase;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	int32 MaxAliveEnemiesExtractionPhase;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	int32 ObjectiveBatchSize;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	int32 ExtractionBatchSize;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat")
	int32 MaxDynamicEnemiesTotal;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat|Classes")
	TSubclassOf<APGEnemyBot> RifleEnemyClass;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat|Classes")
	TSubclassOf<APGEnemyBot> RusherEnemyClass;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat|Classes")
	TSubclassOf<APGEnemyBot> MarksmanEnemyClass;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat|Classes")
	TSubclassOf<APGEnemyBot> ShotgunEnemyClass;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat|Classes")
	TSubclassOf<APGEnemyBot> HeavyEnemyClass;

	UPROPERTY(EditAnywhere, Category = "Dynamic Combat|Classes")
	TSubclassOf<APGEnemyBot> EliteEnemyClass;

	float MissionStartTime;
	float LastReinforcementTime;
	float NextScanTime;

	int32 AliveEnemyCount;
	int32 NearbyEnemyCount;
	int32 TotalDynamicEnemiesSpawned;

	bool bExtractionPhase;
	bool bMissionComplete;

	FString CurrentDirectorState;
	FString LastSpawnSummary;

	UPROPERTY()
	TArray<APGObjectiveZone*> CachedObjectives;

	UPROPERTY()
	TArray<APGExtractionZone*> CachedExtractions;

	UPROPERTY()
	TArray<APGEnemySpawnPoint*> CachedSpawnPoints;

	void CacheMissionActors();
	void ScanCombatState();
	void EvaluateDynamicPressure();
	void SpawnDynamicSquad(int32 RequestedCount);

	void UpdateDirectorVisual(float DeltaTime);
	void UpdateDirectorText();

	bool IsAnyObjectiveCaptured() const;
	bool IsAnyExtractionUnlocked() const;
	bool IsAnyExtractionComplete() const;

	int32 GetTargetMinimumAliveEnemies() const;
	int32 GetTargetMaximumAliveEnemies() const;
	int32 GetCurrentBatchSize() const;
	float GetCurrentCooldown() const;

	FVector GetSpawnLocationForIndex(int32 Index) const;
	TSubclassOf<APGEnemyBot> ChooseEnemyClassForDynamicSpawn(int32 Index) const;

	AActor* GetPlayerActor() const;
};
