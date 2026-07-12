#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGMissionDirector.generated.h"

class UTextRenderComponent;
class APGObjectiveZone;
class APGExtractionZone;

UCLASS()
class PROJECTGRAYWAR_API APGMissionDirector : public AActor
{
	GENERATED_BODY()

public:

	APGMissionDirector();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* MissionText;

	UPROPERTY(EditAnywhere, Category = "Mission Director")
	FString MissionName;

	UPROPERTY(EditAnywhere, Category = "Mission Director")
	bool bRequireAllObjectivesForComplete;

	UPROPERTY(EditAnywhere, Category = "Mission Director")
	bool bShowMissionText;

	UPROPERTY(EditAnywhere, Category = "Mission Director")
	float RefreshInterval;

	float LastRefreshTime;
	bool bMissionComplete;

	TArray<TWeakObjectPtr<APGObjectiveZone>> ObjectiveZones;
	TArray<TWeakObjectPtr<APGExtractionZone>> ExtractionZones;

	void CacheMissionActors();
	void UpdateMissionState();
	void UpdateMissionText();

	int32 GetObjectiveCount() const;
	int32 GetCapturedObjectiveCount() const;
	int32 GetExtractionCount() const;
	int32 GetCompletedExtractionCount() const;
	bool AreObjectivesComplete() const;
};
