#include "PGWarRadioController.h"

#include "PGExtractionZone.h"
#include "PGObjectiveZone.h"
#include "PGSecondaryObjectiveZone.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"

APGWarRadioController::APGWarRadioController()
{
	PrimaryActorTick.bCanEverTick = true;

	RadioName = TEXT("COMMAND RADIO");
	StatusRefreshInterval = 0.75f;
	BarkIntervalMin = 6.0f;
	BarkIntervalMax = 12.0f;
	bShowDebugText = true;
	bLogRadioMessages = true;
	bCacheActorsOnBeginPlay = true;

	NextStatusRefreshTime = 0.0f;
	NextBarkTime = 0.0f;
	LastMessageTime = 0.0f;

	CurrentStatusLine = TEXT("Radio booting...");
	CurrentBarkLine = TEXT("Stand by for orders.");

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	RadioLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RadioLight"));
	RadioLight->SetupAttachment(SceneRoot);
	RadioLight->SetRelativeLocation(FVector(0.0f, 0.0f, 105.0f));
	RadioLight->SetLightColor(FLinearColor(0.1f, 0.55f, 1.0f, 1.0f));
	RadioLight->SetIntensity(1200.0f);
	RadioLight->SetAttenuationRadius(420.0f);

	RadioText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("RadioText"));
	RadioText->SetupAttachment(SceneRoot);
	RadioText->SetRelativeLocation(FVector(0.0f, 0.0f, 190.0f));
	RadioText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	RadioText->SetHorizontalAlignment(EHTA_Center);
	RadioText->SetVerticalAlignment(EVRTA_TextCenter);
	RadioText->SetWorldSize(25.0f);
}

void APGWarRadioController::BeginPlay()
{
	Super::BeginPlay();

	if (bCacheActorsOnBeginPlay)
	{
		CacheMissionActors();
	}

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	NextStatusRefreshTime = Now;
	NextBarkTime = Now + 2.0f;

	UpdateMissionStatus();
	UpdateBark();
	UpdateRadioText();

	UE_LOG(LogTemp, Warning, TEXT("War radio controller online"));
}

void APGWarRadioController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now >= NextStatusRefreshTime)
	{
		UpdateMissionStatus();
		NextStatusRefreshTime = Now + StatusRefreshInterval;
	}

	if (Now >= NextBarkTime)
	{
		UpdateBark();
		NextBarkTime = Now + FMath::FRandRange(BarkIntervalMin, BarkIntervalMax);
	}

	UpdateRadioVisual(DeltaTime);
	UpdateRadioText();
}

void APGWarRadioController::CacheMissionActors()
{
	CachedObjectives.Empty();
	CachedExtractions.Empty();
	CachedSecondaryObjectives.Empty();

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
			CachedSecondaryObjectives.Add(Secondary);
		}
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("War radio cached mission actors | Objectives: %d | Extractions: %d | Secondaries: %d"),
		CachedObjectives.Num(),
		CachedExtractions.Num(),
		CachedSecondaryObjectives.Num()
	);
}

void APGWarRadioController::UpdateMissionStatus()
{
	if (!GetWorld())
	{
		return;
	}

	if (CachedObjectives.Num() == 0 && CachedExtractions.Num() == 0)
	{
		CacheMissionActors();
	}

	const int32 CompletedObjectives = GetCompletedObjectiveCount();
	const int32 TotalObjectives = GetTotalObjectiveCount();
	const int32 CompletedSecondaries = GetCompletedSecondaryCount();
	const int32 TotalSecondaries = GetTotalSecondaryCount();

	if (IsAnyExtractionComplete())
	{
		CurrentStatusLine = TEXT("MISSION COMPLETE. RTB.");
	}
	else if (IsAnyExtractionUnlocked())
	{
		CurrentStatusLine = FString::Printf(
			TEXT("EXTRACTION OPEN. MOVE NOW. OBJ %d/%d | SEC %d/%d"),
			CompletedObjectives,
			TotalObjectives,
			CompletedSecondaries,
			TotalSecondaries
		);
	}
	else if (CompletedObjectives < TotalObjectives)
	{
		CurrentStatusLine = FString::Printf(
			TEXT("SECURE PRIMARY OBJECTIVE. OBJ %d/%d | SEC %d/%d"),
			CompletedObjectives,
			TotalObjectives,
			CompletedSecondaries,
			TotalSecondaries
		);
	}
	else
	{
		CurrentStatusLine = FString::Printf(
			TEXT("OBJECTIVES SECURED. FIND EXTRACTION. SEC %d/%d"),
			CompletedSecondaries,
			TotalSecondaries
		);
	}
}

void APGWarRadioController::UpdateBark()
{
	CurrentBarkLine = PickCombatBark();
	LastMessageTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

	if (bLogRadioMessages)
	{
		UE_LOG(LogTemp, Warning, TEXT("RADIO: %s"), *CurrentBarkLine);
	}
}

void APGWarRadioController::UpdateRadioVisual(float DeltaTime)
{
	if (!RadioLight || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();
	const float Pulse = (FMath::Sin(Time * 6.0f) + 1.0f) * 0.5f;
	const float MessageAge = Time - LastMessageTime;
	const float MessageBoost = FMath::Clamp(1.0f - (MessageAge / 1.2f), 0.0f, 1.0f);

	RadioLight->SetIntensity(FMath::Lerp(650.0f, 2800.0f, FMath::Max(Pulse * 0.65f, MessageBoost)));
}

void APGWarRadioController::UpdateRadioText()
{
	if (!RadioText)
	{
		return;
	}

	RadioText->SetVisibility(bShowDebugText, true);

	const FString Label = FString::Printf(
		TEXT("%s\n%s\nRADIO: %s"),
		*RadioName,
		*CurrentStatusLine,
		*CurrentBarkLine
	);

	RadioText->SetText(FText::FromString(Label));
}

int32 APGWarRadioController::GetCompletedObjectiveCount() const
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

int32 APGWarRadioController::GetTotalObjectiveCount() const
{
	return CachedObjectives.Num();
}

int32 APGWarRadioController::GetCompletedSecondaryCount() const
{
	int32 Count = 0;

	for (const APGSecondaryObjectiveZone* Secondary : CachedSecondaryObjectives)
	{
		if (Secondary && Secondary->IsCompleted())
		{
			Count++;
		}
	}

	return Count;
}

int32 APGWarRadioController::GetTotalSecondaryCount() const
{
	return CachedSecondaryObjectives.Num();
}

bool APGWarRadioController::IsAnyExtractionUnlocked() const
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

bool APGWarRadioController::IsAnyExtractionComplete() const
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

FString APGWarRadioController::PickCombatBark() const
{
	const TArray<FString> Barks =
	{
		TEXT("Keep your head down."),
		TEXT("Smoke is cover. Use it."),
		TEXT("Watch the flanks."),
		TEXT("Enemy movement near the objective."),
		TEXT("Artillery pattern is unstable."),
		TEXT("Resupply if you are dry."),
		TEXT("Push when they reload."),
		TEXT("Do not stand in the open."),
		TEXT("Secondary targets are optional, but valuable."),
		TEXT("Extraction stays locked until the point is secure.")
	};

	if (Barks.Num() <= 0)
	{
		return TEXT("No traffic.");
	}

	return Barks[FMath::RandRange(0, Barks.Num() - 1)];
}
