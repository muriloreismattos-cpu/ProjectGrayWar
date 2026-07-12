#include "PGNavigationBeacon.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGNavigationBeacon::APGNavigationBeacon()
{
	PrimaryActorTick.bCanEverTick = true;

	MainLabel = TEXT("BEACON");
	SubLabel = TEXT("OBJECTIVE MARKER");
	LightColor = FLinearColor(0.15f, 0.55f, 1.0f, 1.0f);
	MinLightIntensity = 850.0f;
	MaxLightIntensity = 4200.0f;
	LightRadius = 520.0f;
	PulseSpeed = 2.6f;
	RotationSpeed = 65.0f;
	bShowText = true;
	PulseSeed = FMath::FRandRange(0.0f, 1000.0f);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	BeaconBaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeaconBaseMesh"));
	BeaconBaseMesh->SetupAttachment(SceneRoot);
	BeaconBaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 15.0f));
	BeaconBaseMesh->SetRelativeScale3D(FVector(0.65f, 0.65f, 0.18f));
	BeaconBaseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	BeaconTopMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeaconTopMesh"));
	BeaconTopMesh->SetupAttachment(SceneRoot);
	BeaconTopMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
	BeaconTopMesh->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.32f));
	BeaconTopMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMeshObj(
		TEXT("/Engine/BasicShapes/Cylinder.Cylinder")
	);

	if (CylinderMeshObj.Succeeded())
	{
		BeaconBaseMesh->SetStaticMesh(CylinderMeshObj.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMeshObj(
		TEXT("/Engine/BasicShapes/Sphere.Sphere")
	);

	if (SphereMeshObj.Succeeded())
	{
		BeaconTopMesh->SetStaticMesh(SphereMeshObj.Object);
	}

	BeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeaconLight"));
	BeaconLight->SetupAttachment(SceneRoot);
	BeaconLight->SetRelativeLocation(FVector(0.0f, 0.0f, 125.0f));
	BeaconLight->SetAttenuationRadius(LightRadius);
	BeaconLight->SetIntensity(MaxLightIntensity);
	BeaconLight->SetLightColor(LightColor);

	BeaconText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("BeaconText"));
	BeaconText->SetupAttachment(SceneRoot);
	BeaconText->SetRelativeLocation(FVector(0.0f, 0.0f, 215.0f));
	BeaconText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	BeaconText->SetHorizontalAlignment(EHTA_Center);
	BeaconText->SetVerticalAlignment(EVRTA_TextCenter);
	BeaconText->SetWorldSize(28.0f);
}

void APGNavigationBeacon::BeginPlay()
{
	Super::BeginPlay();

	UpdateBeaconText();
}

void APGNavigationBeacon::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateBeaconVisual(DeltaTime);
}

void APGNavigationBeacon::ConfigureBeacon(
	const FString& NewMainLabel,
	const FString& NewSubLabel,
	const FLinearColor& NewLightColor,
	bool bNewShowText
)
{
	MainLabel = NewMainLabel;
	SubLabel = NewSubLabel;
	LightColor = NewLightColor;
	bShowText = bNewShowText;

	if (BeaconLight)
	{
		BeaconLight->SetLightColor(LightColor);
	}

	UpdateBeaconText();
}

void APGNavigationBeacon::UpdateBeaconVisual(float DeltaTime)
{
	if (BeaconTopMesh)
	{
		BeaconTopMesh->AddLocalRotation(FRotator(0.0f, RotationSpeed * DeltaTime, 0.0f));
	}

	if (!BeaconLight || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();
	const float Pulse = (FMath::Sin((Time + PulseSeed) * PulseSpeed) + 1.0f) * 0.5f;

	BeaconLight->SetIntensity(FMath::Lerp(MinLightIntensity, MaxLightIntensity, Pulse));
	BeaconLight->SetAttenuationRadius(LightRadius);
	BeaconLight->SetLightColor(LightColor);
}

void APGNavigationBeacon::UpdateBeaconText()
{
	if (!BeaconText)
	{
		return;
	}

	BeaconText->SetVisibility(bShowText, true);

	const FString Label = FString::Printf(
		TEXT("%s\n%s"),
		*MainLabel,
		*SubLabel
	);

	BeaconText->SetText(FText::FromString(Label));
}
