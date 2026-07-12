#include "PGDynamicCombatDirector.h"

#include "PGEliteEnemyBot.h"
#include "PGEnemyBot.h"
#include "PGEnemySpawnPoint.h"
#include "PGExtractionZone.h"
#include "PGHeavyEnemyBot.h"
#include "PGMarksmanEnemyBot.h"
#include "PGObjectiveZone.h"
#include "PGRusherEnemyBot.h"
#include "PGShotgunEnemyBot.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

APGDynamicCombatDirector::APGDynamicCombatDirector()
{
	PrimaryActorTick.bCanEverTick = true;

	bEnableDynamicCombat = true;
	bStopAfterExtractionComplete = true;
	bUseEnemySpawnPoints = true;
	bPreferSpawnFarFromPlayer = true;
	bShowText = true;
	bLogDirectorEvents = true;

	InitialDelaySeconds = 6.0f;
	ScanInterval = 0.65f;
	ObjectiveReinforcementCooldown = 13.0f;
	ExtractionReinforcementCooldown = 9.0f;
	MinimumSpawnDistanceFromPlayer = 1150.0f;
	FallbackSpawnRadius = 1650.0f;
	NearbyEnemyDistance = 950.0f;

	ObjectiveMinimumAliveEnemies = 3;
	ExtractionMinimumAliveEnemies = 6;
	MaxAliveEnemiesObjectivePhase = 9;
	MaxAliveEnemiesExtractionPhase = 15;
	ObjectiveBatchSize = 3;
	ExtractionBatchSize = 5;
	MaxDynamicEnemiesTotal = 42;

	RifleEnemyClass = APGEnemyBot::StaticClass();
	RusherEnemyClass = APGRusherEnemyBot::StaticClass();
	MarksmanEnemyClass = APGMarksmanEnemyBot::StaticClass();
	ShotgunEnemyClass = APGShotgunEnemyBot::StaticClass();
	HeavyEnemyClass = APGHeavyEnemyBot::StaticClass();
	EliteEnemyClass = APGEliteEnemyBot::StaticClass();

	MissionStartTime = 0.0f;
	LastReinforcementTime = -9999.0f;
	NextScanTime = 0.0f;

	AliveEnemyCount = 0;
	NearbyEnemyCount = 0;
	TotalDynamicEnemiesSpawned = 0;

	bExtractionPhase = false;
	bMissionComplete = false;

	CurrentDirectorState = TEXT("BOOTING");
	LastSpawnSummary = TEXT("No dynamic squad yet.");

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	DirectorLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("DirectorLight"));
	DirectorLight->SetupAttachment(SceneRoot);
	DirectorLight->SetRelativeLocation(FVector(0.0f, 0.0f, 110.0f));
	DirectorLight->SetLightColor(FLinearColor(0.2f, 0.45f, 1.0f, 1.0f));
	DirectorLight->SetIntensity(900.0f);
	DirectorLight->SetAttenuationRadius(460.0f);

	DirectorText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("DirectorText"));
	DirectorText->SetupAttachment(SceneRoot);
	DirectorText->SetRelativeLocation(FVector(0.0f, 0.0f, 205.0f));
	DirectorText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	DirectorText->SetHorizontalAlignment(EHTA_Center);
	DirectorText->SetVerticalAlignment(EVRTA_TextCenter);
	DirectorText->SetWorldSize(24.0f);
}

void APGDynamicCombatDirector::BeginPlay()
{
	Super::BeginPlay();

	MissionStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	LastReinforcementTime = MissionStartTime - GetCurrentCooldown();
	NextScanTime = MissionStartTime + InitialDelaySeconds;

	CacheMissionActors();
	ScanCombatState();
	UpdateDirectorText();

	UE_LOG(LogTemp, Warning, TEXT("Dynamic combat director online"));
}

void APGDynamicCombatDirector::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now >= NextScanTime)
	{
		ScanCombatState();
		EvaluateDynamicPressure();
		NextScanTime = Now + ScanInterval;
	}

	UpdateDirectorVisual(DeltaTime);
	UpdateDirectorText();
}

void APGDynamicCombatDirector::CacheMissionActors()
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
		TEXT("Dynamic combat cached actors | Objectives: %d | Extractions: %d | SpawnPoints: %d"),
		CachedObjectives.Num(),
		CachedExtractions.Num(),
		CachedSpawnPoints.Num()
	);
}

void APGDynamicCombatDirector::ScanCombatState()
{
	AliveEnemyCount = 0;
	NearbyEnemyCount = 0;

	if (!GetWorld())
	{
		return;
	}

	if (CachedObjectives.Num() == 0 && CachedExtractions.Num() == 0)
	{
		CacheMissionActors();
	}

	bMissionComplete = IsAnyExtractionComplete();
	bExtractionPhase = IsAnyExtractionUnlocked() || IsAnyObjectiveCaptured();

	AActor* PlayerActor = GetPlayerActor();

	TArray<AActor*> FoundEnemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGEnemyBot::StaticClass(), FoundEnemies);

	for (AActor* Actor : FoundEnemies)
	{
		APGEnemyBot* EnemyBot = Cast<APGEnemyBot>(Actor);

		if (!EnemyBot || !EnemyBot->IsAlive())
		{
			continue;
		}

		AliveEnemyCount++;

		if (PlayerActor)
		{
			const float DistanceToPlayer = FVector::Dist(PlayerActor->GetActorLocation(), EnemyBot->GetActorLocation());

			if (DistanceToPlayer <= NearbyEnemyDistance)
			{
				NearbyEnemyCount++;
			}
		}
	}
}

void APGDynamicCombatDirector::EvaluateDynamicPressure()
{
	if (!bEnableDynamicCombat || !GetWorld())
	{
		CurrentDirectorState = TEXT("DISABLED");
		return;
	}

	if (bStopAfterExtractionComplete && bMissionComplete)
	{
		CurrentDirectorState = TEXT("MISSION COMPLETE");
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now - MissionStartTime < InitialDelaySeconds)
	{
		CurrentDirectorState = TEXT("WARMUP");
		return;
	}

	if (TotalDynamicEnemiesSpawned >= MaxDynamicEnemiesTotal)
	{
		CurrentDirectorState = TEXT("SPAWN BUDGET EMPTY");
		return;
	}

	const int32 TargetMin = GetTargetMinimumAliveEnemies();
	const int32 TargetMax = GetTargetMaximumAliveEnemies();
	const int32 BatchSize = GetCurrentBatchSize();
	const float Cooldown = GetCurrentCooldown();

	if (AliveEnemyCount >= TargetMax)
	{
		CurrentDirectorState = bExtractionPhase ? TEXT("EXTRACTION SATURATED") : TEXT("OBJECTIVE SATURATED");
		return;
	}

	if (AliveEnemyCount >= TargetMin)
	{
		CurrentDirectorState = bExtractionPhase ? TEXT("EXTRACTION PRESSURE OK") : TEXT("OBJECTIVE PRESSURE OK");
		return;
	}

	if (Now - LastReinforcementTime < Cooldown)
	{
		CurrentDirectorState = bExtractionPhase ? TEXT("EXTRACTION COOLDOWN") : TEXT("OBJECTIVE COOLDOWN");
		return;
	}

	const int32 SpawnRoom = FMath::Max(0, TargetMax - AliveEnemyCount);
	const int32 BudgetRoom = FMath::Max(0, MaxDynamicEnemiesTotal - TotalDynamicEnemiesSpawned);
	const int32 RequestedSpawnCount = FMath::Min3(BatchSize, SpawnRoom, BudgetRoom);

	if (RequestedSpawnCount <= 0)
	{
		CurrentDirectorState = TEXT("NO SPAWN ROOM");
		return;
	}

	CurrentDirectorState = bExtractionPhase ? TEXT("EXTRACTION REINFORCING") : TEXT("OBJECTIVE REINFORCING");
	SpawnDynamicSquad(RequestedSpawnCount);
}

void APGDynamicCombatDirector::SpawnDynamicSquad(int32 RequestedCount)
{
	if (!GetWorld() || RequestedCount <= 0)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	int32 SpawnedCount = 0;

	for (int32 Index = 0; Index < RequestedCount; Index++)
	{
		TSubclassOf<APGEnemyBot> EnemyClass = ChooseEnemyClassForDynamicSpawn(Index);

		if (!EnemyClass)
		{
			EnemyClass = APGEnemyBot::StaticClass();
		}

		const FVector SpawnLocation = GetSpawnLocationForIndex(Index);
		const FRotator SpawnRotation = GetActorRotation();

		APGEnemyBot* Enemy = GetWorld()->SpawnActor<APGEnemyBot>(
			EnemyClass,
			SpawnLocation,
			SpawnRotation,
			SpawnParams
		);

		if (Enemy)
		{
			Enemy->SetRespawnAfterDeath(false);
			SpawnedCount++;
		}
	}

	TotalDynamicEnemiesSpawned += SpawnedCount;
	LastReinforcementTime = GetWorld()->GetTimeSeconds();

	LastSpawnSummary = FString::Printf(
		TEXT("Last squad: %d | Total dynamic: %d/%d"),
		SpawnedCount,
		TotalDynamicEnemiesSpawned,
		MaxDynamicEnemiesTotal
	);

	if (bLogDirectorEvents)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("Dynamic combat squad spawned | Count: %d | Phase: %s | AliveBefore: %d"),
			SpawnedCount,
			bExtractionPhase ? TEXT("Extraction") : TEXT("Objective"),
			AliveEnemyCount
		);
	}
}

void APGDynamicCombatDirector::UpdateDirectorVisual(float DeltaTime)
{
	if (!DirectorLight || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();

	float PulseSpeed = 2.5f;
	float MinIntensity = 500.0f;
	float MaxIntensity = 1200.0f;
	FLinearColor CurrentColor = FLinearColor(0.2f, 0.45f, 1.0f, 1.0f);

	if (bMissionComplete)
	{
		PulseSpeed = 5.5f;
		MinIntensity = 800.0f;
		MaxIntensity = 2500.0f;
		CurrentColor = FLinearColor(0.0f, 1.0f, 0.35f, 1.0f);
	}
	else if (CurrentDirectorState.Contains(TEXT("REINFORCING")))
	{
		PulseSpeed = 13.0f;
		MinIntensity = 2400.0f;
		MaxIntensity = 6500.0f;
		CurrentColor = FLinearColor(1.0f, 0.05f, 0.02f, 1.0f);
	}
	else if (bExtractionPhase)
	{
		PulseSpeed = 7.0f;
		MinIntensity = 1200.0f;
		MaxIntensity = 3600.0f;
		CurrentColor = FLinearColor(1.0f, 0.45f, 0.02f, 1.0f);
	}

	const float Pulse = (FMath::Sin(Time * PulseSpeed) + 1.0f) * 0.5f;

	DirectorLight->SetLightColor(CurrentColor);
	DirectorLight->SetIntensity(FMath::Lerp(MinIntensity, MaxIntensity, Pulse));
}

void APGDynamicCombatDirector::UpdateDirectorText()
{
	if (!DirectorText)
	{
		return;
	}

	DirectorText->SetVisibility(bShowText, true);

	const FString PhaseLine = bMissionComplete
		? FString(TEXT("PHASE: COMPLETE"))
		: (bExtractionPhase ? FString(TEXT("PHASE: EXTRACTION")) : FString(TEXT("PHASE: OBJECTIVE")));

	const FString Label = FString::Printf(
		TEXT("DYNAMIC COMBAT DIRECTOR\n%s\n%s\nALIVE %d | NEAR %d\n%s"),
		*CurrentDirectorState,
		*PhaseLine,
		AliveEnemyCount,
		NearbyEnemyCount,
		*LastSpawnSummary
	);

	DirectorText->SetText(FText::FromString(Label));
}

bool APGDynamicCombatDirector::IsAnyObjectiveCaptured() const
{
	for (const APGObjectiveZone* Objective : CachedObjectives)
	{
		if (Objective && Objective->IsCaptured())
		{
			return true;
		}
	}

	return false;
}

bool APGDynamicCombatDirector::IsAnyExtractionUnlocked() const
{
	for (const APGExtractionZone* Extraction : CachedExtractions)
	{
		if (Extraction && Extraction->IsExtractionUnlocked())
		{
			return true;
		}
	}

	return false;
}

bool APGDynamicCombatDirector::IsAnyExtractionComplete() const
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

int32 APGDynamicCombatDirector::GetTargetMinimumAliveEnemies() const
{
	return bExtractionPhase ? ExtractionMinimumAliveEnemies : ObjectiveMinimumAliveEnemies;
}

int32 APGDynamicCombatDirector::GetTargetMaximumAliveEnemies() const
{
	return bExtractionPhase ? MaxAliveEnemiesExtractionPhase : MaxAliveEnemiesObjectivePhase;
}

int32 APGDynamicCombatDirector::GetCurrentBatchSize() const
{
	return bExtractionPhase ? ExtractionBatchSize : ObjectiveBatchSize;
}

float APGDynamicCombatDirector::GetCurrentCooldown() const
{
	return bExtractionPhase ? ExtractionReinforcementCooldown : ObjectiveReinforcementCooldown;
}

FVector APGDynamicCombatDirector::GetSpawnLocationForIndex(int32 Index) const
{
	AActor* PlayerActor = GetPlayerActor();
	const FVector PlayerLocation = PlayerActor ? PlayerActor->GetActorLocation() : GetActorLocation();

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

			if (!bPreferSpawnFarFromPlayer || FVector::Dist(CandidateLocation, PlayerLocation) >= MinimumSpawnDistanceFromPlayer)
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

	const float Angle = (static_cast<float>(Index) / FMath::Max(1, GetCurrentBatchSize())) * 360.0f;
	const FVector Offset(
		FMath::Cos(FMath::DegreesToRadians(Angle)) * FallbackSpawnRadius,
		FMath::Sin(FMath::DegreesToRadians(Angle)) * FallbackSpawnRadius,
		55.0f
	);

	return PlayerLocation + Offset;
}

TSubclassOf<APGEnemyBot> APGDynamicCombatDirector::ChooseEnemyClassForDynamicSpawn(int32 Index) const
{
	const int32 GlobalIndex = TotalDynamicEnemiesSpawned + Index;

	if (bExtractionPhase && EliteEnemyClass && GlobalIndex > 0 && GlobalIndex % 13 == 0)
	{
		return EliteEnemyClass;
	}

	if (HeavyEnemyClass && GlobalIndex % 7 == 0)
	{
		return HeavyEnemyClass;
	}

	if (ShotgunEnemyClass && GlobalIndex % 4 == 1)
	{
		return ShotgunEnemyClass;
	}

	if (RusherEnemyClass && GlobalIndex % 3 == 2)
	{
		return RusherEnemyClass;
	}

	if (MarksmanEnemyClass && GlobalIndex % 5 == 3)
	{
		return MarksmanEnemyClass;
	}

	if (RifleEnemyClass)
	{
		return RifleEnemyClass;
	}

	return APGEnemyBot::StaticClass();
}

AActor* APGDynamicCombatDirector::GetPlayerActor() const
{
	if (!GetWorld())
	{
		return nullptr;
	}

	return UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
}
