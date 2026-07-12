#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGObjectiveSignalController.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class APGObjectiveZone;

UCLASS()
class PROJECTGRAYWAR_API APGObjectiveSignalController : public AActor
{
	GENERATED_BODY()

public:

	APGObjectiveSignalController();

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

	UPROPERTY(EditAnywhere, Category = "Objective Signal")
	FString SignalName;

	UPROPERTY(EditAnywhere, Category = "Objective Signal")
	float RefreshInterval;

	UPROPERTY(EditAnywhere, Category = "Objective Signal")
	float LockedIntensity;

	UPROPERTY(EditAnywhere, Category = "Objective Signal")
	float CapturingIntensity;

	UPROPERTY(EditAnywhere, Category = "Objective Signal")
	float CapturedIntensity;

	UPROPERTY(EditAnywhere, Category = "Objective Signal")
	float LightRadius;

	UPROPERTY(EditAnywhere, Category = "Objective Signal")
	bool bShowText;

	UPROPERTY(EditAnywhere, Category = "Objective Signal")
	bool bSnapToObjectiveZone;

	UPROPERTY(EditAnywhere, Category = "Objective Signal")
	FVector ObjectiveSnapOffset;

	float NextRefreshTime;
	float PulseSeed;

	bool bCachedObjectiveCaptured;
	float CachedCaptureProgress;
	FString CachedObjectiveName;

	UPROPERTY()
	TArray<APGObjectiveZone*> CachedObjectives;

	void CacheObjectives();
	void UpdateObjectiveState();
	void UpdateSignalVisual(float DeltaTime);
	void UpdateSignalText();

	APGObjectiveZone* GetPrimaryObjective() const;
	bool IsObjectiveCaptured() const;
	float GetObjectiveProgress() const;
	FString GetPrimaryObjectiveName() const;
};
