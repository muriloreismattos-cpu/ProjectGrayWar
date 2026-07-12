#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

#include "PGAdvancedWaveSpawner.generated.h"

class UTextRenderComponent;
class APGCharacter;
class APGEnemyBot;
class APGEnemySpawnPoint;
class APGRusherEnemyBot;
class APGHeavyEnemyBot;
class APGMarksmanEnemyBot;
class APGShotgunEnemyBot;
class APGEliteEnemyBot;

UCLASS()
class PROJECTGRAYWAR_API APGAdvancedWaveSpawner : public AActor
{
	GENERATED_BODY()

public:

	APGAdvancedWaveSpawner();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* StatusText;

	UPROPERTY(EditAnywhere, Category = "Enemy Classes")
	TSubclassOf<APGEnemyBot> RifleBotClass;

	UPROPERTY(EditAnywhere, Category = "Enemy Classes")
	TSubclassOf<APGEnemyBot> RusherBotClass;

	UPROPERTY(EditAnywhere, Category = "Enemy Classes")
	TSubclassOf<APGEnemyBot> HeavyBotClass;

	UPROPERTY(EditAnywhere, Category = "Enemy Classes")
	TSubclassOf<APGEnemyBot> MarksmanBotClass;

	UPROPERTY(EditAnywhere, Category = "Enemy Classes")
	TSubclassOf<APGEnemyBot> ShotgunBotClass;

	UPROPERTY(EditAnywhere, Category = "Enemy Classes")
	TSubclassOf<APGEnemyBot> EliteBotClass;

	UPROPERTY(EditAnywhere, Category = "Advanced Waves")
	bool bAutoStart;

	UPROPERTY(EditAnywhere, Category = "Advanced Waves")
	int32 StartingWave;

	UPROPERTY(EditAnywhere, Category = "Advanced Waves")
	int32 EnemiesInFirstWave;

	UPROPERTY(EditAnywhere, Category = "Advanced Waves")
	int32 ExtraEnemiesPerWave;

	UPROPERTY(EditAnywhere, Category = "Advanced Waves")
	int32 MaxEnemiesPerWave;

	UPROPERTY(EditAnywhere, Category = "Advanced Waves")
	float SpawnRadius;

	UPROPERTY(EditAnywhere, Category = "Advanced Waves")
	float TimeBetweenWaves;

	UPROPERTY(EditAnywhere, Category = "Advanced Waves")
	float FirstWaveDelay;

	UPROPERTY(EditAnywhere, Category = "Advanced Waves")
	bool bUseSpawnPointsInLevel;

	UPROPERTY(EditAnywhere, Category = "Advanced Waves")
	bool bShowDebugSpawn;

	UPROPERTY(EditAnywhere, Category = "Advanced Rewards")
	int32 WaveClearScoreReward;

	UPROPERTY(EditAnywhere, Category = "Advanced Rewards")
	int32 WaveClearAmmoReward;

	UPROPERTY(EditAnywhere, Category = "Advanced Rewards")
	int32 WaveClearFragReward;

	UPROPERTY(EditAnywhere, Category = "Advanced Rewards")
	float WaveClearHealthReward;

	UPROPERTY(EditAnywhere, Category = "Advanced Rewards")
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
	TSubclassOf<APGEnemyBot> ChooseEnemyClassForIndex(int32 Index) const;
	void CheckWaveState();
	void GiveWaveClearReward();
	void ClearInvalidEnemies();
	void DestroyOldWaveEnemies();
	FVector GetSpawnLocationForIndex(int32 Index, int32 TotalCount) const;
	FString GetWaveCompositionLabel() const;
	void UpdateStatusText();
};
