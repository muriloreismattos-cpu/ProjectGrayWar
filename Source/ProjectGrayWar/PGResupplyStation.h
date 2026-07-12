#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

#include "PGResupplyStation.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class APGCharacter;

UCLASS()
class PROJECTGRAYWAR_API APGResupplyStation : public AActor
{
	GENERATED_BODY()

public:

	APGResupplyStation();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USphereComponent* ResupplyCollision;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* ResupplyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* ResupplyText;

	UPROPERTY(EditAnywhere, Category = "Resupply")
	FString StationName;

	UPROPERTY(EditAnywhere, Category = "Resupply")
	int32 AmmoReward;

	UPROPERTY(EditAnywhere, Category = "Resupply")
	int32 FragReward;

	UPROPERTY(EditAnywhere, Category = "Resupply")
	float HealthReward;

	UPROPERTY(EditAnywhere, Category = "Resupply")
	float ArmorReward;

	UPROPERTY(EditAnywhere, Category = "Resupply")
	int32 ScoreReward;

	UPROPERTY(EditAnywhere, Category = "Resupply")
	float CooldownSeconds;

	bool bAvailable;
	float NextAvailableTime;

	void UseStation(APGCharacter* PlayerCharacter);
	void SetAvailable(bool bNewAvailable);
	void UpdateResupplyText();
};
