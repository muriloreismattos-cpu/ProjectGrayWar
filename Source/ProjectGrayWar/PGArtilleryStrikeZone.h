#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

#include "PGArtilleryStrikeZone.generated.h"

class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGArtilleryStrikeZone : public AActor
{
	GENERATED_BODY()

public:

	APGArtilleryStrikeZone();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UBoxComponent* StrikeArea;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* ImpactMarkerMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* WarningLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* StrikeText;

	UPROPERTY(EditAnywhere, Category = "Artillery")
	bool bAutoStart;

	UPROPERTY(EditAnywhere, Category = "Artillery")
	float FirstStrikeDelay;

	UPROPERTY(EditAnywhere, Category = "Artillery")
	float MinTimeBetweenStrikes;

	UPROPERTY(EditAnywhere, Category = "Artillery")
	float MaxTimeBetweenStrikes;

	UPROPERTY(EditAnywhere, Category = "Artillery")
	float WarningTime;

	UPROPERTY(EditAnywhere, Category = "Artillery")
	float ExplosionRadius;

	UPROPERTY(EditAnywhere, Category = "Artillery")
	float ExplosionDamage;

	UPROPERTY(EditAnywhere, Category = "Artillery")
	float MinimumExplosionDamage;

	UPROPERTY(EditAnywhere, Category = "Artillery")
	float MarkerHeightOffset;

	UPROPERTY(EditAnywhere, Category = "Artillery")
	bool bShowDebugExplosion;

	UPROPERTY(EditAnywhere, Category = "Artillery")
	bool bDamageEnemies;

	bool bWarningActive;
	bool bStrikeSystemActive;
	float WarningStartedTime;
	FVector CurrentImpactLocation;

	FTimerHandle StrikeWarningTimerHandle;
	FTimerHandle StrikeDetonationTimerHandle;

	void ScheduleNextStrike(float DelayOverride = -1.0f);
	void StartStrikeWarning();
	void DetonateStrike();
	void ApplyExplosionDamage();
	FVector GetRandomImpactLocation() const;
	void SetWarningVisual(bool bVisible);
	void UpdateWarningVisual(float DeltaTime);
	void UpdateStrikeText();
};
