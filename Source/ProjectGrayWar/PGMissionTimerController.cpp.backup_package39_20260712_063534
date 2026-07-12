#include "PGMissionTimerController.h"

#include "PGCharacter.h"
#include "PGExtractionZone.h"
#include "PGObjectiveZone.h"
#include "PGSecondaryObjectiveZone.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"

APGMissionTimerController::APGMissionTimerController()
{
	PrimaryActorTick.bCanEverTick = true;

	TimerName = TEXT("MISSION TIMER");
	RefreshInterval = 0.20f;
	bAwardCompletionTimeBonus = true;
	TimeBonusBaseScore = 1800;
	TimeBonusMinimumScore = 250;
	TimeBonusDecayPerSecond = 6.0f;
	bShowDebugText = true;

	MissionStartTime = 0.0f;
	NextRefreshTime = 0.0f;
	MissionCompletedTime = 0.0f;
	bMissionCompleted = false;
	bTimeBonusAwarded = false;

	CachedStatusLine = TEXT("MISSION STARTING");
	CachedTimerLine = TEXT("00:00");
	CachedBonusLine = TEXT("TIME BONUS ARMED");

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	TimerLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TimerLight"));
	TimerLight->SetupAttachment(SceneRoot);
	TimerLight->SetRelativeLocation(FVector(0.0f, 0.0f, 105.0f));
	TimerLight->SetLightColor(FLinearColor(0.05f, 0.85f, 0.35f, 1.0f));
	TimerLight->SetIntensity(1250.0f);
	TimerLight->SetAttenuationRadius(360.0f);

	TimerText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("TimerText"));
	TimerText->SetupAttachment(SceneRoot);
	TimerText->SetRelativeLocation(FVector(0.0f, 0.0f, 190.0f));
	TimerText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	TimerText->SetHorizontalAlignment(EHTA_Center);
	TimerText->SetVerticalAlignment(EVRTA_TextCenter);
	TimerText->SetWorldSize(25.0f);
}

void APGMissionTimerController::BeginPlay()
{
	Super::BeginPlay();

	MissionStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	NextRefreshTime = MissionStartTime;

	CacheMissionActors();
	UpdateMissionTimer();
	UpdateTimerText();

	UE_LOG(LogTemp, Warning, TEXT("Mission timer controller online"));
}

void APGMissionTimerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now >= NextRefreshTime)
	{
		UpdateMissionTimer();
		CheckMissionCompletion();
		NextRefreshTime = Now + RefreshInterval;
	}

	UpdateTimerVisual(DeltaTime);
	UpdateTimerText();
}

void APGMissionTimerController::CacheMissionActors()
{
	CachedObjectives.Empty();
	CachedExtractions.Empty();
	CachedSecondaries.Empty();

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
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGSecondaryObjectiveZone::StaticClass(), FoundActors);
	for (AActor* Actor : FoundActors)
	{
		if (APGSecondaryObjectiveZone* Secondary = Cast<APGSecondaryObjectiveZone>(Actor))
		{
			CachedSecondaries.Add(Secondary);
		}
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Mission timer cached actors | Objectives: %d | Extractions: %d | Secondaries: %d"),
		CachedObjectives.Num(),
		CachedExtractions.Num(),
		CachedSecondaries.Num()
	);
}

void APGMissionTimerController::UpdateMissionTimer()
{
	if (CachedObjectives.Num() == 0 && CachedExtractions.Num() == 0)
	{
		CacheMissionActors();
	}

	const float Elapsed = bMissionCompleted ? MissionCompletedTime - MissionStartTime : GetMissionElapsedSeconds();

	CachedTimerLine = FormatTime(Elapsed);

	const int32 CompletedObjectives = GetCompletedObjectiveCount();
	const int32 TotalObjectives = GetTotalObjectiveCount();
	const int32 CompletedSecondaries = GetCompletedSecondaryCount();
	const int32 TotalSecondaries = GetTotalSecondaryCount();

	if (bMissionCompleted)
	{
		CachedStatusLine = FString::Printf(
			TEXT("MISSION COMPLETE | OBJ %d/%d | SEC %d/%d"),
			CompletedObjectives,
			TotalObjectives,
			CompletedSecondaries,
			TotalSecondaries
		);
	}
	else
	{
		CachedStatusLine = FString::Printf(
			TEXT("ACTIVE | OBJ %d/%d | SEC %d/%d"),
			CompletedObjectives,
			TotalObjectives,
			CompletedSecondaries,
			TotalSecondaries
		);
	}

	if (!bMissionCompleted)
	{
		CachedBonusLine = FString::Printf(
			TEXT("EST. TIME BONUS: +%d"),
			CalculateTimeBonus()
		);
	}
}

void APGMissionTimerController::CheckMissionCompletion()
{
	if (bMissionCompleted)
	{
		return;
	}

	if (!IsAnyExtractionComplete())
	{
		return;
	}

	bMissionCompleted = true;
	MissionCompletedTime = GetWorld() ? GetWorld()->GetTimeSeconds() : MissionStartTime;

	if (bAwardCompletionTimeBonus)
	{
		AwardTimeBonus();
	}

	UE_LOG(
		LogTemp,
		Error,
		TEXT("Mission completed in %s"),
		*FormatTime(MissionCompletedTime - MissionStartTime)
	);
}

void APGMissionTimerController::AwardTimeBonus()
{
	if (bTimeBonusAwarded)
	{
		return;
	}

	bTimeBonusAwarded = true;

	const int32 TimeBonus = CalculateTimeBonus();
	CachedBonusLine = FString::Printf(TEXT("TIME BONUS AWARDED: +%d"), TimeBonus);

	if (APGCharacter* PlayerCharacter = GetPlayerCharacter())
	{
		PlayerCharacter->AddScore(TimeBonus, TEXT("MISSION TIME BONUS"));
	}

	UE_LOG(LogTemp, Warning, TEXT("Mission time bonus awarded: %d"), TimeBonus);
}

void APGMissionTimerController::UpdateTimerVisual(float DeltaTime)
{
	if (!TimerLight || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();
	const float Pulse = (FMath::Sin(Time * (bMissionCompleted ? 8.0f : 3.5f)) + 1.0f) * 0.5f;

	if (bMissionCompleted)
	{
		TimerLight->SetLightColor(FLinearColor(0.1f, 1.0f, 0.25f, 1.0f));
		TimerLight->SetIntensity(FMath::Lerp(1600.0f, 4200.0f, Pulse));
	}
	else
	{
		TimerLight->SetLightColor(FLinearColor(0.05f, 0.85f, 0.35f, 1.0f));
		TimerLight->SetIntensity(FMath::Lerp(800.0f, 1900.0f, Pulse));
	}
}

void APGMissionTimerController::UpdateTimerText()
{
	if (!TimerText)
	{
		return;
	}

	TimerText->SetVisibility(bShowDebugText, true);

	const FString Label = FString::Printf(
		TEXT("%s\nTIME: %s\n%s\n%s"),
		*TimerName,
		*CachedTimerLine,
		*CachedStatusLine,
		*CachedBonusLine
	);

	TimerText->SetText(FText::FromString(Label));
}

float APGMissionTimerController::GetMissionElapsedSeconds() const
{
	if (!GetWorld())
	{
		return 0.0f;
	}

	return FMath::Max(0.0f, GetWorld()->GetTimeSeconds() - MissionStartTime);
}

int32 APGMissionTimerController::CalculateTimeBonus() const
{
	const float Elapsed = bMissionCompleted
		? FMath::Max(0.0f, MissionCompletedTime - MissionStartTime)
		: GetMissionElapsedSeconds();

	const int32 RawBonus = FMath::RoundToInt(static_cast<float>(TimeBonusBaseScore) - (Elapsed * TimeBonusDecayPerSecond));

	return FMath::Max(TimeBonusMinimumScore, RawBonus);
}

FString APGMissionTimerController::FormatTime(float TimeSeconds) const
{
	const int32 TotalSeconds = FMath::Max(0, FMath::FloorToInt(TimeSeconds));
	const int32 Minutes = TotalSeconds / 60;
	const int32 Seconds = TotalSeconds % 60;

	return FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds);
}

int32 APGMissionTimerController::GetCompletedObjectiveCount() const
{
	int32 Count = 0;

	for (const APGObjectiveZone* Objective : CachedObjectives)
	{
		if (Objective && Objective->IsCaptured())
		{
			Count++;
		}
	}

	return Count;
}

int32 APGMissionTimerController::GetTotalObjectiveCount() const
{
	return CachedObjectives.Num();
}

int32 APGMissionTimerController::GetCompletedSecondaryCount() const
{
	int32 Count = 0;

	for (const APGSecondaryObjectiveZone* Secondary : CachedSecondaries)
	{
		if (Secondary && Secondary->IsCompleted())
		{
			Count++;
		}
	}

	return Count;
}

int32 APGMissionTimerController::GetTotalSecondaryCount() const
{
	return CachedSecondaries.Num();
}

bool APGMissionTimerController::IsAnyExtractionComplete() const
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

APGCharacter* APGMissionTimerController::GetPlayerCharacter() const
{
	if (!GetWorld())
	{
		return nullptr;
	}

	return Cast<APGCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
}
