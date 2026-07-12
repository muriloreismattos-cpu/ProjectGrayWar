#include "PGFlickerFireLight.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGFlickerFireLight::APGFlickerFireLight()
{
	PrimaryActorTick.bCanEverTick = true;

	MinIntensity = 2200.0f;
	MaxIntensity = 8500.0f;
	MinRadius = 280.0f;
	MaxRadius = 760.0f;
	FlickerSpeed = 5.5f;
	FireColor = FLinearColor(1.0f, 0.36f, 0.08f, 1.0f);
	bShowText = true;
	FlickerSeed = FMath::FRandRange(0.0f, 1000.0f);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	FireLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FireLight"));
	FireLight->SetupAttachment(SceneRoot);
	FireLight->SetRelativeLocation(FVector(0.0f, 0.0f, 110.0f));
	FireLight->SetLightColor(FireColor);
	FireLight->SetIntensity(MaxIntensity);
	FireLight->SetAttenuationRadius(MaxRadius);

	FireMarkerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FireMarkerMesh"));
	FireMarkerMesh->SetupAttachment(SceneRoot);
	FireMarkerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FireMarkerMesh->SetRelativeScale3D(FVector(0.35f, 0.35f, 0.35f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMeshObj(
		TEXT("/Engine/BasicShapes/Sphere.Sphere")
	);

	if (SphereMeshObj.Succeeded())
	{
		FireMarkerMesh->SetStaticMesh(SphereMeshObj.Object);
	}

	FireText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("FireText"));
	FireText->SetupAttachment(SceneRoot);
	FireText->SetRelativeLocation(FVector(0.0f, 0.0f, 190.0f));
	FireText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	FireText->SetHorizontalAlignment(EHTA_Center);
	FireText->SetVerticalAlignment(EVRTA_TextCenter);
	FireText->SetWorldSize(22.0f);
	FireText->SetText(FText::FromString(TEXT("FIRE LIGHT")));
}

void APGFlickerFireLight::BeginPlay()
{
	Super::BeginPlay();

	if (FireText)
	{
		FireText->SetVisibility(bShowText, true);
	}

	UpdateFireFlicker();
}

void APGFlickerFireLight::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateFireFlicker();
}

void APGFlickerFireLight::UpdateFireFlicker()
{
	if (!FireLight || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();
	const float NoiseA = FMath::PerlinNoise1D((Time + FlickerSeed) * FlickerSpeed);
	const float NoiseB = FMath::Sin((Time + FlickerSeed) * FlickerSpeed * 2.1f);
	const float Alpha = FMath::Clamp(((NoiseA + 1.0f) * 0.5f * 0.7f) + ((NoiseB + 1.0f) * 0.5f * 0.3f), 0.0f, 1.0f);

	FireLight->SetIntensity(FMath::Lerp(MinIntensity, MaxIntensity, Alpha));
	FireLight->SetAttenuationRadius(FMath::Lerp(MinRadius, MaxRadius, Alpha));
	FireLight->SetLightColor(FireColor);
}
