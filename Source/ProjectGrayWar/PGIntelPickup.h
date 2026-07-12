#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGIntelPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UPointLightComponent;
class APGCharacter;

UCLASS()
class PROJECTGRAYWAR_API APGIntelPickup : public AActor
{
	GENERATED_BODY()

public:

	APGIntelPickup();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USphereComponent* PickupSphere;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* IntelMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* IntelLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* IntelText;

	UPROPERTY(EditAnywhere, Category = "Intel")
	FString IntelName;

	UPROPERTY(EditAnywhere, Category = "Intel")
	int32 ScoreReward;

	UPROPERTY(EditAnywhere, Category = "Intel")
	int32 AmmoReward;

	UPROPERTY(EditAnywhere, Category = "Intel")
	float ArmorReward;

	UPROPERTY(EditAnywhere, Category = "Intel")
	float HealthReward;

	UPROPERTY(EditAnywhere, Category = "Intel")
	float LifeTimeSeconds;

	UPROPERTY(EditAnywhere, Category = "Intel")
	float BobHeight;

	UPROPERTY(EditAnywhere, Category = "Intel")
	float BobSpeed;

	UPROPERTY(EditAnywhere, Category = "Intel")
	float RotationSpeed;

	UPROPERTY(EditAnywhere, Category = "Intel")
	bool bDestroyOnPickup;

	bool bCollected;
	float InitialZ;
	float SpawnTime;

	void CollectIntel(APGCharacter* PlayerCharacter);
	void UpdateIntelVisual(float DeltaTime);
	void UpdateIntelText();
};
