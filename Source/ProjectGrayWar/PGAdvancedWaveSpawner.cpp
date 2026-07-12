#include "PGAdvancedWaveSpawner.h"

#include "PGCharacter.h"
#include "PGEnemyBot.h"
#include "PGEnemySpawnPoint.h"
#include "PGHeavyEnemyBot.h"
#include "PGMarksmanEnemyBot.h"
#include "PGShotgunEnemyBot.h"
#include "PGEliteEnemyBot.h"
#include "PGRusherEnemyBot.h"

#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

APGAdvancedWaveSpawner::APGAdvancedWaveSpawner()
{
	PrimaryActorTick.bCanEverTick = true;

	RifleBotClass = APGEnemyBot::StaticClass();
	RusherBotClass = APGRusherEnemyBot::StaticClass();
	HeavyBotClass = APGHeavyEnemyBot::StaticClass();
	MarksmanBotClass = APGMarksmanEnemyBot::StaticClass();
	ShotgunBotClass = APGShotgunEnemyBot::StaticClass();
	EliteBotClass = APGEliteEnemyBot::StaticClass();

	bAutoStart = true;
	StartingWave = 1;
	EnemiesInFirstWave = 4;
	ExtraEnemiesPerWave = 2;
	MaxEnemiesPerWave = 18;
	SpawnRadius = 650.0f;
	TimeBetweenWaves = 5.0f;
	FirstWaveDelay = 1.0f;
	bUseSpawnPointsInLevel = true;
	bShowDebugSpawn = true;

	WaveClearScoreReward = 500;
	WaveClearAmmoReward = 75;
	WaveClearFragReward = 1;
	WaveClearHealthReward = 35.0f;
	WaveClearArmorReward = 25.0f;

	CurrentWave = 0;
	bWaveActive = false;
	bWaitingForNextWave = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	StatusText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StatusText"));
	StatusText->SetupAttachment(SceneRoot);
	StatusText->SetRelativeLocation(FVector(0.0f, 0.0f, 145.0f));
	StatusText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	StatusText->SetHorizontalAlignment(EHTA_Center);
	StatusText->SetVerticalAlignment(EVRTA_TextCenter);
	StatusText->SetWorldSize(30.0f);
}

void APGAdvancedWaveSpawner::BeginPlay()
{
	Super::BeginPlay();

	CurrentWave = FMath::Max(0, StartingWave - 1);

	CacheSpawnPoints();
	UpdateStatusText();

	if (bAutoStart && GetWorld())
	{
		bWaitingForNextWave = true;

		GetWorldTimerManager().SetTimer(
			NextWaveTimerHandle,
			this,
			&APGAdvancedWaveSpawner::StartNextWave,
			FirstWaveDelay,
			false
		);
	}
}

void APGAdvancedWaveSpawner::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	CheckWaveState();
	UpdateStatusText();
}

void APGAdvancedWaveSpawner::CacheSpawnPoints()
{
	CachedSpawnPoints.Empty();

	if (!GetWorld())
	{
		return;
	}

	TArray<AActor*> FoundSpawnPointActors;
	UGameplayStatics::GetAllActorsOfClass(
		GetWorld(),
		APGEnemySpawnPoint::StaticClass(),
		FoundSpawnPointActors
	);

	for (AActor* Actor : FoundSpawnPointActors)
	{
		APGEnemySpawnPoint* SpawnPoint = Cast<APGEnemySpawnPoint>(Actor);

		if (SpawnPoint && SpawnPoint->IsSpawnPointEnabled())
		{
			CachedSpawnPoints.Add(SpawnPoint);
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("Advanced spawner cached %d spawn points"), CachedSpawnPoints.Num());
}

void APGAdvancedWaveSpawner::StartNextWave()
{
	if (!GetWorld() || !RifleBotClass)
	{
		return;
	}

	CacheSpawnPoints();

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
		TEXT("Advanced wave %d started with %d enemies | %s"),
		CurrentWave,
		EnemyCount,
		*GetWaveCompositionLabel()
	);

	UpdateStatusText();
}

void APGAdvancedWaveSpawner::SpawnWave(int32 EnemyCount)
{
	if (!GetWorld())
	{
		return;
	}

	SpawnedEnemies.Empty();

	for (int32 Index = 0; Index < EnemyCount; Index++)
	{
		TSubclassOf<APGEnemyBot> EnemyClass = ChooseEnemyClassForIndex(Index);

		if (!EnemyClass)
		{
			EnemyClass = RifleBotClass;
		}

		const FVector SpawnLocation = GetSpawnLocationForIndex(Index, EnemyCount);
		const FRotator SpawnRotation = GetActorRotation();

		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		APGEnemyBot* Enemy = GetWorld()->SpawnActor<APGEnemyBot>(
			EnemyClass,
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
					55.0f,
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

TSubclassOf<APGEnemyBot> APGAdvancedWaveSpawner::ChooseEnemyClassForIndex(int32 Index) const
{
	// Package 41:
	// A cada 5 waves entra um elite como mini-boss de pressao.
	if (CurrentWave >= 5 && EliteBotClass && Index == 0)
	{
		return EliteBotClass;
	}

	// Shotgun aparece depois da wave 2 para pressionar cover e smoke.
	if (CurrentWave >= 2 && ShotgunBotClass && Index % 4 == 3)
	{
		return ShotgunBotClass;
	}

	// Wave 3+: heavy entra como parede de HP.
	if (CurrentWave >= 3 && HeavyBotClass && Index % 6 == 0)
	{
		return HeavyBotClass;
	}

	// Wave 2+: marksman segura distancia.
	if (CurrentWave >= 2 && MarksmanBotClass && Index % 5 == 1)
	{
		return MarksmanBotClass;
	}

	// Rusher continua entrando para quebrar zona segura.
	if (RusherBotClass && Index % 3 == 2)
	{
		return RusherBotClass;
	}

	return RifleBotClass;
}


void APGAdvancedWaveSpawner::CheckWaveState()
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
			&APGAdvancedWaveSpawner::StartNextWave,
			TimeBetweenWaves,
			false
		);

		UE_LOG(LogTemp, Warning, TEXT("Advanced wave %d cleared"), CurrentWave);
	}
}

void APGAdvancedWaveSpawner::GiveWaveClearReward()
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

	const int32 ScoreReward = WaveClearScoreReward + (CurrentWave * 85);

	PlayerCharacter->AddScore(
		ScoreReward,
		FString::Printf(TEXT("Advanced wave %d cleared"), CurrentWave)
	);

	PlayerCharacter->AddReserveAmmoToCurrentWeapon(WaveClearAmmoReward);
	PlayerCharacter->AddFragGrenades(WaveClearFragReward);
	PlayerCharacter->AddHealth(WaveClearHealthReward);
	PlayerCharacter->AddArmor(WaveClearArmorReward);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Advanced wave %d reward | Score: %d | Ammo: %d | Frag: %d | HP: %.0f | ARM: %.0f"),
		CurrentWave,
		ScoreReward,
		WaveClearAmmoReward,
		WaveClearFragReward,
		WaveClearHealthReward,
		WaveClearArmorReward
	);
}

void APGAdvancedWaveSpawner::ClearInvalidEnemies()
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

void APGAdvancedWaveSpawner::DestroyOldWaveEnemies()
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

FVector APGAdvancedWaveSpawner::GetSpawnLocationForIndex(int32 Index, int32 TotalCount) const
{
	if (bUseSpawnPointsInLevel && CachedSpawnPoints.Num() > 0)
	{
		const int32 SpawnPointIndex = Index % CachedSpawnPoints.Num();
		APGEnemySpawnPoint* SpawnPoint = CachedSpawnPoints[SpawnPointIndex];

		if (SpawnPoint && SpawnPoint->IsSpawnPointEnabled())
		{
			return SpawnPoint->GetSpawnLocation();
		}
	}

	const float SafeTotal = FMath::Max(1, TotalCount);
	const float AngleRadians = (static_cast<float>(Index) / SafeTotal) * PI * 2.0f;

	const FVector Offset(
		FMath::Cos(AngleRadians) * SpawnRadius,
		FMath::Sin(AngleRadians) * SpawnRadius,
		0.0f
	);

	return GetActorLocation() + Offset;
}

FString APGAdvancedWaveSpawner::GetWaveCompositionLabel() const
{
	if (CurrentWave <= 1)
	{
		return TEXT("Rifle + Rusher");
	}

	if (CurrentWave == 2)
	{
		return TEXT("Rifle + Rusher + Marksman");
	}

	return TEXT("Rifle + Rusher + Marksman + Heavy");
}

void APGAdvancedWaveSpawner::UpdateStatusText()
{
	if (!StatusText)
	{
		return;
	}

	FString Status;

	if (bWaitingForNextWave)
	{
		Status = FString::Printf(
			TEXT("ADVANCED WAVES\nWave %d cleared\nNext wave soon...\nSpawn points: %d"),
			CurrentWave,
			CachedSpawnPoints.Num()
		);
	}
	else if (bWaveActive)
	{
		Status = FString::Printf(
			TEXT("ADVANCED WAVE %d\nEnemies alive: %d\n%s\nSpawn points: %d"),
			CurrentWave,
			SpawnedEnemies.Num(),
			*GetWaveCompositionLabel(),
			CachedSpawnPoints.Num()
		);
	}
	else
	{
		Status = FString::Printf(
			TEXT("ADVANCED WAVES\nWaiting...\nSpawn points: %d"),
			CachedSpawnPoints.Num()
		);
	}

	StatusText->SetText(FText::FromString(Status));
}
