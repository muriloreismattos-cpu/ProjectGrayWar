#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGWarRadioController.generated.h"

class UPointLightComponent;
class UTextRenderComponent;
class APGObjectiveZone;
class APGExtractionZone;
class APGSecondaryObjectiveZone;

UCLASS()
class PROJECTGRAYWAR_API APGWarRadioController : public AActor
{
	GENERATED_BODY()

public:

	APGWarRadioController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* RadioLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* RadioText;

	UPROPERTY(EditAnywhere, Category = "War Radio")
	FString RadioName;

	UPROPERTY(EditAnywhere, Category = "War Radio")
	float StatusRefreshInterval;

	UPROPERTY(EditAnywhere, Category = "War Radio")
	float BarkIntervalMin;

	UPROPERTY(EditAnywhere, Category = "War Radio")
	float BarkIntervalMax;

	UPROPERTY(EditAnywhere, Category = "War Radio")
	bool bShowDebugText;

	UPROPERTY(EditAnywhere, Category = "War Radio")
	bool bLogRadioMessages;

	UPROPERTY(EditAnywhere, Category = "War Radio")
	bool bCacheActorsOnBeginPlay;

	float NextStatusRefreshTime;
	float NextBarkTime;
	float LastMessageTime;

	FString CurrentStatusLine;
	FString CurrentBarkLine;

	UPROPERTY()
	TArray<APGObjectiveZone*> CachedObjectives;

	UPROPERTY()
	TArray<APGExtractionZone*> CachedExtractions;

	UPROPERTY()
	TArray<APGSecondaryObjectiveZone*> CachedSecondaryObjectives;

	void CacheMissionActors();
	void UpdateMissionStatus();
	void UpdateBark();
	void UpdateRadioVisual(float DeltaTime);
	void UpdateRadioText();

	int32 GetCompletedObjectiveCount() const;
	int32 GetTotalObjectiveCount() const;
	int32 GetCompletedSecondaryCount() const;
	int32 GetTotalSecondaryCount() const;
	bool IsAnyExtractionUnlocked() const;
	bool IsAnyExtractionComplete() const;

	FString PickCombatBark() const;
};
