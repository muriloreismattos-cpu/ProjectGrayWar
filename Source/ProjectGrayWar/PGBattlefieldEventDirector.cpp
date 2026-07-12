#include "PGBattlefieldEventDirector.h"

#include "PGArtilleryStrikeZone.h"
#include "PGExtractionZone.h"
#include "PGFireDamageZone.h"
#include "PGMineTrap.h"
#include "PGObjectiveZone.h"
#include "PGSmokeScreenZone.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

APGBattlefieldEventDirector::APGBattlefieldEventDirector()
{
	PrimaryActorTick.bCanEverTick = true;

	bEnableBattlefieldEvents = true;
	bStopAfterMissionComplete = true;
	bShowText = true;
	bLogEvents = true;

	InitialDelaySeconds = 9.0f;
	ScanInterval = 0.80f;
	ObjectiveEventCooldown = 18.0f;
	ExtractionEventCooldown = 11.0f;

	MaxTotalEvents = 22;
	MaxArtilleryEvents = 8;
	MaxSmokeEvents = 7;
	MaxMineEvents = 5;
	MaxFireEvents = 4;

	EventRadiusAroundTarget = 850.0f;
	EventZOffset = 60.0f;
	bPreferPlayerForwardEvents = true;

	ArtilleryStrikeClass = APGArtilleryStrikeZone::StaticClass();
	SmokeScreenClass = APGSmokeScreenZone::StaticClass();
	MineTrapClass = APGMineTrap::StaticClass();
	FireDamageZoneClass = APGFireDamageZone::StaticClass();

	MissionStartTime = 0.0f;
	NextScanTime = 0.0f;
	LastEventTime = -9999.0f;

	TotalEventsSpawned = 0;
	ArtilleryEventsSpawned = 0;
	SmokeEventsSpawned = 0;
	MineEventsSpawned = 0;
	FireEventsSpawned = 0;

	CurrentPhase = EPGBattlefieldEventPhase::ObjectivePhase;
	CurrentStateText = TEXT("BOOTING");
	LastEventText = TEXT("No battlefield event yet.");

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	EventLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("EventLight"));
	EventLight->SetupAttachment(SceneRoot);
	EventLight->SetRelativeLocation(FVector(0.0f, 0.0f, 115.0f));
	EventLight->SetLightColor(FLinearColor(1.0f, 0.45f, 0.05f, 1.0f));
	EventLight->SetIntensity(900.0f);
	EventLight->SetAttenuationRadius(520.0f);

	EventText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("EventText"));
	EventText->SetupAttachment(SceneRoot);
	EventText->SetRelativeLocation(FVector(0.0f, 0.0f, 215.0f));
	EventText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	EventText->SetHorizontalAlignment(EHTA_Center);
	EventText->SetVerticalAlignment(EVRTA_TextCenter);
	EventText->SetWorldSize(24.0f);
}

void APGBattlefieldEventDirector::BeginPlay()
{
	Super::BeginPlay();

	MissionStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	NextScanTime = MissionStartTime + InitialDelaySeconds;
	LastEventTime = MissionStartTime - GetCurrentCooldown();

	CacheMissionActors();
	UpdatePhase();
	UpdateEventText();

	UE_LOG(LogTemp, Warning, TEXT("Battlefield event director online"));
}

void APGBattlefieldEventDirector::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now >= NextScanTime)
	{
		EvaluateBattlefieldEvents();
		NextScanTime = Now + ScanInterval;
	}

	UpdateEventVisual(DeltaTime);
	UpdateEventText();
}

void APGBattlefieldEventDirector::CacheMissionActors()
{
	CachedObjectives.Empty();
	CachedExtractions.Empty();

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

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Battlefield event director cached actors | Objectives: %d | Extractions: %d"),
		CachedObjectives.Num(),
		CachedExtractions.Num()
	);
}

void APGBattlefieldEventDirector::EvaluateBattlefieldEvents()
{
	if (!bEnableBattlefieldEvents || !GetWorld())
	{
		CurrentStateText = TEXT("DISABLED");
		return;
	}

	if (CachedObjectives.Num() == 0 && CachedExtractions.Num() == 0)
	{
		CacheMissionActors();
	}

	UpdatePhase();

	if (bStopAfterMissionComplete && CurrentPhase == EPGBattlefieldEventPhase::MissionComplete)
	{
		CurrentStateText = TEXT("MISSION COMPLETE");
		return;
	}

	if (TotalEventsSpawned >= MaxTotalEvents)
	{
		CurrentStateText = TEXT("EVENT BUDGET EMPTY");
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	const float Cooldown = GetCurrentCooldown();

	if (Now - MissionStartTime < InitialDelaySeconds)
	{
		CurrentStateText = TEXT("EVENT WARMUP");
		return;
	}

	if (Now - LastEventTime < Cooldown)
	{
		CurrentStateText = CurrentPhase == EPGBattlefieldEventPhase::ExtractionPhase
			? FString(TEXT("EXTRACTION EVENT COOLDOWN"))
			: FString(TEXT("OBJECTIVE EVENT COOLDOWN"));
		return;
	}

	SpawnNextBattlefieldEvent();
}

void APGBattlefieldEventDirector::SpawnNextBattlefieldEvent()
{
	const int32 EventIndex = TotalEventsSpawned;
	const FVector EventLocation = BuildEventLocation(EventIndex);

	const bool bExtractionPhase = CurrentPhase == EPGBattlefieldEventPhase::ExtractionPhase;

	if (bExtractionPhase && ArtilleryEventsSpawned < MaxArtilleryEvents && EventIndex % 3 == 0)
	{
		SpawnArtilleryEvent(EventLocation);
		return;
	}

	if (SmokeEventsSpawned < MaxSmokeEvents && EventIndex % 4 == 1)
	{
		SpawnSmokeEvent(EventLocation);
		return;
	}

	if (MineEventsSpawned < MaxMineEvents && EventIndex % 4 == 2)
	{
		SpawnMineEvent(EventLocation);
		return;
	}

	if (FireEventsSpawned < MaxFireEvents && EventIndex % 5 == 3)
	{
		SpawnFireEvent(EventLocation);
		return;
	}

	if (ArtilleryEventsSpawned < MaxArtilleryEvents)
	{
		SpawnArtilleryEvent(EventLocation);
		return;
	}

	if (SmokeEventsSpawned < MaxSmokeEvents)
	{
		SpawnSmokeEvent(EventLocation);
		return;
	}

	if (MineEventsSpawned < MaxMineEvents)
	{
		SpawnMineEvent(EventLocation);
		return;
	}

	if (FireEventsSpawned < MaxFireEvents)
	{
		SpawnFireEvent(EventLocation);
		return;
	}

	CurrentStateText = TEXT("ALL EVENT TYPES CAPPED");
}

void APGBattlefieldEventDirector::SpawnArtilleryEvent(const FVector& EventLocation)
{
	if (!GetWorld() || !ArtilleryStrikeClass)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AActor* EventActor = GetWorld()->SpawnActor<AActor>(
		ArtilleryStrikeClass,
		EventLocation,
		FRotator::ZeroRotator,
		SpawnParams
	);

	if (EventActor)
	{
		ArtilleryEventsSpawned++;
		TotalEventsSpawned++;
		LastEventTime = GetWorld()->GetTimeSeconds();
		CurrentStateText = TEXT("ARTILLERY EVENT");
		LastEventText = TEXT("Last event: artillery strike");

		if (bLogEvents)
		{
			UE_LOG(LogTemp, Error, TEXT("Battlefield event spawned: artillery"));
		}
	}
}

void APGBattlefieldEventDirector::SpawnSmokeEvent(const FVector& EventLocation)
{
	if (!GetWorld() || !SmokeScreenClass)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AActor* EventActor = GetWorld()->SpawnActor<AActor>(
		SmokeScreenClass,
		EventLocation,
		FRotator::ZeroRotator,
		SpawnParams
	);

	if (EventActor)
	{
		SmokeEventsSpawned++;
		TotalEventsSpawned++;
		LastEventTime = GetWorld()->GetTimeSeconds();
		CurrentStateText = TEXT("SMOKE EVENT");
		LastEventText = TEXT("Last event: smoke screen");

		if (bLogEvents)
		{
			UE_LOG(LogTemp, Warning, TEXT("Battlefield event spawned: smoke"));
		}
	}
}

void APGBattlefieldEventDirector::SpawnMineEvent(const FVector& EventLocation)
{
	if (!GetWorld() || !MineTrapClass)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AActor* EventActor = GetWorld()->SpawnActor<AActor>(
		MineTrapClass,
		EventLocation,
		FRotator::ZeroRotator,
		SpawnParams
	);

	if (EventActor)
	{
		MineEventsSpawned++;
		TotalEventsSpawned++;
		LastEventTime = GetWorld()->GetTimeSeconds();
		CurrentStateText = TEXT("MINE EVENT");
		LastEventText = TEXT("Last event: mine trap");

		if (bLogEvents)
		{
			UE_LOG(LogTemp, Warning, TEXT("Battlefield event spawned: mine"));
		}
	}
}

void APGBattlefieldEventDirector::SpawnFireEvent(const FVector& EventLocation)
{
	if (!GetWorld() || !FireDamageZoneClass)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AActor* EventActor = GetWorld()->SpawnActor<AActor>(
		FireDamageZoneClass,
		EventLocation,
		FRotator::ZeroRotator,
		SpawnParams
	);

	if (EventActor)
	{
		FireEventsSpawned++;
		TotalEventsSpawned++;
		LastEventTime = GetWorld()->GetTimeSeconds();
		CurrentStateText = TEXT("FIRE EVENT");
		LastEventText = TEXT("Last event: fire zone");

		if (bLogEvents)
		{
			UE_LOG(LogTemp, Warning, TEXT("Battlefield event spawned: fire"));
		}
	}
}

void APGBattlefieldEventDirector::UpdatePhase()
{
	if (IsAnyExtractionComplete())
	{
		CurrentPhase = EPGBattlefieldEventPhase::MissionComplete;
		return;
	}

	if (IsAnyExtractionUnlocked() || IsAnyObjectiveCaptured())
	{
		CurrentPhase = EPGBattlefieldEventPhase::ExtractionPhase;
		return;
	}

	CurrentPhase = EPGBattlefieldEventPhase::ObjectivePhase;
}

void APGBattlefieldEventDirector::UpdateEventVisual(float DeltaTime)
{
	if (!EventLight || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();

	float PulseSpeed = 2.5f;
	float MinIntensity = 500.0f;
	float MaxIntensity = 1200.0f;
	FLinearColor CurrentColor = FLinearColor(0.2f, 0.45f, 1.0f, 1.0f);

	if (CurrentPhase == EPGBattlefieldEventPhase::MissionComplete)
	{
		PulseSpeed = 4.0f;
		MinIntensity = 600.0f;
		MaxIntensity = 1800.0f;
		CurrentColor = FLinearColor(0.0f, 1.0f, 0.35f, 1.0f);
	}
	else if (CurrentStateText.Contains(TEXT("ARTILLERY")) || CurrentStateText.Contains(TEXT("FIRE")))
	{
		PulseSpeed = 12.0f;
		MinIntensity = 1800.0f;
		MaxIntensity = 5600.0f;
		CurrentColor = FLinearColor(1.0f, 0.07f, 0.02f, 1.0f);
	}
	else if (CurrentStateText.Contains(TEXT("SMOKE")))
	{
		PulseSpeed = 8.0f;
		MinIntensity = 1400.0f;
		MaxIntensity = 4200.0f;
		CurrentColor = FLinearColor(0.65f, 0.65f, 0.75f, 1.0f);
	}
	else if (CurrentStateText.Contains(TEXT("MINE")))
	{
		PulseSpeed = 9.0f;
		MinIntensity = 1500.0f;
		MaxIntensity = 3900.0f;
		CurrentColor = FLinearColor(1.0f, 0.75f, 0.02f, 1.0f);
	}
	else if (CurrentPhase == EPGBattlefieldEventPhase::ExtractionPhase)
	{
		PulseSpeed = 5.0f;
		MinIntensity = 900.0f;
		MaxIntensity = 2600.0f;
		CurrentColor = FLinearColor(1.0f, 0.35f, 0.02f, 1.0f);
	}

	const float Pulse = (FMath::Sin(Time * PulseSpeed) + 1.0f) * 0.5f;

	EventLight->SetLightColor(CurrentColor);
	EventLight->SetIntensity(FMath::Lerp(MinIntensity, MaxIntensity, Pulse));
}

void APGBattlefieldEventDirector::UpdateEventText()
{
	if (!EventText)
	{
		return;
	}

	EventText->SetVisibility(bShowText, true);

	FString PhaseLine = TEXT("PHASE: OBJECTIVE");

	if (CurrentPhase == EPGBattlefieldEventPhase::ExtractionPhase)
	{
		PhaseLine = TEXT("PHASE: EXTRACTION");
	}
	else if (CurrentPhase == EPGBattlefieldEventPhase::MissionComplete)
	{
		PhaseLine = TEXT("PHASE: COMPLETE");
	}

	const FString Label = FString::Printf(
		TEXT("BATTLEFIELD EVENT DIRECTOR\n%s\n%s\nEVENTS %d/%d\nA:%d S:%d M:%d F:%d\n%s"),
		*CurrentStateText,
		*PhaseLine,
		TotalEventsSpawned,
		MaxTotalEvents,
		ArtilleryEventsSpawned,
		SmokeEventsSpawned,
		MineEventsSpawned,
		FireEventsSpawned,
		*LastEventText
	);

	EventText->SetText(FText::FromString(Label));
}

bool APGBattlefieldEventDirector::IsAnyObjectiveCaptured() const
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

bool APGBattlefieldEventDirector::IsAnyExtractionUnlocked() const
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

bool APGBattlefieldEventDirector::IsAnyExtractionComplete() const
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

float APGBattlefieldEventDirector::GetCurrentCooldown() const
{
	return CurrentPhase == EPGBattlefieldEventPhase::ExtractionPhase
		? ExtractionEventCooldown
		: ObjectiveEventCooldown;
}

FVector APGBattlefieldEventDirector::GetEventTargetLocation() const
{
	AActor* PlayerActor = GetPlayerActor();

	if (CurrentPhase == EPGBattlefieldEventPhase::ExtractionPhase)
	{
		for (const APGExtractionZone* Extraction : CachedExtractions)
		{
			if (Extraction)
			{
				if (PlayerActor && bPreferPlayerForwardEvents)
				{
					return FMath::Lerp(PlayerActor->GetActorLocation(), Extraction->GetActorLocation(), 0.55f);
				}

				return Extraction->GetActorLocation();
			}
		}
	}

	for (const APGObjectiveZone* Objective : CachedObjectives)
	{
		if (Objective)
		{
			if (PlayerActor && bPreferPlayerForwardEvents)
			{
				return FMath::Lerp(PlayerActor->GetActorLocation(), Objective->GetActorLocation(), 0.55f);
			}

			return Objective->GetActorLocation();
		}
	}

	return PlayerActor ? PlayerActor->GetActorLocation() : GetActorLocation();
}

FVector APGBattlefieldEventDirector::BuildEventLocation(int32 EventIndex) const
{
	const FVector TargetLocation = GetEventTargetLocation();

	const float Angle = static_cast<float>((EventIndex * 87) % 360);
	const float RadiusMultiplier = 0.35f + (static_cast<float>((EventIndex * 17) % 100) / 100.0f);
	const float Radius = EventRadiusAroundTarget * RadiusMultiplier;

	const FVector Offset(
		FMath::Cos(FMath::DegreesToRadians(Angle)) * Radius,
		FMath::Sin(FMath::DegreesToRadians(Angle)) * Radius,
		EventZOffset
	);

	return TargetLocation + Offset;
}

AActor* APGBattlefieldEventDirector::GetPlayerActor() const
{
	if (!GetWorld())
	{
		return nullptr;
	}

	return UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
}
