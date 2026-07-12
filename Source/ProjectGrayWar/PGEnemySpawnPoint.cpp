#include "PGEnemySpawnPoint.h"

#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"

APGEnemySpawnPoint::APGEnemySpawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;

	SpawnPointName = TEXT("Enemy Spawn");
	bEnabled = true;
	RandomSpawnRadius = 90.0f;
	bShowText = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	SpawnText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SpawnText"));
	SpawnText->SetupAttachment(SceneRoot);
	SpawnText->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	SpawnText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	SpawnText->SetHorizontalAlignment(EHTA_Center);
	SpawnText->SetVerticalAlignment(EVRTA_TextCenter);
	SpawnText->SetWorldSize(24.0f);
}

void APGEnemySpawnPoint::BeginPlay()
{
	Super::BeginPlay();

	UpdateSpawnText();
}

FVector APGEnemySpawnPoint::GetSpawnLocation() const
{
	const float Angle = FMath::FRandRange(0.0f, PI * 2.0f);
	const float Radius = FMath::FRandRange(0.0f, FMath::Max(0.0f, RandomSpawnRadius));

	const FVector RandomOffset(
		FMath::Cos(Angle) * Radius,
		FMath::Sin(Angle) * Radius,
		0.0f
	);

	return GetActorLocation() + RandomOffset;
}

bool APGEnemySpawnPoint::IsSpawnPointEnabled() const
{
	return bEnabled;
}

void APGEnemySpawnPoint::UpdateSpawnText()
{
	if (!SpawnText)
	{
		return;
	}

	SpawnText->SetVisibility(bShowText, true);

	const FString Label = bEnabled
		? FString::Printf(TEXT("%s\nENEMY SPAWN"), *SpawnPointName)
		: FString::Printf(TEXT("%s\nDISABLED"), *SpawnPointName);

	SpawnText->SetText(FText::FromString(Label));
}
