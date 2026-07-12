#include "PGExtractionDefenseDirector.h"

#include "PGEliteEnemyBot.h"
#include "PGEnemyBot.h"
#include "PGEnemySpawnPoint.h"
#include "PGExtractionZone.h"
#include "PGHeavyEnemyBot.h"
#include "PGObjectiveZone.h"
#include "PGRusherEnemyBot.h"
#include "PGShotgunEnemyBot.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"

APGExtractionDefenseDirector::APGExtractionDefenseDirector()
{
	PrimaryActorTick.bCanEverTick = true;

	bEnableExtractionDefense = true;
	bSpawnOnlyOnce = true;
	CheckInterval = 0.35f;
	DefenseDelayAfterExtractionUnlock = 1.5f;
	DefenseEnemyCount = 8;
	FallbackSpawnRadius = 1150.0f;
	bUseEnemySpawnPoints = true;
	bPreferSpawnPointsFarFromExtraction = true;
	MinimumDistanceFromExtraction = 850.0f;

	RifleEnemyClass = APGEnemyBot::StaticClass();
	RusherEnemyClass = APGRusherEnemyBot::StaticClass();
	ShotgunEnemyClass = APGShotgunEnemyBot::StaticClass();
	HeavyEnemyClass = APGHeavyEnemyBot::StaticClass();
	EliteEnemyClass = APGEliteEnemyBot::StaticClass();

	bDefenseScheduled = false;
	bDefenseSpawned = false;
	NextCheckTime = 0.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	DefenseLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("DefenseLight"));
	DefenseLight->SetupAttachment(SceneRoot);
	DefenseLight->SetRelativeLocation(FVector(0.0f, 0.0f, 105.0f));
	DefenseLight->SetLightColor(FLinearColor(1.0f, 0.14f, 0.04f, 1.0f));
	DefenseLight->SetIntensity(950.0f);
	DefenseLight->SetAttenuationRadius(380.0f);

	DefenseText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("DefenseText"));
	DefenseText->SetupAttachment(SceneRoot);
	DefenseText->SetRelativeLocation(FVector(0.0f, 0.0f, 190.0f));
	DefenseText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	DefenseText->SetHorizontalAlignment(EHTA_Center);
	DefenseText->SetVerticalAlignment(EVRTA_TextCenter);
	DefenseText->SetWorldSize(25.0f);
}

void APGExtractionDefenseDirector::BeginPlay()
{
	Super::BeginPlay();

	CacheActors();

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	NextCheckTime = Now + CheckInterval;

	UpdateDefenseText();

	UE_LOG(LogTemp, Warning, TEXT("Extraction defense director online"));
}

void APGExtractionDefenseDirector::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now >= NextCheckTime)
	{
		CheckDefenseTrigger();
		NextCheckTime = Now + CheckInterval;
	}

	UpdateDefenseVisual(DeltaTime);
	UpdateDefenseText();
}

void APGExtractionDefenseDirector::CacheActors()
{
	CachedObjectives.Empty();
	CachedExtractions.Empty();
	CachedSpawnPoints.Empty();

	if (!GetWorld())
	{
		return;
	}

	TArray<AActor*> FoundActors;

	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGObjectiveZone::StaticClass(), FoundActors);
	for (AActor* Actor : FoundActors)
	{
		if (APGObjectiveZone* Objective = Cast<APGObjectiveZone>(Actor))
		{
			CachedObjectives.Add(Objective);
		}
	}

	FoundActors.Empty();
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGExtractionZone::StaticClass(), FoundActors);
	for (AActor* Actor : FoundActors)
	{
		if (APGExtractionZone* Extraction = Cast<APGExtractionZone>(Actor))
		{
			CachedExtractions.Add(Extraction);
		}
	}

	FoundActors.Empty();
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGEnemySpawnPoint::StaticClass(), FoundActors);
	for (AActor* Actor : FoundActors)
	{
		if (APGEnemySpawnPoint* SpawnPoint = Cast<APGEnemySpawnPoint>(Actor))
		{
			CachedSpawnPoints.Add(SpawnPoint);
		}
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Extraction defense cached actors | Objectives: %d | Extractions: %d | SpawnPoints: %d"),
		CachedObjectives.Num(),
		CachedExtractions.Num(),
		CachedSpawnPoints.Num()
	);
}

void APGExtractionDefenseDirector::CheckDefenseTrigger()
{
	if (!bEnableExtractionDefense)
	{
		return;
	}

	if (bSpawnOnlyOnce && bDefenseSpawned)
	{
		return;
	}

	if (bDefenseScheduled)
	{
		return;
	}

	if (IsMissionAlreadyExtracted())
	{
		return;
	}

	if (CachedObjectives.Num() == 0 && CachedExtractions.Num() == 0)
	{
		CacheActors();
	}

	if (IsExtractionDefenseUnlocked())
	{
		ScheduleDefense();
	}
}

void APGExtractionDefenseDirector::ScheduleDefense()
{
	if (!GetWorld())
	{
		return;
	}

	bDefenseScheduled = true;

	GetWorldTimerManager().SetTimer(
		DefenseSpawnTimerHandle,
		this,
		&APGExtractionDefenseDirector::SpawnDefenseWave,
		DefenseDelayAfterExtractionUnlock,
		false
	);

	UE_LOG(LogTemp, Warning, TEXT("Extraction defense scheduled"));
}

void APGExtractionDefenseDirector::SpawnDefenseWave()
{
	if (!GetWorld())
	{
		return;
	}

	bDefenseScheduled = false;
	bDefenseSpawned = true;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	int32 SpawnedCount = 0;

	for (int32 Index = 0; Index < DefenseEnemyCount; Index++)
	{
		TSubclassOf<APGEnemyBot> EnemyClass = ChooseDefenseEnemyClass(Index);

		if (!EnemyClass)
		{
			EnemyClass = APGEnemyBot::StaticClass();
		}

		const FVector DefenseSpawnLocation = GetDefenseSpawnLocationForIndex(Index);
		const FRotator DefenseSpawnRotation = GetActorRotation();

		APGEnemyBot* SpawnedEnemy = GetWorld()->SpawnActor<APGEnemyBot>(
			EnemyClass,
			DefenseSpawnLocation,
			DefenseSpawnRotation,
			SpawnParams
		);

		if (SpawnedEnemy)
		{
			SpawnedEnemy->SetRespawnAfterDeath(false);
			SpawnedCount++;
		}
	}

	UE_LOG(LogTemp, Error, TEXT("Extraction defense wave spawned | Enemies: %d"), SpawnedCount);
}

void APGExtractionDefenseDirector::UpdateDefenseVisual(float DeltaTime)
{
	if (!DefenseLight || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();
	const float PulseSpeed = bDefenseSpawned ? 8.0f : (bDefenseScheduled ? 12.0f : 2.0f);
	const float Pulse = (FMath::Sin(Time * PulseSpeed) + 1.0f) * 0.5f;

	if (bDefenseSpawned)
	{
		DefenseLight->SetLightColor(FLinearColor(1.0f, 0.05f, 0.02f, 1.0f));
		DefenseLight->SetIntensity(FMath::Lerp(1800.0f, 5200.0f, Pulse));
	}
	else if (bDefenseScheduled)
	{
		DefenseLight->SetLightColor(FLinearColor(1.0f, 0.55f, 0.02f, 1.0f));
		DefenseLight->SetIntensity(FMath::Lerp(1500.0f, 4500.0f, Pulse));
	}
	else
	{
		DefenseLight->SetLightColor(FLinearColor(0.25f, 0.55f, 1.0f, 1.0f));
		DefenseLight->SetIntensity(FMath::Lerp(500.0f, 1400.0f, Pulse));
	}
}

void APGExtractionDefenseDirector::UpdateDefenseText()
{
	if (!DefenseText)
	{
		return;
	}

	FString Label;

	if (!bEnableExtractionDefense)
	{
		Label = TEXT("EXTRACTION DEFENSE\nDISABLED");
	}
	else if (bDefenseSpawned)
	{
		Label = FString::Printf(
			TEXT("EXTRACTION DEFENSE\nACTIVE\nENEMIES SENT: %d"),
			DefenseEnemyCount
		);
	}
	else if (bDefenseScheduled)
	{
		Label = TEXT("EXTRACTION DEFENSE\nINCOMING");
	}
	else
	{
		Label = TEXT("EXTRACTION DEFENSE\nWAITING FOR OBJECTIVE");
	}

	DefenseText->SetText(FText::FromString(Label));
}

bool APGExtractionDefenseDirector::IsExtractionDefenseUnlocked() const
{
	for (const APGExtractionZone* Extraction : CachedExtractions)
	{
		if (Extraction && Extraction->IsExtractionUnlocked())
		{
			return true;
		}
	}

	// Fallback: if the extraction actor was not found, trigger after any objective capture.
	for (const APGObjectiveZone* Objective : CachedObjectives)
	{
		if (Objective && Objective->IsCaptured())
		{
			return true;
		}
	}

	return false;
}

bool APGExtractionDefenseDirector::IsMissionAlreadyExtracted() const
{
	for (const APGExtractionZone* Extraction : CachedExtractions)
	{
		if (Extraction && Extraction->IsExtracted())
		{
			return true;
		}
	}

	return false;
}

FVector APGExtractionDefenseDirector::GetExtractionLocation() const
{
	for (const APGExtractionZone* Extraction : CachedExtractions)
	{
		if (Extraction)
		{
			return Extraction->GetActorLocation();
		}
	}

	return GetActorLocation();
}

FVector APGExtractionDefenseDirector::GetDefenseSpawnLocationForIndex(int32 Index) const
{
	const FVector ExtractionLocation = GetExtractionLocation();

	if (bUseEnemySpawnPoints && CachedSpawnPoints.Num() > 0)
	{
		TArray<APGEnemySpawnPoint*> CandidateSpawnPoints;

		for (APGEnemySpawnPoint* SpawnPoint : CachedSpawnPoints)
		{
			if (!SpawnPoint)
			{
				continue;
			}

			const FVector CandidateLocation = SpawnPoint->GetSpawnLocation();

			if (!bPreferSpawnPointsFarFromExtraction || FVector::Dist(CandidateLocation, ExtractionLocation) >= MinimumDistanceFromExtraction)
			{
				CandidateSpawnPoints.Add(SpawnPoint);
			}
		}

		if (CandidateSpawnPoints.Num() <= 0)
		{
			CandidateSpawnPoints = CachedSpawnPoints;
		}

		const int32 SpawnPointIndex = Index % CandidateSpawnPoints.Num();

		if (CandidateSpawnPoints.IsValidIndex(SpawnPointIndex) && CandidateSpawnPoints[SpawnPointIndex])
		{
			return CandidateSpawnPoints[SpawnPointIndex]->GetSpawnLocation();
		}
	}

	const float Angle = (static_cast<float>(Index) / FMath::Max(1, DefenseEnemyCount)) * 360.0f;
	const FVector Offset(
		FMath::Cos(FMath::DegreesToRadians(Angle)) * FallbackSpawnRadius,
		FMath::Sin(FMath::DegreesToRadians(Angle)) * FallbackSpawnRadius,
		45.0f
	);

	return ExtractionLocation + Offset;
}

TSubclassOf<APGEnemyBot> APGExtractionDefenseDirector::ChooseDefenseEnemyClass(int32 Index) const
{
	if (Index == 0 && EliteEnemyClass)
	{
		return EliteEnemyClass;
	}

	if (Index % 5 == 0 && HeavyEnemyClass)
	{
		return HeavyEnemyClass;
	}

	if (Index % 3 == 1 && ShotgunEnemyClass)
	{
		return ShotgunEnemyClass;
	}

	if (Index % 3 == 2 && RusherEnemyClass)
	{
		return RusherEnemyClass;
	}

	if (RifleEnemyClass)
	{
		return RifleEnemyClass;
	}

	return APGEnemyBot::StaticClass();
}
