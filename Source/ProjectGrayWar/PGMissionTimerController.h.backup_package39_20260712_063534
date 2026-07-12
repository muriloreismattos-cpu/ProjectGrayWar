#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGMissionTimerController.generated.h"

class UPointLightComponent;
class USceneComponent;
class UTextRenderComponent;
class APGExtractionZone;
class APGObjectiveZone;
class APGSecondaryObjectiveZone;
class APGCharacter;

UCLASS()
class PROJECTGRAYWAR_API APGMissionTimerController : public AActor
{
	GENERATED_BODY()

public:

	APGMissionTimerController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* TimerLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* TimerText;

	UPROPERTY(EditAnywhere, Category = "Mission Timer")
	FString TimerName;

	UPROPERTY(EditAnywhere, Category = "Mission Timer")
	float RefreshInterval;

	UPROPERTY(EditAnywhere, Category = "Mission Timer")
	bool bAwardCompletionTimeBonus;

	UPROPERTY(EditAnywhere, Category = "Mission Timer")
	int32 TimeBonusBaseScore;

	UPROPERTY(EditAnywhere, Category = "Mission Timer")
	int32 TimeBonusMinimumScore;

	UPROPERTY(EditAnywhere, Category = "Mission Timer")
	float TimeBonusDecayPerSecond;

	UPROPERTY(EditAnywhere, Category = "Mission Timer")
	bool bShowDebugText;

	float MissionStartTime;
	float NextRefreshTime;
	float MissionCompletedTime;

	bool bMissionCompleted;
	bool bTimeBonusAwarded;

	FString CachedStatusLine;
	FString CachedTimerLine;
	FString CachedBonusLine;

	UPROPERTY()
	TArray<APGObjectiveZone*> CachedObjectives;

	UPROPERTY()
	TArray<APGExtractionZone*> CachedExtractions;

	UPROPERTY()
	TArray<APGSecondaryObjectiveZone*> CachedSecondaries;

	void CacheMissionActors();
	void UpdateMissionTimer();
	void CheckMissionCompletion();
	void AwardTimeBonus();
	void UpdateTimerVisual(float DeltaTime);
	void UpdateTimerText();

	float GetMissionElapsedSeconds() const;
	int32 CalculateTimeBonus() const;
	FString FormatTime(float TimeSeconds) const;

	int32 GetCompletedObjectiveCount() const;
	int32 GetTotalObjectiveCount() const;
	int32 GetCompletedSecondaryCount() const;
	int32 GetTotalSecondaryCount() const;
	bool IsAnyExtractionComplete() const;
	APGCharacter* GetPlayerCharacter() const;
};
