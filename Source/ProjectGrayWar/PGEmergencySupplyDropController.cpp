#include "PGEmergencySupplyDropController.h"

#include "PGCombatPickup.h"
#include "PGExtractionZone.h"
#include "PGObjectiveZone.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

APGEmergencySupplyDropController::APGEmergencySupplyDropController()
{
	PrimaryActorTick.bCanEverTick = true;

	bEnableSupplyDrop = true;
	bDropOnObjectiveCaptured = true;
	bDropOnExtractionUnlocked = true;
	bOnlyDropOnce = true;
	CheckInterval = 0.35f;
	DropDelaySeconds = 2.0f;
	NumberOfPickups = 3;
	DropRadius = 260.0f;
	DropHeightOffset = 65.0f;
	bPreferExtractionLocation = true;
	bShowText = true;
	CombatPickupClass = APGCombatPickup::StaticClass();

	bDropScheduled = false;
	bDropSpawned = false;
	NextCheckTime = 0.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	DropMarkerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DropMarkerMesh"));
	DropMarkerMesh->SetupAttachment(SceneRoot);
	DropMarkerMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 22.0f));
	DropMarkerMesh->SetRelativeScale3D(FVector(0.65f, 0.65f, 0.14f));
	DropMarkerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMeshObj(
		TEXT("/Engine/BasicShapes/Cylinder.Cylinder")
	);

	if (CylinderMeshObj.Succeeded())
	{
		DropMarkerMesh->SetStaticMesh(CylinderMeshObj.Object);
	}

	DropLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("DropLight"));
	DropLight->SetupAttachment(SceneRoot);
	DropLight->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	DropLight->SetLightColor(FLinearColor(0.0f, 0.85f, 1.0f, 1.0f));
	DropLight->SetIntensity(850.0f);
	DropLight->SetAttenuationRadius(520.0f);

	DropText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("DropText"));
	DropText->SetupAttachment(SceneRoot);
	DropText->SetRelativeLocation(FVector(0.0f, 0.0f, 215.0f));
	DropText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	DropText->SetHorizontalAlignment(EHTA_Center);
	DropText->SetVerticalAlignment(EVRTA_TextCenter);
	DropText->SetWorldSize(25.0f);
}

void APGEmergencySupplyDropController::BeginPlay()
{
	Super::BeginPlay();

	CacheMissionActors();

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	NextCheckTime = Now + CheckInterval;

	UpdateSupplyDropText();

	UE_LOG(LogTemp, Warning, TEXT("Emergency supply drop controller online"));
}

void APGEmergencySupplyDropController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now >= NextCheckTime)
	{
		CheckSupplyDropTrigger();
		NextCheckTime = Now + CheckInterval;
	}

	UpdateSupplyDropVisual(DeltaTime);
	UpdateSupplyDropText();
}

void APGEmergencySupplyDropController::CacheMissionActors()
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
		TEXT("Emergency supply drop cached actors | Objectives: %d | Extractions: %d"),
		CachedObjectives.Num(),
		CachedExtractions.Num()
	);
}

void APGEmergencySupplyDropController::CheckSupplyDropTrigger()
{
	if (!bEnableSupplyDrop)
	{
		return;
	}

	if (bOnlyDropOnce && bDropSpawned)
	{
		return;
	}

	if (bDropScheduled)
	{
		return;
	}

	if (CachedObjectives.Num() == 0 && CachedExtractions.Num() == 0)
	{
		CacheMissionActors();
	}

	const bool bObjectiveTrigger = bDropOnObjectiveCaptured && IsAnyObjectiveCaptured();
	const bool bExtractionTrigger = bDropOnExtractionUnlocked && IsAnyExtractionUnlocked();

	if (bObjectiveTrigger || bExtractionTrigger)
	{
		ScheduleSupplyDrop();
	}
}

void APGEmergencySupplyDropController::ScheduleSupplyDrop()
{
	if (!GetWorld())
	{
		return;
	}

	bDropScheduled = true;

	GetWorldTimerManager().SetTimer(
		SupplyDropTimerHandle,
		this,
		&APGEmergencySupplyDropController::SpawnSupplyDrop,
		DropDelaySeconds,
		false
	);

	UE_LOG(LogTemp, Warning, TEXT("Emergency supply drop scheduled"));
}

void APGEmergencySupplyDropController::SpawnSupplyDrop()
{
	if (!GetWorld())
	{
		return;
	}

	bDropScheduled = false;
	bDropSpawned = true;

	if (!CombatPickupClass)
	{
		CombatPickupClass = APGCombatPickup::StaticClass();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	SpawnedPickups.Empty();

	for (int32 Index = 0; Index < NumberOfPickups; Index++)
	{
		const FVector PickupLocation = GetDropLocationForIndex(Index);
		const FRotator PickupRotation = FRotator(0.0f, Index * 37.0f, 0.0f);

		APGCombatPickup* Pickup = GetWorld()->SpawnActor<APGCombatPickup>(
			CombatPickupClass,
			PickupLocation,
			PickupRotation,
			SpawnParams
		);

		if (Pickup)
		{
			SpawnedPickups.Add(Pickup);
		}
	}

	SetActorLocation(GetDropCenterLocation() + FVector(0.0f, 0.0f, 25.0f));

	UE_LOG(LogTemp, Error, TEXT("Emergency supply drop spawned | Pickups: %d"), SpawnedPickups.Num());
}

void APGEmergencySupplyDropController::UpdateSupplyDropVisual(float DeltaTime)
{
	if (!DropLight || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();
	const float PulseSpeed = bDropSpawned ? 7.5f : (bDropScheduled ? 12.0f : 2.2f);
	const float Pulse = (FMath::Sin(Time * PulseSpeed) + 1.0f) * 0.5f;

	if (bDropSpawned)
	{
		DropLight->SetLightColor(FLinearColor(0.0f, 1.0f, 0.3f, 1.0f));
		DropLight->SetIntensity(FMath::Lerp(1400.0f, 4600.0f, Pulse));
	}
	else if (bDropScheduled)
	{
		DropLight->SetLightColor(FLinearColor(0.0f, 0.85f, 1.0f, 1.0f));
		DropLight->SetIntensity(FMath::Lerp(1800.0f, 5200.0f, Pulse));
	}
	else
	{
		DropLight->SetLightColor(FLinearColor(0.2f, 0.45f, 1.0f, 1.0f));
		DropLight->SetIntensity(FMath::Lerp(450.0f, 1200.0f, Pulse));
	}

	if (DropMarkerMesh)
	{
		DropMarkerMesh->AddLocalRotation(FRotator(0.0f, DeltaTime * 50.0f, 0.0f));
	}
}

void APGEmergencySupplyDropController::UpdateSupplyDropText()
{
	if (!DropText)
	{
		return;
	}

	DropText->SetVisibility(bShowText, true);

	FString StateLine;

	if (!bEnableSupplyDrop)
	{
		StateLine = TEXT("DISABLED");
	}
	else if (bDropSpawned)
	{
		StateLine = FString::Printf(TEXT("SUPPLIES DROPPED\nPICKUPS: %d"), SpawnedPickups.Num());
	}
	else if (bDropScheduled)
	{
		StateLine = TEXT("INBOUND");
	}
	else
	{
		StateLine = TEXT("WAITING FOR OBJECTIVE");
	}

	const FString Label = FString::Printf(
		TEXT("EMERGENCY SUPPLY DROP\n%s"),
		*StateLine
	);

	DropText->SetText(FText::FromString(Label));
}

bool APGEmergencySupplyDropController::IsAnyObjectiveCaptured() const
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

bool APGEmergencySupplyDropController::IsAnyExtractionUnlocked() const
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

FVector APGEmergencySupplyDropController::GetDropCenterLocation() const
{
	if (bPreferExtractionLocation)
	{
		for (const APGExtractionZone* Extraction : CachedExtractions)
		{
			if (Extraction)
			{
				return Extraction->GetActorLocation() + FVector(-260.0f, -180.0f, DropHeightOffset);
			}
		}
	}

	return GetActorLocation() + FVector(0.0f, 0.0f, DropHeightOffset);
}

FVector APGEmergencySupplyDropController::GetDropLocationForIndex(int32 Index) const
{
	const FVector Center = GetDropCenterLocation();

	if (NumberOfPickups <= 1)
	{
		return Center;
	}

	const float Angle = (static_cast<float>(Index) / static_cast<float>(NumberOfPickups)) * 360.0f;
	const FVector Offset(
		FMath::Cos(FMath::DegreesToRadians(Angle)) * DropRadius,
		FMath::Sin(FMath::DegreesToRadians(Angle)) * DropRadius,
		0.0f
	);

	return Center + Offset;
}
