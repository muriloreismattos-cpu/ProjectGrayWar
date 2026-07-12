#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGTacticalCompassController.generated.h"

class UPointLightComponent;
class UTextRenderComponent;
class APGExtractionZone;
class APGObjectiveZone;
class APGSecondaryObjectiveZone;

UCLASS()
class PROJECTGRAYWAR_API APGTacticalCompassController : public AActor
{
	GENERATED_BODY()

public:

	APGTacticalCompassController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* CompassLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* CompassText;

	UPROPERTY(EditAnywhere, Category = "Tactical Compass")
	bool bEnableCompass;

	UPROPERTY(EditAnywhere, Category = "Tactical Compass")
	bool bFollowPlayer;

	UPROPERTY(EditAnywhere, Category = "Tactical Compass")
	float FollowDistance;

	UPROPERTY(EditAnywhere, Category = "Tactical Compass")
	float FollowHeight;

	UPROPERTY(EditAnywhere, Category = "Tactical Compass")
	float RefreshInterval;

	UPROPERTY(EditAnywhere, Category = "Tactical Compass")
	bool bShowSecondaryProgress;

	UPROPERTY(EditAnywhere, Category = "Tactical Compass")
	bool bShowDistance;

	UPROPERTY(EditAnywhere, Category = "Tactical Compass")
	bool bShowWorldDirection;

	UPROPERTY(EditAnywhere, Category = "Tactical Compass")
	bool bShowText;

	float NextRefreshTime;
	float PulseSeed;

	FString CurrentTaskLine;
	FString CurrentTargetLine;
	FString CurrentDistanceLine;
	FString CurrentSecondaryLine;

	FVector CurrentTargetLocation;
	bool bHasCurrentTarget;
	bool bMissionComplete;
	bool bTargetIsExtraction;

	UPROPERTY()
	TArray<APGObjectiveZone*> CachedObjectives;

	UPROPERTY()
	TArray<APGExtractionZone*> CachedExtractions;

	UPROPERTY()
	TArray<APGSecondaryObjectiveZone*> CachedSecondaries;

	void CacheMissionActors();
	void UpdateMissionCompass();
	void UpdateCompassTransform(float DeltaTime);
	void UpdateCompassVisual(float DeltaTime);
	void UpdateCompassText();

	AActor* GetPlayerActor() const;
	APGObjectiveZone* GetPrimaryObjective() const;
	APGExtractionZone* GetPrimaryExtraction() const;

	bool IsPrimaryObjectiveCaptured() const;
	bool IsExtractionUnlocked() const;
	bool IsExtractionComplete() const;
	int32 GetCompletedSecondaryCount() const;
	int32 GetTotalSecondaryCount() const;

	FString BuildDirectionString(const FVector& FromLocation, const FVector& ToLocation) const;
};
