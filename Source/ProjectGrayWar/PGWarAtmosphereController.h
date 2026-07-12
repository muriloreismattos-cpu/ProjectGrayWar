#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGWarAtmosphereController.generated.h"

class UExponentialHeightFogComponent;
class UPostProcessComponent;
class USceneComponent;
class USkyLightComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGWarAtmosphereController : public AActor
{
	GENERATED_BODY()

public:

	APGWarAtmosphereController();

	virtual void BeginPlay() override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	// Package 25B:
	// Nao criamos DirectionalLight aqui.
	// A fase OpenWorld da Unreal ja costuma ter uma DirectionalLight/SunSky.
	// Criar outra gera o aviso:
	// "Multiple directional lights are competing..."
	UPROPERTY(VisibleAnywhere, Category = "Components")
	USkyLightComponent* SkyLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UExponentialHeightFogComponent* HeightFog;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPostProcessComponent* PostProcess;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* AtmosphereText;

	UPROPERTY(EditAnywhere, Category = "War Atmosphere|Light")
	float SkyIntensity;

	UPROPERTY(EditAnywhere, Category = "War Atmosphere|Fog")
	float FogDensity;

	UPROPERTY(EditAnywhere, Category = "War Atmosphere|Fog")
	float FogHeightFalloff;

	UPROPERTY(EditAnywhere, Category = "War Atmosphere|Fog")
	float FogStartDistance;

	UPROPERTY(EditAnywhere, Category = "War Atmosphere|Fog")
	FLinearColor FogColor;

	UPROPERTY(EditAnywhere, Category = "War Atmosphere|Post")
	float SaturationAmount;

	UPROPERTY(EditAnywhere, Category = "War Atmosphere|Post")
	float ContrastAmount;

	UPROPERTY(EditAnywhere, Category = "War Atmosphere|Post")
	float VignetteAmount;

	UPROPERTY(EditAnywhere, Category = "War Atmosphere|Post")
	float FilmGrainAmount;

	UPROPERTY(EditAnywhere, Category = "War Atmosphere|Post")
	FLinearColor ColorGain;

	void ApplyAtmosphereSettings();
};
