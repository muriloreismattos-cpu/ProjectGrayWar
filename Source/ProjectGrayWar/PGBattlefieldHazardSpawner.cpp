#include "PGBattlefieldHazardSpawner.h"

#include "PGFireDamageZone.h"
#include "PGMineTrap.h"
#include "PGTurretEnemyBot.h"

#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"

APGBattlefieldHazardSpawner::APGBattlefieldHazardSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	bSpawnOnBeginPlay = true;
	bSpawnMines = true;
	bSpawnFireZones = true;
	bSpawnTurrets = true;
	HazardScale = 1.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	SpawnerText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SpawnerText"));
	SpawnerText->SetupAttachment(SceneRoot);
	SpawnerText->SetRelativeLocation(FVector(0.0f, 0.0f, 190.0f));
	SpawnerText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	SpawnerText->SetHorizontalAlignment(EHTA_Center);
	SpawnerText->SetVerticalAlignment(EVRTA_TextCenter);
	SpawnerText->SetWorldSize(28.0f);
	SpawnerText->SetText(FText::FromString(TEXT("BATTLEFIELD HAZARD SPAWNER")));
}

void APGBattlefieldHazardSpawner::BeginPlay()
{
	Super::BeginPlay();

	if (bSpawnOnBeginPlay)
	{
		SpawnHazards();
	}
}

void APGBattlefieldHazardSpawner::SpawnHazards()
{
	if (!GetWorld())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	if (bSpawnMines)
	{
		const TArray<FVector> MineLocations =
		{
			FVector(-880.0f, -260.0f, 35.0f),
			FVector(230.0f, 930.0f, 35.0f),
			FVector(1220.0f, -360.0f, 35.0f),
			FVector(-1620.0f, 650.0f, 35.0f)
		};

		for (const FVector& MineLocation : MineLocations)
		{
			GetWorld()->SpawnActor<APGMineTrap>(
				APGMineTrap::StaticClass(),
				ToWorld(MineLocation),
				GetActorRotation(),
				SpawnParams
			);
		}
	}

	if (bSpawnFireZones)
	{
		const TArray<FVector> FireLocations =
		{
			FVector(-420.0f, -860.0f, 35.0f),
			FVector(980.0f, 780.0f, 35.0f),
			FVector(1620.0f, -820.0f, 35.0f)
		};

		for (const FVector& FireLocation : FireLocations)
		{
			GetWorld()->SpawnActor<APGFireDamageZone>(
				APGFireDamageZone::StaticClass(),
				ToWorld(FireLocation),
				GetActorRotation(),
				SpawnParams
			);
		}
	}

	if (bSpawnTurrets)
	{
		const TArray<FVector> TurretLocations =
		{
			FVector(-1880.0f, 1120.0f, 45.0f),
			FVector(1710.0f, -1120.0f, 45.0f)
		};

		for (const FVector& TurretLocation : TurretLocations)
		{
			APGTurretEnemyBot* Turret = GetWorld()->SpawnActor<APGTurretEnemyBot>(
				APGTurretEnemyBot::StaticClass(),
				ToWorld(TurretLocation),
				GetActorRotation(),
				SpawnParams
			);

			if (Turret)
			{
				Turret->SetRespawnAfterDeath(false);
			}
		}
	}

	if (SpawnerText)
	{
		SpawnerText->SetText(FText::FromString(TEXT("HAZARDS ACTIVE\nmines / fire / turrets")));
	}

	UE_LOG(LogTemp, Warning, TEXT("Battlefield hazards spawned"));
}

FVector APGBattlefieldHazardSpawner::ToWorld(const FVector& LocalLocation) const
{
	const FVector ScaledLocation = LocalLocation * HazardScale;
	return GetActorLocation() + GetActorRotation().RotateVector(ScaledLocation);
}
