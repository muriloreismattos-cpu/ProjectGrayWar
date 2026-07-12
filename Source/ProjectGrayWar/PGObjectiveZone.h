#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGObjectiveZone.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class APGCharacter;

UCLASS()
class PROJECTGRAYWAR_API APGObjectiveZone : public AActor
{
	GENERATED_BODY()

public:

	APGObjectiveZone();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	virtual void NotifyActorEndOverlap(AActor* OtherActor) override;

	bool IsCaptured() const;
	float GetCaptureProgress01() const;
	FString GetObjectiveName() const;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UBoxComponent* ObjectiveBox;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* ObjectiveMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* ObjectiveText;

	UPROPERTY(EditAnywhere, Category = "Objective")
	FString ObjectiveName;

	UPROPERTY(EditAnywhere, Category = "Objective")
	float CaptureTime;

	UPROPERTY(EditAnywhere, Category = "Objective")
	float ProgressDecayMultiplier;

	UPROPERTY(EditAnywhere, Category = "Objective")
	int32 CaptureScoreReward;

	UPROPERTY(EditAnywhere, Category = "Objective")
	float CaptureHealthReward;

	UPROPERTY(EditAnywhere, Category = "Objective")
	float CaptureArmorReward;

	UPROPERTY(EditAnywhere, Category = "Objective")
	bool bCanCaptureOnlyOnce;

	UPROPERTY(EditAnywhere, Category = "Objective")
	bool bResetWhenPlayerLeaves;

	UPROPERTY(EditAnywhere, Category = "Objective")
	bool bCountsForMissionFlow;

	float CaptureProgress;
	bool bPlayerInside;
	bool bCaptured;

	TWeakObjectPtr<APGCharacter> CapturingPlayer;

	void UpdateCapture(float DeltaTime);
	void CompleteCapture();
	void UpdateObjectiveText();
};
