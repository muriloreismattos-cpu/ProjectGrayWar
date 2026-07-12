#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGSecondaryObjectiveZone.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UPointLightComponent;
class APGCharacter;

UCLASS()
class PROJECTGRAYWAR_API APGSecondaryObjectiveZone : public AActor
{
	GENERATED_BODY()

public:

	APGSecondaryObjectiveZone();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	virtual void NotifyActorEndOverlap(AActor* OtherActor) override;

	bool IsCompleted() const;
	float GetProgress01() const;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UBoxComponent* ObjectiveBox;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* ObjectiveMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* ObjectiveLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* ObjectiveText;

	UPROPERTY(EditAnywhere, Category = "Secondary Objective")
	FString ObjectiveName;

	UPROPERTY(EditAnywhere, Category = "Secondary Objective")
	FString ObjectiveActionText;

	UPROPERTY(EditAnywhere, Category = "Secondary Objective")
	float CompletionTime;

	UPROPERTY(EditAnywhere, Category = "Secondary Objective")
	float ProgressDecayMultiplier;

	UPROPERTY(EditAnywhere, Category = "Secondary Objective")
	int32 ScoreReward;

	UPROPERTY(EditAnywhere, Category = "Secondary Objective")
	int32 AmmoReward;

	UPROPERTY(EditAnywhere, Category = "Secondary Objective")
	int32 FragReward;

	UPROPERTY(EditAnywhere, Category = "Secondary Objective")
	float ArmorReward;

	UPROPERTY(EditAnywhere, Category = "Secondary Objective")
	bool bCanCompleteOnlyOnce;

	float Progress;
	bool bPlayerInside;
	bool bCompleted;

	TWeakObjectPtr<APGCharacter> CurrentPlayer;

	void UpdateProgress(float DeltaTime);
	void CompleteObjective();
	void UpdateObjectiveVisual(float DeltaTime);
	void UpdateObjectiveText();
};
