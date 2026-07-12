#include "PGSmokeScreenZone.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGSmokeScreenZone::APGSmokeScreenZone()
{
	PrimaryActorTick.bCanEverTick = true;

	SmokeName = TEXT("SMOKE SCREEN");
	SmokeBoxExtent = FVector(360.0f, 360.0f, 210.0f);
	SmokeVisualScale = FVector(6.8f, 6.8f, 2.7f);
	bBlockVisibilityTrace = true;
	bShowText = true;
	bPulseVisual = true;
	PulseSpeed = 1.4f;
	MinVisualScaleMultiplier = 0.92f;
	MaxVisualScaleMultiplier = 1.08f;
	LightIntensity = 260.0f;
	LightRadius = 620.0f;
	PulseSeed = FMath::FRandRange(0.0f, 1000.0f);

	SmokeCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("SmokeCollision"));
	RootComponent = SmokeCollision;

	SmokeCollision->SetBoxExtent(SmokeBoxExtent);
	SmokeCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SmokeCollision->SetCollisionObjectType(ECC_WorldDynamic);
	SmokeCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	SmokeCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	SmokeCollision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	SmokeCollision->SetGenerateOverlapEvents(false);

	SmokeVisualMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SmokeVisualMesh"));
	SmokeVisualMesh->SetupAttachment(SmokeCollision);
	SmokeVisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SmokeVisualMesh->SetRelativeScale3D(SmokeVisualScale);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMeshObj(
		TEXT("/Engine/BasicShapes/Sphere.Sphere")
	);

	if (SphereMeshObj.Succeeded())
	{
		SmokeVisualMesh->SetStaticMesh(SphereMeshObj.Object);
	}

	SmokeLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("SmokeLight"));
	SmokeLight->SetupAttachment(SmokeCollision);
	SmokeLight->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
	SmokeLight->SetLightColor(FLinearColor(0.48f, 0.50f, 0.52f, 1.0f));
	SmokeLight->SetIntensity(LightIntensity);
	SmokeLight->SetAttenuationRadius(LightRadius);

	SmokeText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SmokeText"));
	SmokeText->SetupAttachment(SmokeCollision);
	SmokeText->SetRelativeLocation(FVector(0.0f, 0.0f, 270.0f));
	SmokeText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	SmokeText->SetHorizontalAlignment(EHTA_Center);
	SmokeText->SetVerticalAlignment(EVRTA_TextCenter);
	SmokeText->SetWorldSize(24.0f);
}

void APGSmokeScreenZone::BeginPlay()
{
	Super::BeginPlay();

	ApplySmokeCollision();
	UpdateSmokeText();
}

void APGSmokeScreenZone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateSmokeVisual(DeltaTime);
}

void APGSmokeScreenZone::ApplySmokeCollision()
{
	if (!SmokeCollision)
	{
		return;
	}

	SmokeCollision->SetBoxExtent(SmokeBoxExtent);
	SmokeCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SmokeCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	SmokeCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	SmokeCollision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	if (bBlockVisibilityTrace)
	{
		// Importante:
		// O player e os bots usam line trace em ECC_Visibility.
		// Bloquear Visibility aqui cria cover de fumaca para teste:
		// bots perdem linha de visao e tiros hitscan nao atravessam a fumaca.
		SmokeCollision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}
	else
	{
		SmokeCollision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	}
}

void APGSmokeScreenZone::UpdateSmokeVisual(float DeltaTime)
{
	if (!SmokeVisualMesh)
	{
		return;
	}

	if (!bPulseVisual || !GetWorld())
	{
		SmokeVisualMesh->SetRelativeScale3D(SmokeVisualScale);
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();
	const float Noise = (FMath::PerlinNoise1D((Time + PulseSeed) * PulseSpeed) + 1.0f) * 0.5f;
	const float Pulse = (FMath::Sin((Time + PulseSeed) * PulseSpeed * 1.7f) + 1.0f) * 0.5f;
	const float Alpha = FMath::Clamp((Noise * 0.65f) + (Pulse * 0.35f), 0.0f, 1.0f);
	const float ScaleMultiplier = FMath::Lerp(MinVisualScaleMultiplier, MaxVisualScaleMultiplier, Alpha);

	SmokeVisualMesh->SetRelativeScale3D(SmokeVisualScale * ScaleMultiplier);

	if (SmokeLight)
	{
		SmokeLight->SetIntensity(FMath::Lerp(LightIntensity * 0.55f, LightIntensity, Alpha));
		SmokeLight->SetAttenuationRadius(FMath::Lerp(LightRadius * 0.82f, LightRadius, Alpha));
	}
}

void APGSmokeScreenZone::UpdateSmokeText()
{
	if (!SmokeText)
	{
		return;
	}

	SmokeText->SetVisibility(bShowText, true);

	const FString Label = bBlockVisibilityTrace
		? FString::Printf(TEXT("%s\nLOS BLOCKER"), *SmokeName)
		: FString::Printf(TEXT("%s\nVISUAL ONLY"), *SmokeName);

	SmokeText->SetText(FText::FromString(Label));
}
