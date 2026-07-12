#include "PGTacticalCompassController.h"

#include "PGExtractionZone.h"
#include "PGObjectiveZone.h"
#include "PGSecondaryObjectiveZone.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

APGTacticalCompassController::APGTacticalCompassController()
{
	PrimaryActorTick.bCanEverTick = true;

	bEnableCompass = true;
	bFollowPlayer = true;
	FollowDistance = 260.0f;
	FollowHeight = 105.0f;
	RefreshInterval = 0.20f;
	bShowSecondaryProgress = true;
	bShowDistance = true;
	bShowWorldDirection = true;
	bShowText = true;

	NextRefreshTime = 0.0f;
	PulseSeed = FMath::FRandRange(0.0f, 1000.0f);

	CurrentTaskLine = TEXT("TACTICAL COMPASS ONLINE");
	CurrentTargetLine = TEXT("SCANNING...");
	CurrentDistanceLine = TEXT("");
	CurrentSecondaryLine = TEXT("");

	CurrentTargetLocation = FVector::ZeroVector;
	bHasCurrentTarget = false;
	bMissionComplete = false;
	bTargetIsExtraction = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	CompassLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CompassLight"));
	CompassLight->SetupAttachment(SceneRoot);
	CompassLight->SetRelativeLocation(FVector(0.0f, 0.0f, 55.0f));
	CompassLight->SetLightColor(FLinearColor(0.1f, 0.55f, 1.0f, 1.0f));
	CompassLight->SetIntensity(850.0f);
	CompassLight->SetAttenuationRadius(260.0f);

	CompassText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("CompassText"));
	CompassText->SetupAttachment(SceneRoot);
	CompassText->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
	CompassText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	CompassText->SetHorizontalAlignment(EHTA_Center);
	CompassText->SetVerticalAlignment(EVRTA_TextCenter);
	CompassText->SetWorldSize(18.0f);
}

void APGTacticalCompassController::BeginPlay()
{
	Super::BeginPlay();

	CacheMissionActors();

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	NextRefreshTime = Now;

	UpdateMissionCompass();
	UpdateCompassText();

	UE_LOG(LogTemp, Warning, TEXT("Tactical compass controller online"));
}

void APGTacticalCompassController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now >= NextRefreshTime)
	{
		UpdateMissionCompass();
		NextRefreshTime = Now + RefreshInterval;
	}

	UpdateCompassTransform(DeltaTime);
	UpdateCompassVisual(DeltaTime);
	UpdateCompassText();
}

void APGTacticalCompassController::CacheMissionActors()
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
		TEXT("Tactical compass cached mission actors | Objectives: %d | Extractions: %d | Secondaries: %d"),
		CachedObjectives.Num(),
		CachedExtractions.Num(),
		CachedSecondaries.Num()
	);
}

void APGTacticalCompassController::UpdateMissionCompass()
{
	if (!bEnableCompass)
	{
		CurrentTaskLine = TEXT("TACTICAL COMPASS DISABLED");
		bHasCurrentTarget = false;
		return;
	}

	if (CachedObjectives.Num() == 0 && CachedExtractions.Num() == 0)
	{
		CacheMissionActors();
	}

	bMissionComplete = IsExtractionComplete();
	bTargetIsExtraction = false;
	bHasCurrentTarget = false;

	AActor* PlayerActor = GetPlayerActor();

	if (bMissionComplete)
	{
		CurrentTaskLine = TEXT("MISSION COMPLETE");
		CurrentTargetLine = TEXT("RTB / AREA CLEAR");
		CurrentDistanceLine = TEXT("");
	}
	else if (!IsPrimaryObjectiveCaptured())
	{
		if (APGObjectiveZone* Objective = GetPrimaryObjective())
		{
			CurrentTaskLine = TEXT("CURRENT TASK: SECURE OBJECTIVE");
			CurrentTargetLine = Objective->GetObjectiveName();
			CurrentTargetLocation = Objective->GetActorLocation();
			bHasCurrentTarget = true;
		}
		else
		{
			CurrentTaskLine = TEXT("CURRENT TASK: FIND OBJECTIVE");
			CurrentTargetLine = TEXT("NO OBJECTIVE SIGNAL");
		}
	}
	else
	{
		if (APGExtractionZone* Extraction = GetPrimaryExtraction())
		{
			bTargetIsExtraction = true;
			CurrentTaskLine = IsExtractionUnlocked()
				? FString(TEXT("CURRENT TASK: MOVE TO EXTRACTION"))
				: FString(TEXT("CURRENT TASK: EXTRACTION LOCKED"));

			CurrentTargetLine = TEXT("EXTRACTION POINT");
			CurrentTargetLocation = Extraction->GetActorLocation();
			bHasCurrentTarget = true;
		}
		else
		{
			CurrentTaskLine = TEXT("CURRENT TASK: FIND EXTRACTION");
			CurrentTargetLine = TEXT("NO EXTRACTION SIGNAL");
		}
	}

	if (bHasCurrentTarget && PlayerActor)
	{
		const float DistanceMeters = FVector::Dist(PlayerActor->GetActorLocation(), CurrentTargetLocation) / 100.0f;
		const FString Direction = BuildDirectionString(PlayerActor->GetActorLocation(), CurrentTargetLocation);

		if (bShowDistance && bShowWorldDirection)
		{
			CurrentDistanceLine = FString::Printf(TEXT("%.0fm | %s"), DistanceMeters, *Direction);
		}
		else if (bShowDistance)
		{
			CurrentDistanceLine = FString::Printf(TEXT("%.0fm"), DistanceMeters);
		}
		else if (bShowWorldDirection)
		{
			CurrentDistanceLine = Direction;
		}
		else
		{
			CurrentDistanceLine = TEXT("");
		}
	}

	if (bShowSecondaryProgress)
	{
		CurrentSecondaryLine = FString::Printf(
			TEXT("OPTIONAL %d/%d"),
			GetCompletedSecondaryCount(),
			GetTotalSecondaryCount()
		);
	}
	else
	{
		CurrentSecondaryLine = TEXT("");
	}
}

void APGTacticalCompassController::UpdateCompassTransform(float DeltaTime)
{
	if (!bFollowPlayer)
	{
		return;
	}

	AActor* PlayerActor = GetPlayerActor();

	if (!PlayerActor)
	{
		return;
	}

	APawn* PlayerPawn = Cast<APawn>(PlayerActor);
	FRotator ViewRotation = PlayerActor->GetActorRotation();

	if (PlayerPawn && PlayerPawn->GetController())
	{
		ViewRotation = PlayerPawn->GetController()->GetControlRotation();
	}

	const FRotator YawOnlyRotation(0.0f, ViewRotation.Yaw, 0.0f);
	const FVector DesiredLocation =
		PlayerActor->GetActorLocation()
		+ YawOnlyRotation.Vector() * FollowDistance
		+ FVector(0.0f, 0.0f, FollowHeight);

	const FRotator DesiredRotation(0.0f, ViewRotation.Yaw + 180.0f, 0.0f);

	SetActorLocation(FMath::VInterpTo(GetActorLocation(), DesiredLocation, DeltaTime, 12.0f));
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), DesiredRotation, DeltaTime, 14.0f));
}

void APGTacticalCompassController::UpdateCompassVisual(float DeltaTime)
{
	if (!CompassLight || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();
	float PulseSpeed = 3.0f;
	float MinIntensity = 450.0f;
	float MaxIntensity = 1200.0f;
	FLinearColor CurrentColor = FLinearColor(0.1f, 0.55f, 1.0f, 1.0f);

	if (bMissionComplete)
	{
		PulseSpeed = 7.5f;
		MinIntensity = 1200.0f;
		MaxIntensity = 3400.0f;
		CurrentColor = FLinearColor(0.1f, 1.0f, 0.45f, 1.0f);
	}
	else if (bTargetIsExtraction)
	{
		PulseSpeed = 6.0f;
		MinIntensity = 900.0f;
		MaxIntensity = 2600.0f;
		CurrentColor = FLinearColor(0.0f, 0.95f, 0.22f, 1.0f);
	}
	else
	{
		PulseSpeed = 4.5f;
		MinIntensity = 700.0f;
		MaxIntensity = 2100.0f;
		CurrentColor = FLinearColor(1.0f, 0.55f, 0.02f, 1.0f);
	}

	const float Pulse = (FMath::Sin((Time + PulseSeed) * PulseSpeed) + 1.0f) * 0.5f;

	CompassLight->SetLightColor(CurrentColor);
	CompassLight->SetIntensity(FMath::Lerp(MinIntensity, MaxIntensity, Pulse));
}

void APGTacticalCompassController::UpdateCompassText()
{
	if (!CompassText)
	{
		return;
	}

	CompassText->SetVisibility(bShowText, true);

	const FString Label = FString::Printf(
		TEXT("TACTICAL COMPASS\n%s\n%s\n%s\n%s"),
		*CurrentTaskLine,
		*CurrentTargetLine,
		*CurrentDistanceLine,
		*CurrentSecondaryLine
	);

	CompassText->SetText(FText::FromString(Label));
}

AActor* APGTacticalCompassController::GetPlayerActor() const
{
	if (!GetWorld())
	{
		return nullptr;
	}

	if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0))
	{
		return PlayerPawn;
	}

	if (ACharacter* PlayerCharacter = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0))
	{
		return PlayerCharacter;
	}

	return nullptr;
}

APGObjectiveZone* APGTacticalCompassController::GetPrimaryObjective() const
{
	for (APGObjectiveZone* Objective : CachedObjectives)
	{
		if (Objective)
		{
			return Objective;
		}
	}

	return nullptr;
}

APGExtractionZone* APGTacticalCompassController::GetPrimaryExtraction() const
{
	for (APGExtractionZone* Extraction : CachedExtractions)
	{
		if (Extraction)
		{
			return Extraction;
		}
	}

	return nullptr;
}

bool APGTacticalCompassController::IsPrimaryObjectiveCaptured() const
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

bool APGTacticalCompassController::IsExtractionUnlocked() const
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

bool APGTacticalCompassController::IsExtractionComplete() const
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

int32 APGTacticalCompassController::GetCompletedSecondaryCount() const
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

int32 APGTacticalCompassController::GetTotalSecondaryCount() const
{
	return CachedSecondaries.Num();
}

FString APGTacticalCompassController::BuildDirectionString(const FVector& FromLocation, const FVector& ToLocation) const
{
	const FVector Direction = (ToLocation - FromLocation).GetSafeNormal2D();

	if (Direction.IsNearlyZero())
	{
		return TEXT("ON TARGET");
	}

	const float AngleDeg = FMath::UnwindDegrees(FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X)));

	if (AngleDeg >= -22.5f && AngleDeg < 22.5f)
	{
		return TEXT("EAST");
	}
	if (AngleDeg >= 22.5f && AngleDeg < 67.5f)
	{
		return TEXT("NORTH-EAST");
	}
	if (AngleDeg >= 67.5f && AngleDeg < 112.5f)
	{
		return TEXT("NORTH");
	}
	if (AngleDeg >= 112.5f && AngleDeg < 157.5f)
	{
		return TEXT("NORTH-WEST");
	}
	if (AngleDeg >= -67.5f && AngleDeg < -22.5f)
	{
		return TEXT("SOUTH-EAST");
	}
	if (AngleDeg >= -112.5f && AngleDeg < -67.5f)
	{
		return TEXT("SOUTH");
	}
	if (AngleDeg >= -157.5f && AngleDeg < -112.5f)
	{
		return TEXT("SOUTH-WEST");
	}

	return TEXT("WEST");
}
