#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGCombatIntensityDirector.generated.h"

class UPointLightComponent;
class UTextRenderComponent;
class APGEnemyBot;

UCLASS()
class PROJECTGRAYWAR_API APGCombatIntensityDirector : public AActor
{
	GENERATED_BODY()

public:

	APGCombatIntensityDirector();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* IntensityLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* IntensityText;

	UPROPERTY(EditAnywhere, Category = "Combat Intensity")
	bool bEnableCombatScan;

	UPROPERTY(EditAnywhere, Category = "Combat Intensity")
	float ScanInterval;

	UPROPERTY(EditAnywhere, Category = "Combat Intensity")
	float CriticalEnemyDistance;

	UPROPERTY(EditAnywhere, Category = "Combat Intensity")
	int32 LowThreatEnemyCount;

	UPROPERTY(EditAnywhere, Category = "Combat Intensity")
	int32 HighThreatEnemyCount;

	UPROPERTY(EditAnywhere, Category = "Combat Intensity")
	bool bShowText;

	UPROPERTY(EditAnywhere, Category = "Combat Intensity")
	bool bLogThreatChanges;

	float NextScanTime;

	int32 AliveEnemyCount;
	int32 NearbyEnemyCount;
	float ClosestEnemyDistance;

	FString ThreatState;
	FString PreviousThreatState;

	void ScanCombatState();
	void UpdateThreatState();
	void UpdateIntensityVisual(float DeltaTime);
	void UpdateIntensityText();

	AActor* GetPlayerActor() const;
};
