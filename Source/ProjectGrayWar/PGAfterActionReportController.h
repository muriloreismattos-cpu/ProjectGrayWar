#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGAfterActionReportController.generated.h"

class UPointLightComponent;
class UTextRenderComponent;
class APGExtractionZone;
class APGObjectiveZone;
class APGSecondaryObjectiveZone;

UCLASS()
class PROJECTGRAYWAR_API APGAfterActionReportController : public AActor
{
	GENERATED_BODY()

public:

	APGAfterActionReportController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* ReportLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* ReportText;

	UPROPERTY(EditAnywhere, Category = "After Action")
	FString ReportName;

	UPROPERTY(EditAnywhere, Category = "After Action")
	float RefreshInterval;

	UPROPERTY(EditAnywhere, Category = "After Action")
	bool bShowWhileMissionActive;

	UPROPERTY(EditAnywhere, Category = "After Action")
	bool bLogFinalReport;

	UPROPERTY(EditAnywhere, Category = "After Action")
	float ExcellentTimeSeconds;

	UPROPERTY(EditAnywhere, Category = "After Action")
	float GoodTimeSeconds;

	UPROPERTY(EditAnywhere, Category = "After Action")
	float StandardTimeSeconds;

	float MissionStartTime;
	float MissionCompletedTime;
	float NextRefreshTime;

	bool bMissionComplete;
	bool bFinalReportLogged;

	FString CachedReportLine;
	FString CachedRankLine;
	FString CachedDetailLine;

	UPROPERTY()
	TArray<APGObjectiveZone*> CachedObjectives;

	UPROPERTY()
	TArray<APGExtractionZone*> CachedExtractions;

	UPROPERTY()
	TArray<APGSecondaryObjectiveZone*> CachedSecondaries;

	void CacheMissionActors();
	void UpdateReport();
	void UpdateReportVisual(float DeltaTime);
	void UpdateReportText();

	float GetElapsedSeconds() const;
	FString FormatTime(float TimeSeconds) const;
	FString CalculateRank(float CompletionTime, int32 CompletedSecondaries, int32 TotalSecondaries) const;

	int32 GetCompletedObjectiveCount() const;
	int32 GetTotalObjectiveCount() const;
	int32 GetCompletedSecondaryCount() const;
	int32 GetTotalSecondaryCount() const;
	bool IsAnyExtractionComplete() const;
};
