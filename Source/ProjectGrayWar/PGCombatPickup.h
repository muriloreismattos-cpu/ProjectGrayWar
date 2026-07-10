#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

#include "PGCombatPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGCombatPickup : public AActor
{
	GENERATED_BODY()

public:

	APGCombatPickup();

	virtual void BeginPlay() override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USphereComponent* PickupCollision;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* PickupMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* PickupText;

	UPROPERTY(EditAnywhere, Category = "Pickup")
	int32 ReserveAmmoAmount;

	UPROPERTY(EditAnywhere, Category = "Pickup")
	int32 FragGrenadeAmount;

	UPROPERTY(EditAnywhere, Category = "Pickup")
	float HealthAmount;

	UPROPERTY(EditAnywhere, Category = "Pickup")
	float ArmorAmount;

	UPROPERTY(EditAnywhere, Category = "Pickup")
	bool bRespawnAfterPickup;

	UPROPERTY(EditAnywhere, Category = "Pickup")
	float RespawnDelay;

	UPROPERTY(EditAnywhere, Category = "Pickup")
	float PickupVisualScale;

	FTimerHandle RespawnTimerHandle;

	bool bIsAvailable;

	void HandlePickedUp();
	void RespawnPickup();
	void SetPickupActive(bool bActive);
	void UpdatePickupText();
};
