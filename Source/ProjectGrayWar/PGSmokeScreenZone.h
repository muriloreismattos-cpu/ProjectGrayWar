#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGSmokeScreenZone.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UPointLightComponent;

UCLASS()
class PROJECTGRAYWAR_API APGSmokeScreenZone : public AActor
{
	GENERATED_BODY()

public:

	APGSmokeScreenZone();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UBoxComponent* SmokeCollision;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* SmokeVisualMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* SmokeLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* SmokeText;

	UPROPERTY(EditAnywhere, Category = "Smoke Screen")
	FString SmokeName;

	UPROPERTY(EditAnywhere, Category = "Smoke Screen")
	FVector SmokeBoxExtent;

	UPROPERTY(EditAnywhere, Category = "Smoke Screen")
	FVector SmokeVisualScale;

	UPROPERTY(EditAnywhere, Category = "Smoke Screen")
	bool bBlockVisibilityTrace;

	UPROPERTY(EditAnywhere, Category = "Smoke Screen")
	bool bShowText;

	UPROPERTY(EditAnywhere, Category = "Smoke Screen")
	bool bPulseVisual;

	UPROPERTY(EditAnywhere, Category = "Smoke Screen")
	float PulseSpeed;

	UPROPERTY(EditAnywhere, Category = "Smoke Screen")
	float MinVisualScaleMultiplier;

	UPROPERTY(EditAnywhere, Category = "Smoke Screen")
	float MaxVisualScaleMultiplier;

	UPROPERTY(EditAnywhere, Category = "Smoke Screen")
	float LightIntensity;

	UPROPERTY(EditAnywhere, Category = "Smoke Screen")
	float LightRadius;

	float PulseSeed;

	void ApplySmokeCollision();
	void UpdateSmokeVisual(float DeltaTime);
	void UpdateSmokeText();
};
