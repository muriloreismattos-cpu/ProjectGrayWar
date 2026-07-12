#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

#include "PGEnemyWaveSpawner.generated.h"

class UTextRenderComponent;
class APGEnemyBot;
class APGEnemySpawnPoint;

UCLASS()
class PROJECTGRAYWAR_API APGEnemyWaveSpawner : public AActor
{
	GENERATED_BODY()

public:

	APGEnemyWaveSpawner();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* StatusText;

	UPROPERTY(EditAnywhere, Category = "Wave Spawner")
	TSubclassOf<APGEnemyBot> EnemyBotClass;

	UPROPERTY(EditAnywhere, Category = "Wave Spawner")
	bool bAutoStart;

	UPROPERTY(EditAnywhere, Category = "Wave Spawner")
	int32 StartingWave;

	UPROPERTY(EditAnywhere, Category = "Wave Spawner")
	int32 EnemiesInFirstWave;

	UPROPERTY(EditAnywhere, Category = "Wave Spawner")
	int32 ExtraEnemiesPerWave;

	UPROPERTY(EditAnywhere, Category = "Wave Spawner")
	int32 MaxEnemiesPerWave;

	UPROPERTY(EditAnywhere, Category = "Wave Spawner")
	float SpawnRadius;

	UPROPERTY(EditAnywhere, Category = "Wave Spawner")
	float TimeBetweenWaves;

	UPROPERTY(EditAnywhere, Category = "Wave Spawner")
	float FirstWaveDelay;

	UPROPERTY(EditAnywhere, Category = "Wave Spawner")
	bool bUseSpawnPointsInLevel;

	UPROPERTY(EditAnywhere, Category = "Wave Spawner")
	bool bShowDebugSpawn;

	UPROPERTY(EditAnywhere, Category = "Wave Rewards")
	int32 WaveClearScoreReward;

	UPROPERTY(EditAnywhere, Category = "Wave Rewards")
	int32 WaveClearAmmoReward;

	UPROPERTY(EditAnywhere, Category = "Wave Rewards")
	int32 WaveClearFragReward;

	UPROPERTY(EditAnywhere, Category = "Wave Rewards")
	float WaveClearHealthReward;

	UPROPERTY(EditAnywhere, Category = "Wave Rewards")
	float WaveClearArmorReward;

	int32 CurrentWave;
	bool bWaveActive;
	bool bWaitingForNextWave;

	TArray<APGEnemyBot*> SpawnedEnemies;
	TArray<APGEnemySpawnPoint*> CachedSpawnPoints;

	FTimerHandle NextWaveTimerHandle;

	void CacheSpawnPoints();
	void StartNextWave();
	void SpawnWave(int32 EnemyCount);
	void CheckWaveState();
	void GiveWaveClearReward();
	void ClearInvalidEnemies();
	void DestroyOldWaveEnemies();
	FVector GetSpawnLocationForIndex(int32 Index, int32 TotalCount) const;
	void UpdateStatusText();
};
