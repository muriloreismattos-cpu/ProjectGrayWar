#include "PGEnemyWaveSpawner.h"

#include "PGEnemyBot.h"
#include "PGCharacter.h"

#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

APGEnemyWaveSpawner::APGEnemyWaveSpawner()
{
	PrimaryActorTick.bCanEverTick = true;

	EnemyBotClass = APGEnemyBot::StaticClass();

	bAutoStart = true;
	StartingWave = 1;
	EnemiesInFirstWave = 3;
	ExtraEnemiesPerWave = 1;
	MaxEnemiesPerWave = 12;
	SpawnRadius = 520.0f;
	TimeBetweenWaves = 4.0f;
	FirstWaveDelay = 1.0f;
	bShowDebugSpawn = true;

	WaveClearScoreReward = 350;
	WaveClearAmmoReward = 45;
	WaveClearFragReward = 1;
	WaveClearHealthReward = 25.0f;
	WaveClearArmorReward = 15.0f;

	CurrentWave = 0;
	bWaveActive = false;
	bWaitingForNextWave = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	StatusText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StatusText"));
	StatusText->SetupAttachment(SceneRoot);
	StatusText->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	StatusText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	StatusText->SetHorizontalAlignment(EHTA_Center);
	StatusText->SetVerticalAlignment(EVRTA_TextCenter);
	StatusText->SetWorldSize(28.0f);
}

void APGEnemyWaveSpawner::BeginPlay()
{
	Super::BeginPlay();

	CurrentWave = FMath::Max(0, StartingWave - 1);

	UpdateStatusText();

	if (bAutoStart && GetWorld())
	{
		bWaitingForNextWave = true;

		GiveWaveClearReward();

		GetWorldTimerManager().SetTimer(
			NextWaveTimerHandle,
			this,
			&APGEnemyWaveSpawner::StartNextWave,
			FirstWaveDelay,
			false
		);
	}
}

void APGEnemyWaveSpawner::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	CheckWaveState();
	UpdateStatusText();
}

void APGEnemyWaveSpawner::StartNextWave()
{
	if (!GetWorld() || !EnemyBotClass)
	{
		return;
	}

	bWaitingForNextWave = false;
	bWaveActive = true;

	CurrentWave++;

	const int32 EnemyCount = FMath::Clamp(
		EnemiesInFirstWave + (CurrentWave - 1) * ExtraEnemiesPerWave,
		1,
		MaxEnemiesPerWave
	);

	DestroyOldWaveEnemies();
	SpawnWave(EnemyCount);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Wave %d started with %d enemies"),
		CurrentWave,
		EnemyCount
	);

	UpdateStatusText();
}

void APGEnemyWaveSpawner::SpawnWave(int32 EnemyCount)
{
	if (!GetWorld() || !EnemyBotClass)
	{
		return;
	}

	SpawnedEnemies.Empty();

	for (int32 Index = 0; Index < EnemyCount; Index++)
	{
		const FVector SpawnLocation = GetSpawnLocationForIndex(Index, EnemyCount);
		const FRotator SpawnRotation = GetActorRotation();

		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		APGEnemyBot* Enemy = GetWorld()->SpawnActor<APGEnemyBot>(
			EnemyBotClass,
			SpawnLocation,
			SpawnRotation,
			SpawnParams
		);

		if (Enemy)
		{
			Enemy->SetRespawnAfterDeath(false);
			SpawnedEnemies.Add(Enemy);

			if (bShowDebugSpawn)
			{
				DrawDebugSphere(
					GetWorld(),
					SpawnLocation,
					45.0f,
					16,
					FColor::Purple,
					false,
					2.0f,
					0,
					2.0f
				);
			}
		}
	}
}

void APGEnemyWaveSpawner::CheckWaveState()
{
	if (!bWaveActive || bWaitingForNextWave || !GetWorld())
	{
		return;
	}

	ClearInvalidEnemies();

	if (SpawnedEnemies.Num() <= 0)
	{
		bWaveActive = false;
		bWaitingForNextWave = true;

		GiveWaveClearReward();

		GetWorldTimerManager().SetTimer(
			NextWaveTimerHandle,
			this,
			&APGEnemyWaveSpawner::StartNextWave,
			TimeBetweenWaves,
			false
		);

		UE_LOG(LogTemp, Warning, TEXT("Wave %d cleared"), CurrentWave);
	}
}

void APGEnemyWaveSpawner::GiveWaveClearReward()
{
	if (!GetWorld())
	{
		return;
	}

	ACharacter* PlayerCharacterBase = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);
	APGCharacter* PlayerCharacter = Cast<APGCharacter>(PlayerCharacterBase);

	if (!PlayerCharacter)
	{
		return;
	}

	const int32 ScoreReward = WaveClearScoreReward + (CurrentWave * 50);

	PlayerCharacter->AddScore(
		ScoreReward,
		FString::Printf(TEXT("Wave %d cleared"), CurrentWave)
	);

	PlayerCharacter->AddReserveAmmoToCurrentWeapon(WaveClearAmmoReward);
	PlayerCharacter->AddFragGrenades(WaveClearFragReward);
	PlayerCharacter->AddHealth(WaveClearHealthReward);
	PlayerCharacter->AddArmor(WaveClearArmorReward);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Wave %d reward given | Score: %d | Ammo: %d | Frag: %d | HP: %.0f | ARM: %.0f"),
		CurrentWave,
		ScoreReward,
		WaveClearAmmoReward,
		WaveClearFragReward,
		WaveClearHealthReward,
		WaveClearArmorReward
	);
}

void APGEnemyWaveSpawner::ClearInvalidEnemies()
{
	for (int32 Index = SpawnedEnemies.Num() - 1; Index >= 0; Index--)
	{
		APGEnemyBot* Enemy = SpawnedEnemies[Index];

		if (!Enemy || !IsValid(Enemy) || !Enemy->IsAlive())
		{
			SpawnedEnemies.RemoveAt(Index);
		}
	}
}

void APGEnemyWaveSpawner::DestroyOldWaveEnemies()
{
	for (APGEnemyBot* Enemy : SpawnedEnemies)
	{
		if (Enemy && IsValid(Enemy))
		{
			Enemy->Destroy();
		}
	}

	SpawnedEnemies.Empty();
}

FVector APGEnemyWaveSpawner::GetSpawnLocationForIndex(int32 Index, int32 TotalCount) const
{
	const float SafeTotal = FMath::Max(1, TotalCount);
	const float AngleRadians = (static_cast<float>(Index) / SafeTotal) * PI * 2.0f;

	const FVector Offset(
		FMath::Cos(AngleRadians) * SpawnRadius,
		FMath::Sin(AngleRadians) * SpawnRadius,
		0.0f
	);

	return GetActorLocation() + Offset;
}

void APGEnemyWaveSpawner::UpdateStatusText()
{
	if (!StatusText)
	{
		return;
	}

	FString Status;

	if (bWaitingForNextWave)
	{
		Status = FString::Printf(
			TEXT("WAVE SPAWNER\nWave %d cleared\nNext wave soon..."),
			CurrentWave
		);
	}
	else if (bWaveActive)
	{
		Status = FString::Printf(
			TEXT("WAVE %d\nEnemies alive: %d"),
			CurrentWave,
			SpawnedEnemies.Num()
		);
	}
	else
	{
		Status = TEXT("WAVE SPAWNER\nWaiting...");
	}

	StatusText->SetText(FText::FromString(Status));
}
