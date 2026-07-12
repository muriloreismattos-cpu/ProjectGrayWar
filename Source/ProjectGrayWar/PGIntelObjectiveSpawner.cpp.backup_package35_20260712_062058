#include "PGIntelObjectiveSpawner.h"

#include "PGIntelPickup.h"
#include "PGSecondaryObjectiveZone.h"

#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"

APGIntelObjectiveSpawner::APGIntelObjectiveSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	bSpawnOnBeginPlay = true;
	bSpawnIntelPickups = true;
	bSpawnSecondaryObjectives = true;
	ObjectiveScale = 1.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	SpawnerText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SpawnerText"));
	SpawnerText->SetupAttachment(SceneRoot);
	SpawnerText->SetRelativeLocation(FVector(0.0f, 0.0f, 220.0f));
	SpawnerText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	SpawnerText->SetHorizontalAlignment(EHTA_Center);
	SpawnerText->SetVerticalAlignment(EVRTA_TextCenter);
	SpawnerText->SetWorldSize(27.0f);
	SpawnerText->SetText(FText::FromString(TEXT("INTEL OBJECTIVE SPAWNER")));
}

void APGIntelObjectiveSpawner::BeginPlay()
{
	Super::BeginPlay();

	if (bSpawnOnBeginPlay)
	{
		SpawnIntelObjectives();
	}
}

void APGIntelObjectiveSpawner::SpawnIntelObjectives()
{
	if (bSpawnIntelPickups)
	{
		SpawnIntel(FVector(-1480.0f, -1180.0f, 80.0f), FRotator::ZeroRotator);
		SpawnIntel(FVector(120.0f, 1220.0f, 80.0f), FRotator::ZeroRotator);
		SpawnIntel(FVector(1580.0f, -220.0f, 80.0f), FRotator::ZeroRotator);
		SpawnIntel(FVector(1020.0f, 1120.0f, 80.0f), FRotator::ZeroRotator);
	}

	if (bSpawnSecondaryObjectives)
	{
		SpawnSecondaryObjective(FVector(-520.0f, 840.0f, 75.0f), FRotator(0.0f, 20.0f, 0.0f));
		SpawnSecondaryObjective(FVector(1420.0f, -840.0f, 75.0f), FRotator(0.0f, -35.0f, 0.0f));
	}

	if (SpawnerText)
	{
		SpawnerText->SetText(FText::FromString(TEXT("INTEL OBJECTIVES ACTIVE\ncollect intel / complete secondaries")));
	}

	UE_LOG(LogTemp, Warning, TEXT("Intel objectives spawned"));
}

void APGIntelObjectiveSpawner::SpawnIntel(const FVector& LocalLocation, const FRotator& LocalRotation)
{
	if (!GetWorld())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	APGIntelPickup* IntelPickup = GetWorld()->SpawnActor<APGIntelPickup>(
		APGIntelPickup::StaticClass(),
		ToWorld(LocalLocation),
		ToWorldRotation(LocalRotation),
		SpawnParams
	);

#if WITH_EDITOR
	if (IntelPickup)
	{
		IntelPickup->SetActorLabel(TEXT("Auto_FieldIntel"));
	}
#endif
}

void APGIntelObjectiveSpawner::SpawnSecondaryObjective(const FVector& LocalLocation, const FRotator& LocalRotation)
{
	if (!GetWorld())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	APGSecondaryObjectiveZone* SecondaryObjective = GetWorld()->SpawnActor<APGSecondaryObjectiveZone>(
		APGSecondaryObjectiveZone::StaticClass(),
		ToWorld(LocalLocation),
		ToWorldRotation(LocalRotation),
		SpawnParams
	);

#if WITH_EDITOR
	if (SecondaryObjective)
	{
		SecondaryObjective->SetActorLabel(TEXT("Auto_SecondaryObjective"));
	}
#endif
}

FVector APGIntelObjectiveSpawner::ToWorld(const FVector& LocalLocation) const
{
	const FVector ScaledLocation = LocalLocation * ObjectiveScale;
	return GetActorLocation() + GetActorRotation().RotateVector(ScaledLocation);
}

FRotator APGIntelObjectiveSpawner::ToWorldRotation(const FRotator& LocalRotation) const
{
	return GetActorRotation() + LocalRotation;
}
