#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGArenaAtmosphereDecorator.generated.h"

class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGArenaAtmosphereDecorator : public AActor
{
	GENERATED_BODY()

public:

	APGArenaAtmosphereDecorator();

	virtual void BeginPlay() override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* DecoratorText;

	UPROPERTY(EditAnywhere, Category = "Decorator")
	bool bSpawnAtmosphereController;

	UPROPERTY(EditAnywhere, Category = "Decorator")
	bool bSpawnFireLights;

	UPROPERTY(EditAnywhere, Category = "Decorator")
	float DecoratorScale;

	void DecorateArena();
	FVector ToWorld(const FVector& LocalLocation) const;
};
