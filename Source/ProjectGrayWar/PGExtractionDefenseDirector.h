#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

#include "PGExtractionDefenseDirector.generated.h"

class UPointLightComponent;
class USceneComponent;
class UTextRenderComponent;
class APGEnemyBot;
class APGEnemySpawnPoint;
class APGObjectiveZone;
class APGExtractionZone;

UCLASS()
class PROJECTGRAYWAR_API APGExtractionDefenseDirector : public AActor
{
	GENERATED_BODY()

public:

	APGExtractionDefenseDirector();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* DefenseLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* DefenseText;

	UPROPERTY(EditAnywhere, Category = "Extraction Defense")
	bool bEnableExtractionDefense;

	UPROPERTY(EditAnywhere, Category = "Extraction Defense")
	bool bSpawnOnlyOnce;

	UPROPERTY(EditAnywhere, Category = "Extraction Defense")
	float CheckInterval;

	UPROPERTY(EditAnywhere, Category = "Extraction Defense")
	float DefenseDelayAfterExtractionUnlock;

	UPROPERTY(EditAnywhere, Category = "Extraction Defense")
	int32 DefenseEnemyCount;

	UPROPERTY(EditAnywhere, Category = "Extraction Defense")
	float FallbackSpawnRadius;

	UPROPERTY(EditAnywhere, Category = "Extraction Defense")
	bool bUseEnemySpawnPoints;

	UPROPERTY(EditAnywhere, Category = "Extraction Defense")
	bool bPreferSpawnPointsFarFromExtraction;

	UPROPERTY(EditAnywhere, Category = "Extraction Defense")
	float MinimumDistanceFromExtraction;

	UPROPERTY(EditAnywhere, Category = "Extraction Defense|Classes")
	TSubclassOf<APGEnemyBot> RifleEnemyClass;

	UPROPERTY(EditAnywhere, Category = "Extraction Defense|Classes")
	TSubclassOf<APGEnemyBot> RusherEnemyClass;

	UPROPERTY(EditAnywhere, Category = "Extraction Defense|Classes")
	TSubclassOf<APGEnemyBot> ShotgunEnemyClass;

	UPROPERTY(EditAnywhere, Category = "Extraction Defense|Classes")
	TSubclassOf<APGEnemyBot> HeavyEnemyClass;

	UPROPERTY(EditAnywhere, Category = "Extraction Defense|Classes")
	TSubclassOf<APGEnemyBot> EliteEnemyClass;

	bool bDefenseScheduled;
	bool bDefenseSpawned;
	float NextCheckTime;

	FTimerHandle DefenseSpawnTimerHandle;

	UPROPERTY()
	TArray<APGObjectiveZone*> CachedObjectives;

	UPROPERTY()
	TArray<APGExtractionZone*> CachedExtractions;

	UPROPERTY()
	TArray<APGEnemySpawnPoint*> CachedSpawnPoints;

	void CacheActors();
	void CheckDefenseTrigger();
	void ScheduleDefense();
	void SpawnDefenseWave();
	void UpdateDefenseVisual(float DeltaTime);
	void UpdateDefenseText();

	bool IsExtractionDefenseUnlocked() const;
	bool IsMissionAlreadyExtracted() const;
	FVector GetExtractionLocation() const;
	FVector GetDefenseSpawnLocationForIndex(int32 Index) const;
	TSubclassOf<APGEnemyBot> ChooseDefenseEnemyClass(int32 Index) const;
};
