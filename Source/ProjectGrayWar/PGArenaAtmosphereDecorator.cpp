#include "PGArenaAtmosphereDecorator.h"

#include "PGFlickerFireLight.h"
#include "PGWarAtmosphereController.h"

#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"

APGArenaAtmosphereDecorator::APGArenaAtmosphereDecorator()
{
	PrimaryActorTick.bCanEverTick = false;

	bSpawnAtmosphereController = true;
	bSpawnFireLights = true;
	DecoratorScale = 1.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	DecoratorText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("DecoratorText"));
	DecoratorText->SetupAttachment(SceneRoot);
	DecoratorText->SetRelativeLocation(FVector(0.0f, 0.0f, 210.0f));
	DecoratorText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	DecoratorText->SetHorizontalAlignment(EHTA_Center);
	DecoratorText->SetVerticalAlignment(EVRTA_TextCenter);
	DecoratorText->SetWorldSize(30.0f);
	DecoratorText->SetText(FText::FromString(TEXT("ARENA ATMOSPHERE DECORATOR")));
}

void APGArenaAtmosphereDecorator::BeginPlay()
{
	Super::BeginPlay();

	DecorateArena();
}

void APGArenaAtmosphereDecorator::DecorateArena()
{
	if (!GetWorld())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	if (bSpawnAtmosphereController)
	{
		GetWorld()->SpawnActor<APGWarAtmosphereController>(
			APGWarAtmosphereController::StaticClass(),
			ToWorld(FVector(0.0f, 0.0f, 300.0f)),
			GetActorRotation(),
			SpawnParams
		);
	}

	if (bSpawnFireLights)
	{
		const TArray<FVector> FireLocations =
		{
			FVector(-1550.0f, -930.0f, 35.0f),
			FVector(-920.0f, 1220.0f, 35.0f),
			FVector(520.0f, -1180.0f, 35.0f),
			FVector(1420.0f, 620.0f, 35.0f),
			FVector(1860.0f, -410.0f, 35.0f)
		};

		for (const FVector& FireLocation : FireLocations)
		{
			GetWorld()->SpawnActor<APGFlickerFireLight>(
				APGFlickerFireLight::StaticClass(),
				ToWorld(FireLocation),
				GetActorRotation(),
				SpawnParams
			);
		}
	}

	if (DecoratorText)
	{
		DecoratorText->SetText(FText::FromString(TEXT("ATMOSPHERE ACTIVE\nfog / desaturation / fire light")));
	}

	UE_LOG(LogTemp, Warning, TEXT("Arena atmosphere decorated"));
}

FVector APGArenaAtmosphereDecorator::ToWorld(const FVector& LocalLocation) const
{
	const FVector ScaledLocation = LocalLocation * DecoratorScale;
	return GetActorLocation() + GetActorRotation().RotateVector(ScaledLocation);
}
