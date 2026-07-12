#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGEnemyLootPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class APGCharacter;

UCLASS()
class PROJECTGRAYWAR_API APGEnemyLootPickup : public AActor
{
	GENERATED_BODY()

public:

	APGEnemyLootPickup();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USphereComponent* PickupSphere;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* PickupMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* PickupText;

	UPROPERTY(EditAnywhere, Category = "Loot")
	FString LootName;

	UPROPERTY(EditAnywhere, Category = "Loot")
	int32 AmmoAmount;

	UPROPERTY(EditAnywhere, Category = "Loot")
	int32 FragAmount;

	UPROPERTY(EditAnywhere, Category = "Loot")
	float HealthAmount;

	UPROPERTY(EditAnywhere, Category = "Loot")
	float ArmorAmount;

	UPROPERTY(EditAnywhere, Category = "Loot")
	int32 ScoreAmount;

	UPROPERTY(EditAnywhere, Category = "Loot")
	float LifeTimeSeconds;

	UPROPERTY(EditAnywhere, Category = "Loot")
	float BobHeight;

	UPROPERTY(EditAnywhere, Category = "Loot")
	float BobSpeed;

	UPROPERTY(EditAnywhere, Category = "Loot")
	float RotationSpeed;

	UPROPERTY(EditAnywhere, Category = "Loot")
	bool bDestroyOnPickup;

	bool bCollected;
	float InitialZ;
	float SpawnTime;

	void Collect(APGCharacter* PlayerCharacter);
	void UpdateLootVisual(float DeltaTime);
	void UpdateLootText();
};
