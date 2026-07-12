#include "PGWarzoneGuideSpawner.h"

#include "PGNavigationBeacon.h"

#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"

APGWarzoneGuideSpawner::APGWarzoneGuideSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	bSpawnOnBeginPlay = true;
	bSpawnStartBeacon = true;
	bSpawnResupplyBeacon = true;
	bSpawnObjectiveBeacon = true;
	bSpawnExtractionBeacon = true;
	bSpawnHazardBeacons = true;
	bSpawnEnemyDirectionBeacons = true;
	GuideScale = 1.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	GuideText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("GuideText"));
	GuideText->SetupAttachment(SceneRoot);
	GuideText->SetRelativeLocation(FVector(0.0f, 0.0f, 240.0f));
	GuideText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	GuideText->SetHorizontalAlignment(EHTA_Center);
	GuideText->SetVerticalAlignment(EVRTA_TextCenter);
	GuideText->SetWorldSize(30.0f);
	GuideText->SetText(FText::FromString(TEXT("WARZONE GUIDE SPAWNER")));
}

void APGWarzoneGuideSpawner::BeginPlay()
{
	Super::BeginPlay();

	if (bSpawnOnBeginPlay)
	{
		SpawnGuideBeacons();
	}
}

void APGWarzoneGuideSpawner::SpawnGuideBeacons()
{
	if (bSpawnStartBeacon)
	{
		SpawnBeacon(
			TEXT("START"),
			TEXT("checkpoint / respawn"),
			FVector(-1750.0f, -1050.0f, 105.0f),
			FLinearColor(0.15f, 0.85f, 1.0f, 1.0f)
		);
	}

	if (bSpawnResupplyBeacon)
	{
		SpawnBeacon(
			TEXT("RESUPPLY"),
			TEXT("ammo / health / armor"),
			FVector(-1250.0f, 1050.0f, 120.0f),
			FLinearColor(0.2f, 1.0f, 0.25f, 1.0f)
		);
	}

	if (bSpawnObjectiveBeacon)
	{
		SpawnBeacon(
			TEXT("SECURE POINT"),
			TEXT("capture to unlock extraction"),
			FVector(350.0f, 0.0f, 125.0f),
			FLinearColor(1.0f, 0.78f, 0.05f, 1.0f)
		);
	}

	if (bSpawnExtractionBeacon)
	{
		SpawnBeacon(
			TEXT("EXTRACTION"),
			TEXT("mission complete zone"),
			FVector(1750.0f, 1050.0f, 130.0f),
			FLinearColor(0.45f, 0.25f, 1.0f, 1.0f)
		);
	}

	if (bSpawnHazardBeacons)
	{
		SpawnBeacon(
			TEXT("HAZARD FIELD"),
			TEXT("mines / fire / wire"),
			FVector(760.0f, -870.0f, 120.0f),
			FLinearColor(1.0f, 0.12f, 0.05f, 1.0f)
		);

		SpawnBeacon(
			TEXT("DANGER"),
			TEXT("turret line of fire"),
			FVector(-1660.0f, 1030.0f, 120.0f),
			FLinearColor(1.0f, 0.12f, 0.05f, 1.0f)
		);
	}

	if (bSpawnEnemyDirectionBeacons)
	{
		SpawnBeacon(
			TEXT("ENEMY SPAWNS"),
			TEXT("watch the flanks"),
			FVector(-280.0f, 1280.0f, 125.0f),
			FLinearColor(1.0f, 0.25f, 0.12f, 1.0f)
		);

		SpawnBeacon(
			TEXT("ENEMY SPAWNS"),
			TEXT("far right contact"),
			FVector(1800.0f, 130.0f, 125.0f),
			FLinearColor(1.0f, 0.25f, 0.12f, 1.0f)
		);
	}

	if (GuideText)
	{
		GuideText->SetText(FText::FromString(TEXT("WARZONE GUIDES ACTIVE\nfollow beacons through mission flow")));
	}

	UE_LOG(LogTemp, Warning, TEXT("Warzone guide beacons spawned"));
}

APGNavigationBeacon* APGWarzoneGuideSpawner::SpawnBeacon(
	const FString& MainLabel,
	const FString& SubLabel,
	const FVector& LocalLocation,
	const FLinearColor& LightColor
)
{
	if (!GetWorld())
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	APGNavigationBeacon* Beacon = GetWorld()->SpawnActor<APGNavigationBeacon>(
		APGNavigationBeacon::StaticClass(),
		ToWorld(LocalLocation),
		GetActorRotation(),
		SpawnParams
	);

	if (Beacon)
	{
		Beacon->ConfigureBeacon(MainLabel, SubLabel, LightColor, true);
	}

	return Beacon;
}

FVector APGWarzoneGuideSpawner::ToWorld(const FVector& LocalLocation) const
{
	const FVector ScaledLocation = LocalLocation * GuideScale;
	return GetActorLocation() + GetActorRotation().RotateVector(ScaledLocation);
}
