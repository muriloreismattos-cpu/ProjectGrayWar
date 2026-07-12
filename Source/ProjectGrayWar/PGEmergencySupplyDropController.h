#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

#include "PGEmergencySupplyDropController.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class APGCombatPickup;
class APGExtractionZone;
class APGObjectiveZone;

UCLASS()
class PROJECTGRAYWAR_API APGEmergencySupplyDropController : public AActor
{
	GENERATED_BODY()

public:

	APGEmergencySupplyDropController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* DropMarkerMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* DropLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* DropText;

	UPROPERTY(EditAnywhere, Category = "Emergency Supply Drop")
	bool bEnableSupplyDrop;

	UPROPERTY(EditAnywhere, Category = "Emergency Supply Drop")
	bool bDropOnObjectiveCaptured;

	UPROPERTY(EditAnywhere, Category = "Emergency Supply Drop")
	bool bDropOnExtractionUnlocked;

	UPROPERTY(EditAnywhere, Category = "Emergency Supply Drop")
	bool bOnlyDropOnce;

	UPROPERTY(EditAnywhere, Category = "Emergency Supply Drop")
	float CheckInterval;

	UPROPERTY(EditAnywhere, Category = "Emergency Supply Drop")
	float DropDelaySeconds;

	UPROPERTY(EditAnywhere, Category = "Emergency Supply Drop")
	int32 NumberOfPickups;

	UPROPERTY(EditAnywhere, Category = "Emergency Supply Drop")
	float DropRadius;

	UPROPERTY(EditAnywhere, Category = "Emergency Supply Drop")
	float DropHeightOffset;

	UPROPERTY(EditAnywhere, Category = "Emergency Supply Drop")
	bool bPreferExtractionLocation;

	UPROPERTY(EditAnywhere, Category = "Emergency Supply Drop")
	bool bShowText;

	UPROPERTY(EditAnywhere, Category = "Emergency Supply Drop")
	TSubclassOf<APGCombatPickup> CombatPickupClass;

	bool bDropScheduled;
	bool bDropSpawned;
	float NextCheckTime;

	FTimerHandle SupplyDropTimerHandle;

	UPROPERTY()
	TArray<APGObjectiveZone*> CachedObjectives;

	UPROPERTY()
	TArray<APGExtractionZone*> CachedExtractions;

	UPROPERTY()
	TArray<APGCombatPickup*> SpawnedPickups;

	void CacheMissionActors();
	void CheckSupplyDropTrigger();
	void ScheduleSupplyDrop();
	void SpawnSupplyDrop();
	void UpdateSupplyDropVisual(float DeltaTime);
	void UpdateSupplyDropText();

	bool IsAnyObjectiveCaptured() const;
	bool IsAnyExtractionUnlocked() const;
	FVector GetDropCenterLocation() const;
	FVector GetDropLocationForIndex(int32 Index) const;
};
