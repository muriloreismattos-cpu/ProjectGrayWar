#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGFlickerFireLight.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGFlickerFireLight : public AActor
{
	GENERATED_BODY()

public:

	APGFlickerFireLight();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* FireLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* FireMarkerMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* FireText;

	UPROPERTY(EditAnywhere, Category = "Fire Flicker")
	float MinIntensity;

	UPROPERTY(EditAnywhere, Category = "Fire Flicker")
	float MaxIntensity;

	UPROPERTY(EditAnywhere, Category = "Fire Flicker")
	float MinRadius;

	UPROPERTY(EditAnywhere, Category = "Fire Flicker")
	float MaxRadius;

	UPROPERTY(EditAnywhere, Category = "Fire Flicker")
	float FlickerSpeed;

	UPROPERTY(EditAnywhere, Category = "Fire Flicker")
	FLinearColor FireColor;

	UPROPERTY(EditAnywhere, Category = "Fire Flicker")
	bool bShowText;

	float FlickerSeed;

	void UpdateFireFlicker();
};
