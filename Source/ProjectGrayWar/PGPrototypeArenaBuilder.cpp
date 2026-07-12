#include "PGPrototypeArenaBuilder.h"

#include "PGArenaAtmosphereDecorator.h"
#include "PGAfterActionReportController.h"
#include "PGCharacter.h"
#include "PGArtilleryStrikeZone.h"
#include "PGAdvancedWaveSpawner.h"
#include "PGBattlefieldHazardSpawner.h"
#include "PGBattlefieldEventDirector.h"
#include "PGBattlefieldPropsSpawner.h"
#include "PGCheckpointZone.h"
#include "PGDestructibleCover.h"
#include "PGCombatPickup.h"
#include "PGCombatIntensityDirector.h"
#include "PGDynamicCombatDirector.h"
#include "PGTacticalCompassController.h"
#include "PGEmergencySupplyDropController.h"
#include "PGEnemySpawnPoint.h"
#include "PGExplosiveBarrel.h"
#include "PGExtractionZone.h"
#include "PGExtractionDefenseDirector.h"
#include "PGExtractionSignalController.h"
#include "PGIntelObjectiveSpawner.h"
#include "PGMissionDirector.h"
#include "PGMissionTimerController.h"
#include "PGObjectiveZone.h"
#include "PGObjectiveSignalController.h"
#include "PGSecondaryObjectiveSignalController.h"
#include "PGResupplyStation.h"
#include "PGSmokeScreenSpawner.h"
#include "PGWarzoneGuideSpawner.h"
#include "PGWarRadioController.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

APGPrototypeArenaBuilder::APGPrototypeArenaBuilder()
{
	PrimaryActorTick.bCanEverTick = false;

	bBuildOnBeginPlay = true;
	bPreventDuplicateArenaBuilders = true;
	bSpawnBlockout = true;
	bSpawnMissionActors = true;
	bSpawnEnemySystem = true;
	bSpawnExplosiveBarrels = true;
	bSpawnPickups = true;
	bSpawnDestructibleCover = true;
	bSpawnMissionDirector = true;
	bSpawnWarRadioController = true;
	bSpawnMissionTimerController = true;
	bSpawnAfterActionReportController = true;
	bSpawnExtractionDefenseDirector = true;
	bSpawnExtractionSignalController = true;
	bSpawnObjectiveSignalController = true;
	bSpawnSecondaryObjectiveSignalController = true;
	bSpawnEmergencySupplyDropController = true;
	bSpawnCombatIntensityDirector = true;
	bSpawnTacticalCompassController = true;
	bSpawnDynamicCombatDirector = true;
	bSpawnBattlefieldEventDirector = true;
	bSpawnAtmosphereDecorator = true;
	bSpawnBattlefieldHazards = true;
	bSpawnBattlefieldProps = true;
	bSpawnGuideBeacons = true;
	bSpawnArtilleryStrikeZone = true;
	bSpawnSmokeScreens = true;
	bSpawnIntelObjectives = true;
	bMovePlayerToArenaStart = true;
	PlayerStartLocalLocation = FVector(-1750.0f, -1050.0f, 130.0f);
	PlayerStartYaw = 35.0f;
	MaxPlayerStartMoveAttempts = 20;
	PlayerStartMoveRetryDelay = 0.10f;
	bShowDebugLabels = true;
	ArenaScale = 1.0f;
	bHasBuilt = false;
	CurrentPlayerStartMoveAttempts = 0;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	BuilderText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("BuilderText"));
	BuilderText->SetupAttachment(SceneRoot);
	BuilderText->SetRelativeLocation(FVector(0.0f, 0.0f, 220.0f));
	BuilderText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	BuilderText->SetHorizontalAlignment(EHTA_Center);
	BuilderText->SetVerticalAlignment(EVRTA_TextCenter);
	BuilderText->SetWorldSize(36.0f);
	BuilderText->SetText(FText::FromString(TEXT("PROTOTYPE ARENA BUILDER")));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMeshObj.Succeeded())
	{
		CubeMesh = CubeMeshObj.Object;
	}
	else
	{
		CubeMesh = nullptr;
	}
}

void APGPrototypeArenaBuilder::BeginPlay()
{
	Super::BeginPlay();

	if (bBuildOnBeginPlay)
	{
		BuildArena();
	}
}

void APGPrototypeArenaBuilder::BuildArena()
{
	if (!GetWorld())
	{
		return;
	}

	if (bHasBuilt)
	{
		UE_LOG(LogTemp, Warning, TEXT("Prototype arena already built by this builder. Skipping duplicate build."));
		return;
	}

	if (ShouldSkipBecauseAnotherBuilderExists())
	{
		if (BuilderText)
		{
			BuilderText->SetText(FText::FromString(TEXT("ARENA BUILDER SKIPPED\nanother builder already exists")));
		}

		UE_LOG(LogTemp, Warning, TEXT("Prototype arena builder skipped to avoid duplicate arena."));
		return;
	}

	bHasBuilt = true;

	if (bSpawnBlockout)
	{
		BuildBlockout();
	}

	if (bSpawnDestructibleCover)
	{
		BuildDestructibleCover();
	}

	if (bSpawnMissionActors)
	{
		BuildMissionActors();
	}

	if (bSpawnEnemySystem)
	{
		BuildEnemySystem();
	}

	if (bSpawnExplosiveBarrels || bSpawnPickups)
	{
		BuildExplosivesAndPickups();
	}

	if (bSpawnMissionDirector || bSpawnWarRadioController || bSpawnMissionTimerController || bSpawnAfterActionReportController || bSpawnExtractionDefenseDirector || bSpawnExtractionSignalController || bSpawnObjectiveSignalController || bSpawnSecondaryObjectiveSignalController || bSpawnEmergencySupplyDropController || bSpawnCombatIntensityDirector || bSpawnTacticalCompassController || bSpawnDynamicCombatDirector || bSpawnBattlefieldEventDirector || bSpawnAtmosphereDecorator || bSpawnBattlefieldHazards || bSpawnBattlefieldProps || bSpawnGuideBeacons || bSpawnArtilleryStrikeZone || bSpawnSmokeScreens || bSpawnIntelObjectives)
	{
		BuildDirectorAtmosphereAndHazards();
	}

	if (bMovePlayerToArenaStart)
	{
		TryMovePlayerToArenaStart();
	}

	if (BuilderText)
	{
		BuilderText->SetText(FText::FromString(TEXT("FULL WARZONE BUILT\nplayer start -> radio -> mission timer -> after action report -> extraction defense -> extraction signal -> objective signal -> secondary signal -> emergency supply drop -> combat intensity -> tactical compass -> dynamic combat director -> battlefield event director -> destructible cover -> objective -> extraction -> hazards -> props -> guide beacons -> artillery -> smoke screens -> intel -> mission complete")));
	}

	UE_LOG(LogTemp, Warning, TEXT("Prototype full warzone built with radio, mission timer, after action report, extraction defense, extraction signal, objective signal, secondary signal, emergency supply drop, combat intensity, tactical compass, dynamic combat director, battlefield event director, destructible cover, battlefield props, guide beacons, artillery, smoke screens and intel"));
}

bool APGPrototypeArenaBuilder::ShouldSkipBecauseAnotherBuilderExists() const
{
	if (!bPreventDuplicateArenaBuilders || !GetWorld())
	{
		return false;
	}

	TArray<AActor*> FoundBuilders;
	UGameplayStatics::GetAllActorsOfClass(
		GetWorld(),
		APGPrototypeArenaBuilder::StaticClass(),
		FoundBuilders
	);

	for (AActor* Actor : FoundBuilders)
	{
		const APGPrototypeArenaBuilder* OtherBuilder = Cast<APGPrototypeArenaBuilder>(Actor);

		if (OtherBuilder && OtherBuilder != this && OtherBuilder->GetUniqueID() < GetUniqueID())
		{
			return true;
		}
	}

	return false;
}

void APGPrototypeArenaBuilder::BuildBlockout()
{
	SpawnBlock(TEXT("Arena_Floor"), FVector(0.0f, 0.0f, -55.0f), FVector(42.0f, 28.0f, 0.45f));

	SpawnBlock(TEXT("Wall_North"), FVector(0.0f, 1450.0f, 120.0f), FVector(42.0f, 0.65f, 3.0f));
	SpawnBlock(TEXT("Wall_South"), FVector(0.0f, -1450.0f, 120.0f), FVector(42.0f, 0.65f, 3.0f));
	SpawnBlock(TEXT("Wall_East"), FVector(2150.0f, 0.0f, 120.0f), FVector(0.65f, 28.0f, 3.0f));
	SpawnBlock(TEXT("Wall_West"), FVector(-2150.0f, 0.0f, 120.0f), FVector(0.65f, 28.0f, 3.0f));

	SpawnBlock(TEXT("Cover_Left_1"), FVector(-1150.0f, -520.0f, 35.0f), FVector(4.2f, 0.8f, 1.25f));
	SpawnBlock(TEXT("Cover_Left_2"), FVector(-850.0f, 420.0f, 35.0f), FVector(3.3f, 0.8f, 1.25f));
	SpawnBlock(TEXT("Cover_Right_1"), FVector(650.0f, -560.0f, 35.0f), FVector(3.6f, 0.8f, 1.25f));
	SpawnBlock(TEXT("Cover_Right_2"), FVector(1120.0f, 440.0f, 35.0f), FVector(4.0f, 0.8f, 1.25f));

	SpawnBlock(TEXT("Pillar_A"), FVector(-250.0f, -820.0f, 80.0f), FVector(1.0f, 1.0f, 2.0f));
	SpawnBlock(TEXT("Pillar_B"), FVector(180.0f, 770.0f, 80.0f), FVector(1.0f, 1.0f, 2.0f));
	SpawnBlock(TEXT("Pillar_C"), FVector(1380.0f, -120.0f, 80.0f), FVector(1.1f, 1.1f, 2.0f));
	SpawnBlock(TEXT("Pillar_D"), FVector(-1480.0f, 160.0f, 80.0f), FVector(1.1f, 1.1f, 2.0f));

	SpawnBlock(TEXT("Extraction_Platform"), FVector(1750.0f, 1050.0f, -30.0f), FVector(5.2f, 3.8f, 0.35f));
	SpawnBlock(TEXT("Objective_Platform"), FVector(350.0f, 0.0f, -28.0f), FVector(5.0f, 5.0f, 0.35f));
	SpawnBlock(TEXT("Resupply_Platform"), FVector(-1250.0f, 1050.0f, -28.0f), FVector(3.8f, 3.2f, 0.35f));
	SpawnBlock(TEXT("Checkpoint_Platform"), FVector(-1750.0f, -1050.0f, -28.0f), FVector(3.8f, 3.2f, 0.35f));

	SpawnBlock(TEXT("Forward_Cover_A"), FVector(-250.0f, 1120.0f, 35.0f), FVector(3.2f, 0.7f, 1.15f));
	SpawnBlock(TEXT("Forward_Cover_B"), FVector(550.0f, -1040.0f, 35.0f), FVector(3.2f, 0.7f, 1.15f));
	SpawnBlock(TEXT("Mid_Cover_A"), FVector(-420.0f, 120.0f, 35.0f), FVector(0.75f, 3.4f, 1.15f));
	SpawnBlock(TEXT("Mid_Cover_B"), FVector(780.0f, 120.0f, 35.0f), FVector(0.75f, 3.4f, 1.15f));

	// Novos blocos para dividir as linhas das turrets/hazards.
	SpawnBlock(TEXT("Hazard_Cover_A"), FVector(-1320.0f, 780.0f, 35.0f), FVector(2.2f, 0.7f, 1.35f));
	SpawnBlock(TEXT("Hazard_Cover_B"), FVector(1460.0f, -760.0f, 35.0f), FVector(2.2f, 0.7f, 1.35f));
	SpawnBlock(TEXT("Mine_Warning_Block_A"), FVector(-760.0f, -260.0f, 28.0f), FVector(0.45f, 2.2f, 0.75f));
	SpawnBlock(TEXT("Mine_Warning_Block_B"), FVector(1100.0f, -360.0f, 28.0f), FVector(0.45f, 2.2f, 0.75f));

	if (bShowDebugLabels)
	{
		SpawnLabel(TEXT("START / CHECKPOINT"), FVector(-1750.0f, -1050.0f, 260.0f));
		SpawnLabel(TEXT("RESUPPLY"), FVector(-1250.0f, 1050.0f, 260.0f));
		SpawnLabel(TEXT("SECURE POINT"), FVector(350.0f, 0.0f, 280.0f));
		SpawnLabel(TEXT("EXTRACTION"), FVector(1750.0f, 1050.0f, 300.0f));
		SpawnLabel(TEXT("HAZARDS"), FVector(0.0f, -1260.0f, 280.0f));
	}
}

void APGPrototypeArenaBuilder::BuildDestructibleCover()
{
	if (!GetWorld())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	const TArray<FVector> DestructibleCoverLocations =
	{
		FVector(-1010.0f, -860.0f, 35.0f),
		FVector(-620.0f, 650.0f, 35.0f),
		FVector(120.0f, -960.0f, 35.0f),
		FVector(880.0f, 260.0f, 35.0f),
		FVector(1430.0f, 690.0f, 35.0f),
		FVector(1540.0f, -360.0f, 35.0f)
	};

	const TArray<float> DestructibleCoverYaw =
	{
		12.0f,
		-28.0f,
		24.0f,
		92.0f,
		-16.0f,
		84.0f
	};

	for (int32 Index = 0; Index < DestructibleCoverLocations.Num(); Index++)
	{
		APGDestructibleCover* DestructibleCover = GetWorld()->SpawnActor<APGDestructibleCover>(
			APGDestructibleCover::StaticClass(),
			ToWorld(DestructibleCoverLocations[Index]),
			GetYawRotation(DestructibleCoverYaw[Index]),
			SpawnParams
		);

#if WITH_EDITOR
		if (DestructibleCover)
		{
			DestructibleCover->SetActorLabel(FString::Printf(TEXT("Destructible_Cover_%d"), Index));
		}
#endif
	}

	UE_LOG(LogTemp, Warning, TEXT("Destructible cover spawned by arena builder"));
}


void APGPrototypeArenaBuilder::BuildMissionActors()
{
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	GetWorld()->SpawnActor<APGCheckpointZone>(
		APGCheckpointZone::StaticClass(),
		ToWorld(FVector(-1750.0f, -1050.0f, 40.0f)),
		GetYawRotation(0.0f),
		SpawnParams
	);

	GetWorld()->SpawnActor<APGResupplyStation>(
		APGResupplyStation::StaticClass(),
		ToWorld(FVector(-1250.0f, 1050.0f, 45.0f)),
		GetYawRotation(0.0f),
		SpawnParams
	);

	GetWorld()->SpawnActor<APGObjectiveZone>(
		APGObjectiveZone::StaticClass(),
		ToWorld(FVector(350.0f, 0.0f, 45.0f)),
		GetYawRotation(0.0f),
		SpawnParams
	);

	GetWorld()->SpawnActor<APGExtractionZone>(
		APGExtractionZone::StaticClass(),
		ToWorld(FVector(1750.0f, 1050.0f, 45.0f)),
		GetYawRotation(0.0f),
		SpawnParams
	);
}

void APGPrototypeArenaBuilder::BuildEnemySystem()
{
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	const TArray<FVector> SpawnPointLocations =
	{
		FVector(-1750.0f, 850.0f, 35.0f),
		FVector(-300.0f, 1280.0f, 35.0f),
		FVector(1350.0f, -980.0f, 35.0f),
		FVector(1820.0f, 120.0f, 35.0f),
		FVector(-1580.0f, -140.0f, 35.0f)
	};

	for (const FVector& SpawnPointLocation : SpawnPointLocations)
	{
		GetWorld()->SpawnActor<APGEnemySpawnPoint>(
			APGEnemySpawnPoint::StaticClass(),
			ToWorld(SpawnPointLocation),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	GetWorld()->SpawnActor<APGAdvancedWaveSpawner>(
		APGAdvancedWaveSpawner::StaticClass(),
		ToWorld(FVector(0.0f, 0.0f, 70.0f)),
		GetYawRotation(0.0f),
		SpawnParams
	);
}

void APGPrototypeArenaBuilder::BuildExplosivesAndPickups()
{
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	if (bSpawnExplosiveBarrels)
	{
		const TArray<FVector> BarrelLocations =
		{
			FVector(-420.0f, -520.0f, 40.0f),
			FVector(820.0f, 690.0f, 40.0f),
			FVector(1530.0f, -670.0f, 40.0f),
			FVector(-1480.0f, 520.0f, 40.0f)
		};

		for (const FVector& BarrelLocation : BarrelLocations)
		{
			GetWorld()->SpawnActor<APGExplosiveBarrel>(
				APGExplosiveBarrel::StaticClass(),
				ToWorld(BarrelLocation),
				GetYawRotation(0.0f),
				SpawnParams
			);
		}
	}

	if (bSpawnPickups)
	{
		const TArray<FVector> PickupLocations =
		{
			FVector(-680.0f, -1150.0f, 45.0f),
			FVector(980.0f, -1120.0f, 45.0f),
			FVector(1180.0f, 1030.0f, 45.0f)
		};

		for (const FVector& PickupLocation : PickupLocations)
		{
			GetWorld()->SpawnActor<APGCombatPickup>(
				APGCombatPickup::StaticClass(),
				ToWorld(PickupLocation),
				GetYawRotation(0.0f),
				SpawnParams
			);
		}
	}
}

void APGPrototypeArenaBuilder::BuildDirectorAtmosphereAndHazards()
{
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	if (bSpawnMissionDirector)
	{
		GetWorld()->SpawnActor<APGMissionDirector>(
			APGMissionDirector::StaticClass(),
			ToWorld(FVector(0.0f, -1650.0f, 210.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnWarRadioController)
	{
		GetWorld()->SpawnActor<APGWarRadioController>(
			APGWarRadioController::StaticClass(),
			ToWorld(FVector(-420.0f, -1650.0f, 225.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnMissionTimerController)
	{
		GetWorld()->SpawnActor<APGMissionTimerController>(
			APGMissionTimerController::StaticClass(),
			ToWorld(FVector(420.0f, -1650.0f, 225.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnAfterActionReportController)
	{
		GetWorld()->SpawnActor<APGAfterActionReportController>(
			APGAfterActionReportController::StaticClass(),
			ToWorld(FVector(0.0f, -1850.0f, 235.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnExtractionDefenseDirector)
	{
		GetWorld()->SpawnActor<APGExtractionDefenseDirector>(
			APGExtractionDefenseDirector::StaticClass(),
			ToWorld(FVector(780.0f, -1850.0f, 235.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnExtractionSignalController)
	{
		GetWorld()->SpawnActor<APGExtractionSignalController>(
			APGExtractionSignalController::StaticClass(),
			ToWorld(FVector(1750.0f, 1050.0f, 260.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnObjectiveSignalController)
	{
		GetWorld()->SpawnActor<APGObjectiveSignalController>(
			APGObjectiveSignalController::StaticClass(),
			ToWorld(FVector(0.0f, 0.0f, 260.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnSecondaryObjectiveSignalController)
	{
		GetWorld()->SpawnActor<APGSecondaryObjectiveSignalController>(
			APGSecondaryObjectiveSignalController::StaticClass(),
			ToWorld(FVector(-650.0f, 1000.0f, 250.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnEmergencySupplyDropController)
	{
		GetWorld()->SpawnActor<APGEmergencySupplyDropController>(
			APGEmergencySupplyDropController::StaticClass(),
			ToWorld(FVector(1450.0f, 780.0f, 120.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnCombatIntensityDirector)
	{
		GetWorld()->SpawnActor<APGCombatIntensityDirector>(
			APGCombatIntensityDirector::StaticClass(),
			ToWorld(FVector(-780.0f, -1850.0f, 235.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnTacticalCompassController)
	{
		GetWorld()->SpawnActor<APGTacticalCompassController>(
			APGTacticalCompassController::StaticClass(),
			ToWorld(FVector(-1750.0f, -1050.0f, 260.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnDynamicCombatDirector)
	{
		GetWorld()->SpawnActor<APGDynamicCombatDirector>(
			APGDynamicCombatDirector::StaticClass(),
			ToWorld(FVector(-1150.0f, -1850.0f, 235.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnBattlefieldEventDirector)
	{
		GetWorld()->SpawnActor<APGBattlefieldEventDirector>(
			APGBattlefieldEventDirector::StaticClass(),
			ToWorld(FVector(-1500.0f, -1850.0f, 235.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnAtmosphereDecorator)
	{
		GetWorld()->SpawnActor<APGArenaAtmosphereDecorator>(
			APGArenaAtmosphereDecorator::StaticClass(),
			ToWorld(FVector(0.0f, 0.0f, 260.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnBattlefieldHazards)
	{
		GetWorld()->SpawnActor<APGBattlefieldHazardSpawner>(
			APGBattlefieldHazardSpawner::StaticClass(),
			ToWorld(FVector(0.0f, 0.0f, 80.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnBattlefieldProps)
	{
		GetWorld()->SpawnActor<APGBattlefieldPropsSpawner>(
			APGBattlefieldPropsSpawner::StaticClass(),
			ToWorld(FVector(0.0f, 0.0f, 90.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnGuideBeacons)
	{
		GetWorld()->SpawnActor<APGWarzoneGuideSpawner>(
			APGWarzoneGuideSpawner::StaticClass(),
			ToWorld(FVector(0.0f, 0.0f, 105.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnArtilleryStrikeZone)
	{
		GetWorld()->SpawnActor<APGArtilleryStrikeZone>(
			APGArtilleryStrikeZone::StaticClass(),
			ToWorld(FVector(0.0f, -120.0f, 85.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnSmokeScreens)
	{
		GetWorld()->SpawnActor<APGSmokeScreenSpawner>(
			APGSmokeScreenSpawner::StaticClass(),
			ToWorld(FVector(0.0f, 0.0f, 120.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnIntelObjectives)
	{
		GetWorld()->SpawnActor<APGIntelObjectiveSpawner>(
			APGIntelObjectiveSpawner::StaticClass(),
			ToWorld(FVector(0.0f, 0.0f, 135.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}
}

void APGPrototypeArenaBuilder::TryMovePlayerToArenaStart()
{
	if (!GetWorld())
	{
		return;
	}

	CurrentPlayerStartMoveAttempts++;

	ACharacter* PlayerCharacter = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);

	if (!PlayerCharacter)
	{
		if (CurrentPlayerStartMoveAttempts < MaxPlayerStartMoveAttempts)
		{
			GetWorldTimerManager().SetTimer(
				PlayerStartMoveTimerHandle,
				this,
				&APGPrototypeArenaBuilder::TryMovePlayerToArenaStart,
				PlayerStartMoveRetryDelay,
				false
			);

			UE_LOG(LogTemp, Warning, TEXT("Player not ready for arena start move. Retrying... %d/%d"), CurrentPlayerStartMoveAttempts, MaxPlayerStartMoveAttempts);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Could not move player to arena start. Player was not found."));
		}

		return;
	}

	const FVector StartLocation = ToWorld(PlayerStartLocalLocation);
	const FRotator StartRotation = GetYawRotation(PlayerStartYaw);

	PlayerCharacter->SetActorLocationAndRotation(
		StartLocation,
		StartRotation,
		false,
		nullptr,
		ETeleportType::TeleportPhysics
	);

	if (AController* Controller = PlayerCharacter->GetController())
	{
		Controller->SetControlRotation(StartRotation);
	}

	if (APGCharacter* PGCharacter = Cast<APGCharacter>(PlayerCharacter))
	{
		PGCharacter->SetRespawnPoint(StartLocation, StartRotation);
	}

	if (BuilderText)
	{
		BuilderText->SetText(FText::FromString(TEXT("FULL WARZONE BUILT\nPLAYER MOVED TO START")));
	}

	GetWorldTimerManager().ClearTimer(PlayerStartMoveTimerHandle);

	UE_LOG(LogTemp, Warning, TEXT("Player moved to arena start and respawn point updated"));
}


AActor* APGPrototypeArenaBuilder::SpawnBlock(const FString& Name, const FVector& LocalLocation, const FVector& Scale)
{
	if (!GetWorld() || !CubeMesh)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;

	// Nao definimos SpawnParams.Name.
	// A Unreal escolhe um nome seguro e evita crash "Cannot generate unique name".
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AStaticMeshActor* StaticMeshActor = GetWorld()->SpawnActor<AStaticMeshActor>(
		AStaticMeshActor::StaticClass(),
		ToWorld(LocalLocation),
		GetYawRotation(0.0f),
		SpawnParams
	);

	if (!StaticMeshActor || !StaticMeshActor->GetStaticMeshComponent())
	{
		return StaticMeshActor;
	}

#if WITH_EDITOR
	StaticMeshActor->SetActorLabel(Name);
#endif

	UStaticMeshComponent* MeshComponent = StaticMeshActor->GetStaticMeshComponent();
	MeshComponent->SetStaticMesh(CubeMesh);
	MeshComponent->SetWorldScale3D(Scale * ArenaScale);
	MeshComponent->SetMobility(EComponentMobility::Static);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	MeshComponent->SetCollisionResponseToAllChannels(ECR_Block);

	return StaticMeshActor;
}

void APGPrototypeArenaBuilder::SpawnLabel(const FString& Label, const FVector& LocalLocation, float WorldSize)
{
	if (!GetWorld())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AActor* LabelActor = GetWorld()->SpawnActor<AActor>(
		AActor::StaticClass(),
		ToWorld(LocalLocation),
		GetYawRotation(180.0f),
		SpawnParams
	);

	if (!LabelActor)
	{
		return;
	}

	UTextRenderComponent* TextComponent = NewObject<UTextRenderComponent>(LabelActor, UTextRenderComponent::StaticClass(), TEXT("ArenaLabel"));
	LabelActor->SetRootComponent(TextComponent);

	TextComponent->RegisterComponent();
	TextComponent->SetText(FText::FromString(Label));
	TextComponent->SetHorizontalAlignment(EHTA_Center);
	TextComponent->SetVerticalAlignment(EVRTA_TextCenter);
	TextComponent->SetWorldSize(WorldSize);
	TextComponent->SetVisibility(true);
}

FVector APGPrototypeArenaBuilder::ToWorld(const FVector& LocalLocation) const
{
	const FVector ScaledLocation = LocalLocation * ArenaScale;
	return GetActorLocation() + GetActorRotation().RotateVector(ScaledLocation);
}

FRotator APGPrototypeArenaBuilder::GetYawRotation(float YawDegrees) const
{
	return GetActorRotation() + FRotator(0.0f, YawDegrees, 0.0f);
}
