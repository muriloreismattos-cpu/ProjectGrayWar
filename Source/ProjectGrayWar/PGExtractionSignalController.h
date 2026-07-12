#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGExtractionSignalController.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class APGExtractionZone;

UCLASS()
class PROJECTGRAYWAR_API APGExtractionSignalController : public AActor
{
	GENERATED_BODY()

public:

	APGExtractionSignalController();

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

	UPROPERTY(EditAnywhere, Category = "Extraction Signal")
	FString SignalName;

	UPROPERTY(EditAnywhere, Category = "Extraction Signal")
	float RefreshInterval;

	UPROPERTY(EditAnywhere, Category = "Extraction Signal")
	float LockedLightIntensity;

	UPROPERTY(EditAnywhere, Category = "Extraction Signal")
	float UnlockedLightIntensity;

	UPROPERTY(EditAnywhere, Category = "Extraction Signal")
	float CompleteLightIntensity;

	UPROPERTY(EditAnywhere, Category = "Extraction Signal")
	float LightRadius;

	UPROPERTY(EditAnywhere, Category = "Extraction Signal")
	bool bShowText;

	UPROPERTY(EditAnywhere, Category = "Extraction Signal")
	bool bSnapToExtractionZone;

	UPROPERTY(EditAnywhere, Category = "Extraction Signal")
	FVector ExtractionSnapOffset;

	float NextRefreshTime;
	float PulseSeed;

	bool bCachedExtractionUnlocked;
	bool bCachedExtractionComplete;

	UPROPERTY()
	TArray<APGExtractionZone*> CachedExtractions;

	void CacheExtractions();
	void UpdateExtractionState();
	void UpdateSignalVisual(float DeltaTime);
	void UpdateSignalText();

	APGExtractionZone* GetPrimaryExtraction() const;
	bool IsExtractionUnlocked() const;
	bool IsExtractionComplete() const;
};
