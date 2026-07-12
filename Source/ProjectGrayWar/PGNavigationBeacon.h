#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGNavigationBeacon.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGNavigationBeacon : public AActor
{
	GENERATED_BODY()

public:

	APGNavigationBeacon();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	void ConfigureBeacon(
		const FString& NewMainLabel,
		const FString& NewSubLabel,
		const FLinearColor& NewLightColor,
		bool bNewShowText = true
	);

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* BeaconBaseMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* BeaconTopMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* BeaconLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* BeaconText;

	UPROPERTY(EditAnywhere, Category = "Navigation Beacon")
	FString MainLabel;

	UPROPERTY(EditAnywhere, Category = "Navigation Beacon")
	FString SubLabel;

	UPROPERTY(EditAnywhere, Category = "Navigation Beacon")
	FLinearColor LightColor;

	UPROPERTY(EditAnywhere, Category = "Navigation Beacon")
	float MinLightIntensity;

	UPROPERTY(EditAnywhere, Category = "Navigation Beacon")
	float MaxLightIntensity;

	UPROPERTY(EditAnywhere, Category = "Navigation Beacon")
	float LightRadius;

	UPROPERTY(EditAnywhere, Category = "Navigation Beacon")
	float PulseSpeed;

	UPROPERTY(EditAnywhere, Category = "Navigation Beacon")
	float RotationSpeed;

	UPROPERTY(EditAnywhere, Category = "Navigation Beacon")
	bool bShowText;

	float PulseSeed;

	void UpdateBeaconVisual(float DeltaTime);
	void UpdateBeaconText();
};
