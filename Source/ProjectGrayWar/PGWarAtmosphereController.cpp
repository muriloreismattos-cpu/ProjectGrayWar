#include "PGWarAtmosphereController.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/TextRenderComponent.h"

APGWarAtmosphereController::APGWarAtmosphereController()
{
	PrimaryActorTick.bCanEverTick = false;

	SunIntensity = 2.15f;
	SunColor = FLinearColor(1.0f, 0.78f, 0.52f, 1.0f);
	SkyIntensity = 0.18f;

	FogDensity = 0.045f;
	FogHeightFalloff = 0.18f;
	FogStartDistance = 120.0f;
	FogColor = FLinearColor(0.42f, 0.43f, 0.44f, 1.0f);

	SaturationAmount = 0.42f;
	ContrastAmount = 1.18f;
	VignetteAmount = 0.48f;
	FilmGrainAmount = 0.18f;
	ColorGain = FLinearColor(0.86f, 0.88f, 0.90f, 1.0f);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	DirectionalLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("WarDirectionalLight"));
	DirectionalLight->SetupAttachment(SceneRoot);
	DirectionalLight->SetRelativeRotation(FRotator(-38.0f, -28.0f, 0.0f));

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("WarSkyLight"));
	SkyLight->SetupAttachment(SceneRoot);

	HeightFog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("WarHeightFog"));
	HeightFog->SetupAttachment(SceneRoot);

	PostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("WarPostProcess"));
	PostProcess->SetupAttachment(SceneRoot);

	AtmosphereText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("AtmosphereText"));
	AtmosphereText->SetupAttachment(SceneRoot);
	AtmosphereText->SetRelativeLocation(FVector(0.0f, 0.0f, 190.0f));
	AtmosphereText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	AtmosphereText->SetHorizontalAlignment(EHTA_Center);
	AtmosphereText->SetVerticalAlignment(EVRTA_TextCenter);
	AtmosphereText->SetWorldSize(28.0f);
	AtmosphereText->SetText(FText::FromString(TEXT("WAR ATMOSPHERE\nlow saturation / fog / harsh light")));
}

void APGWarAtmosphereController::BeginPlay()
{
	Super::BeginPlay();

	ApplyAtmosphereSettings();
}

void APGWarAtmosphereController::ApplyAtmosphereSettings()
{
	if (DirectionalLight)
	{
		DirectionalLight->SetIntensity(SunIntensity);
		DirectionalLight->SetLightColor(SunColor);
	}

	if (SkyLight)
	{
		SkyLight->SetIntensity(SkyIntensity);
	}

	if (HeightFog)
	{
		HeightFog->SetFogDensity(FogDensity);
		HeightFog->SetFogHeightFalloff(FogHeightFalloff);
		HeightFog->SetStartDistance(FogStartDistance);
		HeightFog->SetFogInscatteringColor(FogColor);
	}

	if (PostProcess)
	{
		PostProcess->bUnbound = true;
		PostProcess->BlendWeight = 1.0f;

		PostProcess->Settings.bOverride_ColorSaturation = true;
		PostProcess->Settings.ColorSaturation = FVector4(SaturationAmount, SaturationAmount, SaturationAmount, 1.0f);

		PostProcess->Settings.bOverride_ColorContrast = true;
		PostProcess->Settings.ColorContrast = FVector4(ContrastAmount, ContrastAmount, ContrastAmount, 1.0f);

		PostProcess->Settings.bOverride_ColorGain = true;
		PostProcess->Settings.ColorGain = FVector4(ColorGain.R, ColorGain.G, ColorGain.B, ColorGain.A);

		PostProcess->Settings.bOverride_VignetteIntensity = true;
		PostProcess->Settings.VignetteIntensity = VignetteAmount;

		PostProcess->Settings.bOverride_FilmGrainIntensity = true;
		PostProcess->Settings.FilmGrainIntensity = FilmGrainAmount;
	}

	UE_LOG(LogTemp, Warning, TEXT("War atmosphere applied"));
}
