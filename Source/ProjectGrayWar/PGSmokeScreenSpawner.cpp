#include "PGSmokeScreenSpawner.h"

#include "PGSmokeScreenZone.h"

#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"

APGSmokeScreenSpawner::APGSmokeScreenSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	bSpawnOnBeginPlay = true;
	bSpawnObjectiveSmoke = true;
	bSpawnRouteSmoke = true;
	bSpawnFlankSmoke = true;
	SmokeScale = 1.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	SpawnerText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SpawnerText"));
	SpawnerText->SetupAttachment(SceneRoot);
	SpawnerText->SetRelativeLocation(FVector(0.0f, 0.0f, 230.0f));
	SpawnerText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	SpawnerText->SetHorizontalAlignment(EHTA_Center);
	SpawnerText->SetVerticalAlignment(EVRTA_TextCenter);
	SpawnerText->SetWorldSize(28.0f);
	SpawnerText->SetText(FText::FromString(TEXT("SMOKE SCREEN SPAWNER")));
}

void APGSmokeScreenSpawner::BeginPlay()
{
	Super::BeginPlay();

	if (bSpawnOnBeginPlay)
	{
		SpawnSmokeScreens();
	}
}

void APGSmokeScreenSpawner::SpawnSmokeScreens()
{
	if (bSpawnObjectiveSmoke)
	{
		SpawnSmoke(FVector(180.0f, -390.0f, 125.0f), FRotator(0.0f, 18.0f, 0.0f), TEXT("OBJECTIVE SMOKE"));
		SpawnSmoke(FVector(610.0f, 360.0f, 125.0f), FRotator(0.0f, -28.0f, 0.0f), TEXT("OBJECTIVE SMOKE"));
	}

	if (bSpawnRouteSmoke)
	{
		SpawnSmoke(FVector(-680.0f, -650.0f, 125.0f), FRotator(0.0f, 8.0f, 0.0f), TEXT("ROUTE SMOKE"));
		SpawnSmoke(FVector(980.0f, -760.0f, 125.0f), FRotator(0.0f, -22.0f, 0.0f), TEXT("ROUTE SMOKE"));
	}

	if (bSpawnFlankSmoke)
	{
		SpawnSmoke(FVector(-1470.0f, 330.0f, 125.0f), FRotator(0.0f, 90.0f, 0.0f), TEXT("FLANK SMOKE"));
		SpawnSmoke(FVector(1510.0f, 220.0f, 125.0f), FRotator(0.0f, 90.0f, 0.0f), TEXT("FLANK SMOKE"));
	}

	if (SpawnerText)
	{
		SpawnerText->SetText(FText::FromString(TEXT("SMOKE SCREENS ACTIVE\nblocks visibility traces")));
	}

	UE_LOG(LogTemp, Warning, TEXT("Smoke screens spawned"));
}

void APGSmokeScreenSpawner::SpawnSmoke(const FVector& LocalLocation, const FRotator& LocalRotation, const FString& Label)
{
	if (!GetWorld())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	APGSmokeScreenZone* SmokeZone = GetWorld()->SpawnActor<APGSmokeScreenZone>(
		APGSmokeScreenZone::StaticClass(),
		ToWorld(LocalLocation),
		ToWorldRotation(LocalRotation),
		SpawnParams
	);

#if WITH_EDITOR
	if (SmokeZone)
	{
		SmokeZone->SetActorLabel(Label);
	}
#endif
}

FVector APGSmokeScreenSpawner::ToWorld(const FVector& LocalLocation) const
{
	const FVector ScaledLocation = LocalLocation * SmokeScale;
	return GetActorLocation() + GetActorRotation().RotateVector(ScaledLocation);
}

FRotator APGSmokeScreenSpawner::ToWorldRotation(const FRotator& LocalRotation) const
{
	return GetActorRotation() + LocalRotation;
}
