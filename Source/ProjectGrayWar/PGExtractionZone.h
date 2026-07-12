#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGExtractionZone.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class APGCharacter;

UCLASS()
class PROJECTGRAYWAR_API APGExtractionZone : public AActor
{
	GENERATED_BODY()

public:

	APGExtractionZone();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	virtual void NotifyActorEndOverlap(AActor* OtherActor) override;

	bool IsExtracted() const;
	bool IsExtractionUnlocked() const;
	float GetExtractionProgress01() const;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UBoxComponent* ExtractionBox;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* ExtractionMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* ExtractionText;

	UPROPERTY(EditAnywhere, Category = "Extraction")
	FString ExtractionName;

	UPROPERTY(EditAnywhere, Category = "Extraction")
	float ExtractionTime;

	UPROPERTY(EditAnywhere, Category = "Extraction")
	int32 ScoreReward;

	UPROPERTY(EditAnywhere, Category = "Extraction")
	float HealthReward;

	UPROPERTY(EditAnywhere, Category = "Extraction")
	float ArmorReward;

	UPROPERTY(EditAnywhere, Category = "Extraction")
	bool bCanExtractOnlyOnce;

	UPROPERTY(EditAnywhere, Category = "Extraction")
	bool bRequireObjectiveBeforeExtraction;

	UPROPERTY(EditAnywhere, Category = "Extraction")
	bool bRequireAllObjectives;

	UPROPERTY(EditAnywhere, Category = "Extraction")
	bool bDecayProgressWhenLockedOrEmpty;

	float ExtractionProgress;
	bool bPlayerInside;
	bool bExtracted;

	TWeakObjectPtr<APGCharacter> ExtractingPlayer;

	void UpdateExtraction(float DeltaTime);
	void CompleteExtraction();
	bool AreRequiredObjectivesComplete() const;
	void UpdateExtractionText();
};
