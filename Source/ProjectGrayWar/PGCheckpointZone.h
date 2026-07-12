#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGCheckpointZone.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class APGCharacter;

UCLASS()
class PROJECTGRAYWAR_API APGCheckpointZone : public AActor
{
	GENERATED_BODY()

public:

	APGCheckpointZone();

	virtual void BeginPlay() override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UBoxComponent* CheckpointBox;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* CheckpointMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* CheckpointText;

	UPROPERTY(EditAnywhere, Category = "Checkpoint")
	FString CheckpointName;

	UPROPERTY(EditAnywhere, Category = "Checkpoint")
	FVector RespawnOffset;

	UPROPERTY(EditAnywhere, Category = "Checkpoint")
	int32 ScoreReward;

	UPROPERTY(EditAnywhere, Category = "Checkpoint")
	float HealthReward;

	UPROPERTY(EditAnywhere, Category = "Checkpoint")
	bool bCanActivateOnlyOnce;

	bool bActivated;

	void ActivateCheckpoint(APGCharacter* PlayerCharacter);
	void UpdateCheckpointText();
};
