#include "PGAfterActionReportController.h"

#include "PGExtractionZone.h"
#include "PGObjectiveZone.h"
#include "PGSecondaryObjectiveZone.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"

APGAfterActionReportController::APGAfterActionReportController()
{
	PrimaryActorTick.bCanEverTick = true;

	ReportName = TEXT("AFTER ACTION REPORT");
	RefreshInterval = 0.35f;
	bShowWhileMissionActive = true;
	bLogFinalReport = true;

	ExcellentTimeSeconds = 180.0f;
	GoodTimeSeconds = 300.0f;
	StandardTimeSeconds = 480.0f;

	MissionStartTime = 0.0f;
	MissionCompletedTime = 0.0f;
	NextRefreshTime = 0.0f;

	bMissionComplete = false;
	bFinalReportLogged = false;

	CachedReportLine = TEXT("Mission active.");
	CachedRankLine = TEXT("Rank pending.");
	CachedDetailLine = TEXT("Complete extraction to generate report.");

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	ReportLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ReportLight"));
	ReportLight->SetupAttachment(SceneRoot);
	ReportLight->SetRelativeLocation(FVector(0.0f, 0.0f, 115.0f));
	ReportLight->SetLightColor(FLinearColor(0.35f, 0.75f, 1.0f, 1.0f));
	ReportLight->SetIntensity(950.0f);
	ReportLight->SetAttenuationRadius(360.0f);

	ReportText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ReportText"));
	ReportText->SetupAttachment(SceneRoot);
	ReportText->SetRelativeLocation(FVector(0.0f, 0.0f, 205.0f));
	ReportText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	ReportText->SetHorizontalAlignment(EHTA_Center);
	ReportText->SetVerticalAlignment(EVRTA_TextCenter);
	ReportText->SetWorldSize(25.0f);
}

void APGAfterActionReportController::BeginPlay()
{
	Super::BeginPlay();

	MissionStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	NextRefreshTime = MissionStartTime;

	CacheMissionActors();
	UpdateReport();
	UpdateReportText();

	UE_LOG(LogTemp, Warning, TEXT("After action report controller online"));
}

void APGAfterActionReportController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now >= NextRefreshTime)
	{
		UpdateReport();
		NextRefreshTime = Now + RefreshInterval;
	}

	UpdateReportVisual(DeltaTime);
	UpdateReportText();
}

void APGAfterActionReportController::CacheMissionActors()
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
		TEXT("After action report cached actors | Objectives: %d | Extractions: %d | Secondaries: %d"),
		CachedObjectives.Num(),
		CachedExtractions.Num(),
		CachedSecondaries.Num()
	);
}

void APGAfterActionReportController::UpdateReport()
{
	if (CachedObjectives.Num() == 0 && CachedExtractions.Num() == 0)
	{
		CacheMissionActors();
	}

	const int32 CompletedObjectives = GetCompletedObjectiveCount();
	const int32 TotalObjectives = GetTotalObjectiveCount();
	const int32 CompletedSecondaries = GetCompletedSecondaryCount();
	const int32 TotalSecondaries = GetTotalSecondaryCount();

	if (!bMissionComplete && IsAnyExtractionComplete())
	{
		bMissionComplete = true;
		MissionCompletedTime = GetWorld() ? GetWorld()->GetTimeSeconds() : MissionStartTime;
	}

	const float Elapsed = bMissionComplete
		? FMath::Max(0.0f, MissionCompletedTime - MissionStartTime)
		: GetElapsedSeconds();

	if (bMissionComplete)
	{
		CachedRankLine = CalculateRank(Elapsed, CompletedSecondaries, TotalSecondaries);

		CachedReportLine = FString::Printf(
			TEXT("MISSION COMPLETE | TIME %s"),
			*FormatTime(Elapsed)
		);

		CachedDetailLine = FString::Printf(
			TEXT("PRIMARY %d/%d | SECONDARY %d/%d"),
			CompletedObjectives,
			TotalObjectives,
			CompletedSecondaries,
			TotalSecondaries
		);

		if (bLogFinalReport && !bFinalReportLogged)
		{
			bFinalReportLogged = true;

			UE_LOG(
				LogTemp,
				Error,
				TEXT("AFTER ACTION REPORT | %s | %s | %s"),
				*CachedReportLine,
				*CachedRankLine,
				*CachedDetailLine
			);
		}

		return;
	}

	CachedReportLine = FString::Printf(
		TEXT("MISSION ACTIVE | TIME %s"),
		*FormatTime(Elapsed)
	);

	CachedRankLine = TEXT("FINAL RANK PENDING");

	CachedDetailLine = FString::Printf(
		TEXT("PRIMARY %d/%d | SECONDARY %d/%d"),
		CompletedObjectives,
		TotalObjectives,
		CompletedSecondaries,
		TotalSecondaries
	);
}

void APGAfterActionReportController::UpdateReportVisual(float DeltaTime)
{
	if (!ReportLight || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();
	const float Pulse = (FMath::Sin(Time * (bMissionComplete ? 9.0f : 2.4f)) + 1.0f) * 0.5f;

	if (bMissionComplete)
	{
		ReportLight->SetLightColor(FLinearColor(0.0f, 1.0f, 0.3f, 1.0f));
		ReportLight->SetIntensity(FMath::Lerp(1800.0f, 5200.0f, Pulse));
	}
	else
	{
		ReportLight->SetLightColor(FLinearColor(0.35f, 0.75f, 1.0f, 1.0f));
		ReportLight->SetIntensity(FMath::Lerp(650.0f, 1500.0f, Pulse));
	}
}

void APGAfterActionReportController::UpdateReportText()
{
	if (!ReportText)
	{
		return;
	}

	ReportText->SetVisibility(bShowWhileMissionActive || bMissionComplete, true);

	const FString Label = FString::Printf(
		TEXT("%s\n%s\n%s\n%s"),
		*ReportName,
		*CachedReportLine,
		*CachedRankLine,
		*CachedDetailLine
	);

	ReportText->SetText(FText::FromString(Label));
}

float APGAfterActionReportController::GetElapsedSeconds() const
{
	if (!GetWorld())
	{
		return 0.0f;
	}

	return FMath::Max(0.0f, GetWorld()->GetTimeSeconds() - MissionStartTime);
}

FString APGAfterActionReportController::FormatTime(float TimeSeconds) const
{
	const int32 TotalSeconds = FMath::Max(0, FMath::FloorToInt(TimeSeconds));
	const int32 Minutes = TotalSeconds / 60;
	const int32 Seconds = TotalSeconds % 60;

	return FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds);
}

FString APGAfterActionReportController::CalculateRank(float CompletionTime, int32 CompletedSecondaries, int32 TotalSecondaries) const
{
	const bool bAllSecondaries = TotalSecondaries > 0 && CompletedSecondaries >= TotalSecondaries;
	const bool bSomeSecondaries = CompletedSecondaries > 0;

	if (CompletionTime <= ExcellentTimeSeconds && bAllSecondaries)
	{
		return TEXT("RANK: S | CLEAN SWEEP");
	}

	if (CompletionTime <= GoodTimeSeconds && (bAllSecondaries || bSomeSecondaries))
	{
		return TEXT("RANK: A | FAST AND EFFECTIVE");
	}

	if (CompletionTime <= StandardTimeSeconds)
	{
		return TEXT("RANK: B | OBJECTIVE COMPLETE");
	}

	return TEXT("RANK: C | EXTRACTION SURVIVED");
}

int32 APGAfterActionReportController::GetCompletedObjectiveCount() const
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

int32 APGAfterActionReportController::GetTotalObjectiveCount() const
{
	return CachedObjectives.Num();
}

int32 APGAfterActionReportController::GetCompletedSecondaryCount() const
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

int32 APGAfterActionReportController::GetTotalSecondaryCount() const
{
	return CachedSecondaries.Num();
}

bool APGAfterActionReportController::IsAnyExtractionComplete() const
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
