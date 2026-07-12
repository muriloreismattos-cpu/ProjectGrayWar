#include "PGMissionDirector.h"

#include "PGExtractionZone.h"
#include "PGObjectiveZone.h"

#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"

APGMissionDirector::APGMissionDirector()
{
	PrimaryActorTick.bCanEverTick = true;

	MissionName = TEXT("GRAY WAR TEST MISSION");
	bRequireAllObjectivesForComplete = false;
	bShowMissionText = true;
	RefreshInterval = 0.35f;

	LastRefreshTime = -999.0f;
	bMissionComplete = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	MissionText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("MissionText"));
	MissionText->SetupAttachment(SceneRoot);
	MissionText->SetRelativeLocation(FVector(0.0f, 0.0f, 190.0f));
	MissionText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	MissionText->SetHorizontalAlignment(EHTA_Center);
	MissionText->SetVerticalAlignment(EVRTA_TextCenter);
	MissionText->SetWorldSize(30.0f);
}

void APGMissionDirector::BeginPlay()
{
	Super::BeginPlay();

	CacheMissionActors();
	UpdateMissionState();
	UpdateMissionText();
}

void APGMissionDirector::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld())
	{
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();

	if (CurrentTime - LastRefreshTime < RefreshInterval)
	{
		return;
	}

	LastRefreshTime = CurrentTime;

	CacheMissionActors();
	UpdateMissionState();
	UpdateMissionText();
}

void APGMissionDirector::CacheMissionActors()
{
	ObjectiveZones.Empty();
	ExtractionZones.Empty();

	if (!GetWorld())
	{
		return;
	}

	TArray<AActor*> FoundObjectives;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGObjectiveZone::StaticClass(), FoundObjectives);

	for (AActor* Actor : FoundObjectives)
	{
		APGObjectiveZone* ObjectiveZone = Cast<APGObjectiveZone>(Actor);

		if (ObjectiveZone)
		{
			ObjectiveZones.Add(ObjectiveZone);
		}
	}

	TArray<AActor*> FoundExtractions;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGExtractionZone::StaticClass(), FoundExtractions);

	for (AActor* Actor : FoundExtractions)
	{
		APGExtractionZone* ExtractionZone = Cast<APGExtractionZone>(Actor);

		if (ExtractionZone)
		{
			ExtractionZones.Add(ExtractionZone);
		}
	}
}

void APGMissionDirector::UpdateMissionState()
{
	const bool bWasComplete = bMissionComplete;

	const int32 ExtractionCount = GetExtractionCount();
	const int32 CompletedExtractionCount = GetCompletedExtractionCount();

	bMissionComplete = ExtractionCount > 0 && CompletedExtractionCount > 0;

	if (!bWasComplete && bMissionComplete)
	{
		UE_LOG(LogTemp, Error, TEXT("MISSION DIRECTOR COMPLETE: %s"), *MissionName);
	}
}

void APGMissionDirector::UpdateMissionText()
{
	if (!MissionText)
	{
		return;
	}

	MissionText->SetVisibility(bShowMissionText, true);

	const int32 ObjectiveCount = GetObjectiveCount();
	const int32 CapturedCount = GetCapturedObjectiveCount();
	const int32 ExtractionCount = GetExtractionCount();
	const int32 CompletedExtractionCount = GetCompletedExtractionCount();

	FString CurrentTask = TEXT("SECURE OBJECTIVE");

	if (bMissionComplete)
	{
		CurrentTask = TEXT("MISSION COMPLETE");
	}
	else if (AreObjectivesComplete())
	{
		CurrentTask = TEXT("MOVE TO EXTRACTION");
	}

	const FString Label = FString::Printf(
		TEXT("%s\nTASK: %s\nOBJECTIVES: %d/%d\nEXTRACTION: %d/%d"),
		*MissionName,
		*CurrentTask,
		CapturedCount,
		ObjectiveCount,
		CompletedExtractionCount,
		ExtractionCount
	);

	MissionText->SetText(FText::FromString(Label));
}

int32 APGMissionDirector::GetObjectiveCount() const
{
	int32 Count = 0;

	for (const TWeakObjectPtr<APGObjectiveZone>& ObjectivePtr : ObjectiveZones)
	{
		if (ObjectivePtr.IsValid())
		{
			Count++;
		}
	}

	return Count;
}

int32 APGMissionDirector::GetCapturedObjectiveCount() const
{
	int32 Count = 0;

	for (const TWeakObjectPtr<APGObjectiveZone>& ObjectivePtr : ObjectiveZones)
	{
		if (ObjectivePtr.IsValid() && ObjectivePtr->IsCaptured())
		{
			Count++;
		}
	}

	return Count;
}

int32 APGMissionDirector::GetExtractionCount() const
{
	int32 Count = 0;

	for (const TWeakObjectPtr<APGExtractionZone>& ExtractionPtr : ExtractionZones)
	{
		if (ExtractionPtr.IsValid())
		{
			Count++;
		}
	}

	return Count;
}

int32 APGMissionDirector::GetCompletedExtractionCount() const
{
	int32 Count = 0;

	for (const TWeakObjectPtr<APGExtractionZone>& ExtractionPtr : ExtractionZones)
	{
		if (ExtractionPtr.IsValid() && ExtractionPtr->IsExtracted())
		{
			Count++;
		}
	}

	return Count;
}

bool APGMissionDirector::AreObjectivesComplete() const
{
	const int32 ObjectiveCount = GetObjectiveCount();
	const int32 CapturedCount = GetCapturedObjectiveCount();

	if (ObjectiveCount <= 0)
	{
		return true;
	}

	if (bRequireAllObjectivesForComplete)
	{
		return CapturedCount >= ObjectiveCount;
	}

	return CapturedCount > 0;
}
