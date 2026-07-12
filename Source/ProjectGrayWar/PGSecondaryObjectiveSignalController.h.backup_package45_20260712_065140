#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGSecondaryObjectiveSignalController.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class APGSecondaryObjectiveZone;

UCLASS()
class PROJECTGRAYWAR_API APGSecondaryObjectiveSignalController : public AActor
{
	GENERATED_BODY()

public:

	APGSecondaryObjectiveSignalController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* SignalBaseMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* SignalOrbMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* SignalLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* SignalText;

	UPROPERTY(EditAnywhere, Category = "Secondary Signal")
	FString SignalName;

	UPROPERTY(EditAnywhere, Category = "Secondary Signal")
	float RefreshInterval;

	UPROPERTY(EditAnywhere, Category = "Secondary Signal")
	float WaitingIntensity;

	UPROPERTY(EditAnywhere, Category = "Secondary Signal")
	float ActiveIntensity;

	UPROPERTY(EditAnywhere, Category = "Secondary Signal")
	float CompletedIntensity;

	UPROPERTY(EditAnywhere, Category = "Secondary Signal")
	float LightRadius;

	UPROPERTY(EditAnywhere, Category = "Secondary Signal")
	bool bShowText;

	UPROPERTY(EditAnywhere, Category = "Secondary Signal")
	bool bSnapToCurrentSecondaryObjective;

	UPROPERTY(EditAnywhere, Category = "Secondary Signal")
	FVector SecondarySnapOffset;

	float NextRefreshTime;
	float PulseSeed;

	int32 CachedCompletedCount;
	int32 CachedTotalCount;
	float CachedCurrentProgress;
	bool bAllSecondariesComplete;

	UPROPERTY()
	TArray<APGSecondaryObjectiveZone*> CachedSecondaryObjectives;

	UPROPERTY()
	APGSecondaryObjectiveZone* CurrentTrackedObjective;

	void CacheSecondaryObjectives();
	void UpdateSecondaryState();
	void UpdateSignalVisual(float DeltaTime);
	void UpdateSignalText();

	APGSecondaryObjectiveZone* FindCurrentSecondaryObjective() const;
	int32 GetCompletedSecondaryCount() const;
	int32 GetTotalSecondaryCount() const;
	float GetCurrentProgress() const;
	bool AreAllSecondariesComplete() const;
};
