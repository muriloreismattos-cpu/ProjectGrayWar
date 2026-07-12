#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGBattlefieldEventDirector.generated.h"

class UPointLightComponent;
class USceneComponent;
class UTextRenderComponent;

class APGExtractionZone;
class APGObjectiveZone;

UENUM(BlueprintType)
enum class EPGBattlefieldEventPhase : uint8
{
	ObjectivePhase UMETA(DisplayName = "Objective Phase"),
	ExtractionPhase UMETA(DisplayName = "Extraction Phase"),
	MissionComplete UMETA(DisplayName = "Mission Complete")
};

UCLASS()
class PROJECTGRAYWAR_API APGBattlefieldEventDirector : public AActor
{
	GENERATED_BODY()

public:

	APGBattlefieldEventDirector();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* EventLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* EventText;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events")
	bool bEnableBattlefieldEvents;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events")
	bool bStopAfterMissionComplete;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events")
	bool bShowText;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events")
	bool bLogEvents;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events")
	float InitialDelaySeconds;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events")
	float ScanInterval;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events")
	float ObjectiveEventCooldown;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events")
	float ExtractionEventCooldown;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events")
	int32 MaxTotalEvents;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events")
	int32 MaxArtilleryEvents;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events")
	int32 MaxSmokeEvents;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events")
	int32 MaxMineEvents;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events")
	int32 MaxFireEvents;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events")
	float EventRadiusAroundTarget;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events")
	float EventZOffset;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events")
	bool bPreferPlayerForwardEvents;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events|Classes")
	TSubclassOf<AActor> ArtilleryStrikeClass;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events|Classes")
	TSubclassOf<AActor> SmokeScreenClass;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events|Classes")
	TSubclassOf<AActor> MineTrapClass;

	UPROPERTY(EditAnywhere, Category = "Battlefield Events|Classes")
	TSubclassOf<AActor> FireDamageZoneClass;

	float MissionStartTime;
	float NextScanTime;
	float LastEventTime;

	int32 TotalEventsSpawned;
	int32 ArtilleryEventsSpawned;
	int32 SmokeEventsSpawned;
	int32 MineEventsSpawned;
	int32 FireEventsSpawned;

	EPGBattlefieldEventPhase CurrentPhase;

	FString CurrentStateText;
	FString LastEventText;

	UPROPERTY()
	TArray<APGObjectiveZone*> CachedObjectives;

	UPROPERTY()
	TArray<APGExtractionZone*> CachedExtractions;

	void CacheMissionActors();
	void EvaluateBattlefieldEvents();
	void SpawnNextBattlefieldEvent();

	void SpawnArtilleryEvent(const FVector& EventLocation);
	void SpawnSmokeEvent(const FVector& EventLocation);
	void SpawnMineEvent(const FVector& EventLocation);
	void SpawnFireEvent(const FVector& EventLocation);

	void UpdatePhase();
	void UpdateEventVisual(float DeltaTime);
	void UpdateEventText();

	bool IsAnyObjectiveCaptured() const;
	bool IsAnyExtractionUnlocked() const;
	bool IsAnyExtractionComplete() const;

	float GetCurrentCooldown() const;
	FVector GetEventTargetLocation() const;
	FVector BuildEventLocation(int32 EventIndex) const;

	AActor* GetPlayerActor() const;
};
