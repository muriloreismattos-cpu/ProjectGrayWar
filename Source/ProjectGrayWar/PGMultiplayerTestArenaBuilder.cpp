#include "PGMultiplayerTestArenaBuilder.h"
#include "PGTDMLiveScoreTower.h"
#include "PGTDMMatchRulesBoard.h"
#include "PGTDMLaneRouteMarker.h"
#include "PGTDMSpawnZoneMarker.h"
#include "PGTDMArenaSign.h"
#include "PGTDMClassInfoBoard.h"

#include "PGMultiplayerGameMode.h"
#include "PGMultiplayerScoreboardDebugController.h"
#include "PGTDMRoundStatusController.h"
#include "PGTDMRespawnStatusController.h"
#include "PGTDMTeamBalanceStatusController.h"
#include "PGTeamSpawnPoint.h"
#include "PGTDMLoadoutSelectPad.h"
#include "PGTDMModeInfoController.h"
#include "PGTDMCombatFeedController.h"
#include "PGTDMScoreTestPad.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"


// PG COD direction note: arena is temporary test lab.
// Final goal is classic multiplayer FPS: menu, create class, weapon categories,
// perks, streaks, map rotation, clean readable maps, and COD-like TDM pacing.
// Prototype helper boards/route markers are disabled by default to avoid visual clutter.
APGMultiplayerTestArenaBuilder::APGMultiplayerTestArenaBuilder()
{
	PrimaryActorTick.bCanEverTick = false;

	bBuildOnBeginPlay = true;
	bPreventDuplicateArenaBuilders = true;
	bSpawnBlockout = true;
	bSpawnTeamSpawns = true;
	bSpawnDebugScoreboard = true;
	bSpawnTDMRoundStatus = true;
	bSpawnTDMRespawnStatus = true;
	bSpawnTDMTeamBalanceStatus = true;
	bSpawnTDMModeInfo = true;
	bSpawnTDMCombatFeed = true;
	bSpawnTDMScoreTestPads = false;
	bDisableScoreTestPadsForRealPvP = true;
	ArenaScale = 1.0f;
	TeamSpawnPointClass = APGTeamSpawnPoint::StaticClass();
	// PG TDM loadout select pads
	bSpawnLoadoutPads = true;
	// PG TDM class info board defaults
	bSpawnTDMClassInfoBoard = false; // PG COD direction: disable prototype visual clutter by default
	// PG TDM arena signs defaults
	bSpawnTDMArenaDirectionSigns = false; // PG COD direction: disable prototype visual clutter by default
	// PG TDM spawn zone marker defaults
	bSpawnTDMSpawnZoneMarkers = false; // PG COD direction: disable prototype visual clutter by default
	// PG TDM lane route marker defaults
	bSpawnTDMLaneRouteMarkers = false; // PG COD direction: disable prototype visual clutter by default
	// PG TDM match rules board defaults
	bSpawnTDMMatchRulesBoard = false; // PG COD direction: disable prototype visual clutter by default
	// PG TDM live score tower defaults
	bSpawnTDMLiveScoreTower = false; // PG COD direction: disable prototype visual clutter by default
	TDMLiveScoreTowerClass = APGTDMLiveScoreTower::StaticClass();
	TDMMatchRulesBoardClass = APGTDMMatchRulesBoard::StaticClass();
	TDMLaneRouteMarkerClass = APGTDMLaneRouteMarker::StaticClass();
	TDMSpawnZoneMarkerClass = APGTDMSpawnZoneMarker::StaticClass();
	TDMArenaSignClass = APGTDMArenaSign::StaticClass();
	TDMClassInfoBoardClass = APGTDMClassInfoBoard::StaticClass();
	LoadoutSelectPadClass = APGTDMLoadoutSelectPad::StaticClass();
	bHasBuilt = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	BuilderText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("BuilderText"));
	BuilderText->SetupAttachment(SceneRoot);
	BuilderText->SetRelativeLocation(FVector(0.0f, 0.0f, 300.0f));
	BuilderText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	BuilderText->SetHorizontalAlignment(EHTA_Center);
	BuilderText->SetVerticalAlignment(EVRTA_TextCenter);
	BuilderText->SetWorldSize(32.0f);
	BuilderText->SetText(FText::FromString(TEXT("PG Multiplayer Test Arena Builder")));
}

void APGMultiplayerTestArenaBuilder::BeginPlay()
{
	Super::BeginPlay();

	if (!bBuildOnBeginPlay)
	{
		return;
	}

	if (bPreventDuplicateArenaBuilders && ShouldSkipBecauseAnotherBuilderExists())
	{
		UE_LOG(LogTemp, Warning, TEXT("Multiplayer test arena skipped because another builder already exists"));
		return;
	}

	BuildMultiplayerTestArena();
}

void APGMultiplayerTestArenaBuilder::BuildMultiplayerTestArena()
{
	if (bHasBuilt || !GetWorld())
	{
		return;
	}

	bHasBuilt = true;

	if (bSpawnBlockout)
	{
		BuildBlockout();
	}

	if (bSpawnTeamSpawns)
	{
		BuildTeamSpawns();
	if (bSpawnLoadoutPads)
	{
		// PG TDM loadout pads build call
		BuildLoadoutPads();
	if (bSpawnTDMClassInfoBoard)
	{
		// PG TDM class info board build call
		BuildTDMClassInfoBoard();
	if (bSpawnTDMArenaDirectionSigns)
	{
		// PG TDM arena signs build call
		BuildTDMArenaDirectionSigns();
	if (bSpawnTDMSpawnZoneMarkers)
	{
		// PG TDM spawn zone marker build call
		BuildTDMSpawnZoneMarkers();
	if (bSpawnTDMLaneRouteMarkers)
	{
		// PG TDM lane route marker build call
		BuildTDMLaneRouteMarkers();
	if (bSpawnTDMMatchRulesBoard)
	{
		// PG TDM match rules board build call
		BuildTDMMatchRulesBoard();
	if (bSpawnTDMLiveScoreTower)
	{
		// PG TDM live score tower build call
		BuildTDMLiveScoreTower();
	}
	}
	}
	}
	}
	}
	}

		if (APGMultiplayerGameMode* MultiplayerGameMode = GetWorld()->GetAuthGameMode<APGMultiplayerGameMode>())
		{
			MultiplayerGameMode->MoveAllPlayersToTeamSpawns();
		}
	}

	if (bSpawnDebugScoreboard || bSpawnTDMModeInfo || bSpawnTDMCombatFeed || (bSpawnTDMScoreTestPads && !bDisableScoreTestPadsForRealPvP))
	{
		BuildDebugSystems();
	}

	if (BuilderText)
	{
		BuilderText->SetText(FText::FromString(TEXT("MULTIPLAYER TEST ARENA\nTeam spawns + scoreboard debug ready")));
	}

	UE_LOG(LogTemp, Warning, TEXT("Multiplayer test arena built"));
}

void APGMultiplayerTestArenaBuilder::BuildBlockout()
{
	SpawnBlock(TEXT("MP_Floor"), FVector(0.0f, 0.0f, -55.0f), FVector(34.0f, 24.0f, 0.55f));

	SpawnBlock(TEXT("MP_Wall_North"), FVector(0.0f, 1250.0f, 160.0f), FVector(34.0f, 0.55f, 3.0f));
	SpawnBlock(TEXT("MP_Wall_South"), FVector(0.0f, -1250.0f, 160.0f), FVector(34.0f, 0.55f, 3.0f));
	SpawnBlock(TEXT("MP_Wall_East"), FVector(1750.0f, 0.0f, 160.0f), FVector(0.55f, 24.0f, 3.0f));
	SpawnBlock(TEXT("MP_Wall_West"), FVector(-1750.0f, 0.0f, 160.0f), FVector(0.55f, 24.0f, 3.0f));

	SpawnBlock(TEXT("MP_Center_Cover_A"), FVector(-260.0f, 0.0f, 65.0f), FVector(2.5f, 0.55f, 1.35f));
	SpawnBlock(TEXT("MP_Center_Cover_B"), FVector(260.0f, 0.0f, 65.0f), FVector(2.5f, 0.55f, 1.35f));
	SpawnBlock(TEXT("MP_Center_Cover_C"), FVector(0.0f, 320.0f, 65.0f), FVector(0.55f, 2.5f, 1.35f));
	SpawnBlock(TEXT("MP_Center_Cover_D"), FVector(0.0f, -320.0f, 65.0f), FVector(0.55f, 2.5f, 1.35f));

	SpawnBlock(TEXT("MP_TeamOne_Cover_1"), FVector(-1150.0f, -650.0f, 70.0f), FVector(3.2f, 0.65f, 1.45f));
	SpawnBlock(TEXT("MP_TeamOne_Cover_2"), FVector(-1150.0f, 650.0f, 70.0f), FVector(3.2f, 0.65f, 1.45f));

	SpawnBlock(TEXT("MP_TeamTwo_Cover_1"), FVector(1150.0f, -650.0f, 70.0f), FVector(3.2f, 0.65f, 1.45f));
	SpawnBlock(TEXT("MP_TeamTwo_Cover_2"), FVector(1150.0f, 650.0f, 70.0f), FVector(3.2f, 0.65f, 1.45f));

	SpawnBlock(TEXT("MP_Lane_North_Mid"), FVector(0.0f, 820.0f, 95.0f), FVector(5.0f, 0.65f, 1.9f));
	SpawnBlock(TEXT("MP_Lane_South_Mid"), FVector(0.0f, -820.0f, 95.0f), FVector(5.0f, 0.65f, 1.9f));
}

void APGMultiplayerTestArenaBuilder::BuildTeamSpawns()
{
	SpawnTeamSpawn(EPGTeam::TeamOne, FVector(-1450.0f, -420.0f, 55.0f), 0.0f);
	SpawnTeamSpawn(EPGTeam::TeamOne, FVector(-1450.0f, 0.0f, 55.0f), 0.0f);
	SpawnTeamSpawn(EPGTeam::TeamOne, FVector(-1450.0f, 420.0f, 55.0f), 0.0f);

	SpawnTeamSpawn(EPGTeam::TeamTwo, FVector(1450.0f, -420.0f, 55.0f), 180.0f);
	SpawnTeamSpawn(EPGTeam::TeamTwo, FVector(1450.0f, 0.0f, 55.0f), 180.0f);
	SpawnTeamSpawn(EPGTeam::TeamTwo, FVector(1450.0f, 420.0f, 55.0f), 180.0f);
}


void APGMultiplayerTestArenaBuilder::BuildLoadoutPads()
{
	// PG TDM loadout pads arena spawn
	SpawnLoadoutPad(EPGTDMLoadout::Assault, FVector(-520.0f, -1040.0f, 18.0f), 0.0f);
	SpawnLoadoutPad(EPGTDMLoadout::SMG, FVector(-170.0f, -1040.0f, 18.0f), 0.0f);
	SpawnLoadoutPad(EPGTDMLoadout::Marksman, FVector(170.0f, -1040.0f, 18.0f), 0.0f);
	SpawnLoadoutPad(EPGTDMLoadout::Support, FVector(520.0f, -1040.0f, 18.0f), 0.0f);
}

APGTDMLoadoutSelectPad* APGMultiplayerTestArenaBuilder::SpawnLoadoutPad(EPGTDMLoadout Loadout, const FVector& Location, float YawDegrees)
{
	if (!GetWorld() || !LoadoutSelectPadClass)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	APGTDMLoadoutSelectPad* Pad = GetWorld()->SpawnActor<APGTDMLoadoutSelectPad>(
		LoadoutSelectPadClass,
		ToWorld(Location),
		GetYawRotation(YawDegrees),
		SpawnParams
	);

	if (Pad)
	{
		Pad->SetPadLoadout(Loadout);
	}

	return Pad;
}
void APGMultiplayerTestArenaBuilder::BuildDebugSystems()
{
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	if (bSpawnDebugScoreboard)
	{
		GetWorld()->SpawnActor<APGMultiplayerScoreboardDebugController>(
			APGMultiplayerScoreboardDebugController::StaticClass(),
			ToWorld(FVector(0.0f, -1080.0f, 260.0f)),
			GetYawRotation(0.0f),
			SpawnParams
		);
	}

	if (bSpawnTDMModeInfo)
	{
		GetWorld()->SpawnActor<APGTDMModeInfoController>(
			APGTDMModeInfoController::StaticClass(),
			ToWorld(FVector(0.0f, 1080.0f, 260.0f)),
			GetYawRotation(180.0f),
			SpawnParams
		);
	}

	if (bSpawnTDMScoreTestPads && !bDisableScoreTestPadsForRealPvP)
	{
		BuildScoreTestPads();
	}
	if (bSpawnTDMCombatFeed)
	{
		GetWorld()->SpawnActor<APGTDMCombatFeedController>(
			APGTDMCombatFeedController::StaticClass(),
			ToWorld(FVector(1420.0f, 0.0f, 320.0f)),
			GetYawRotation(-90.0f),
			SpawnParams
		);
	}
}

void APGMultiplayerTestArenaBuilder::BuildScoreTestPads()
{
	if (!GetWorld())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	APGTDMScoreTestPad* TeamOnePad = GetWorld()->SpawnActor<APGTDMScoreTestPad>(
		APGTDMScoreTestPad::StaticClass(),
		ToWorld(FVector(-520.0f, -720.0f, 35.0f)),
		GetYawRotation(0.0f),
		SpawnParams
	);

	if (TeamOnePad)
	{
		TeamOnePad->SetAwardingTeam(EPGTeam::TeamOne);
	}

	APGTDMScoreTestPad* TeamTwoPad = GetWorld()->SpawnActor<APGTDMScoreTestPad>(
		APGTDMScoreTestPad::StaticClass(),
		ToWorld(FVector(520.0f, 720.0f, 35.0f)),
		GetYawRotation(180.0f),
		SpawnParams
	);

	if (TeamTwoPad)
	{
		TeamTwoPad->SetAwardingTeam(EPGTeam::TeamTwo);
	if (bSpawnTDMRoundStatus)
	{
		GetWorld()->SpawnActor<APGTDMRoundStatusController>(
			APGTDMRoundStatusController::StaticClass(),
			ToWorld(FVector(0.0f, 1080.0f, 300.0f)),
			GetYawRotation(180.0f),
			SpawnParams
		);
	}
	}

	if (bSpawnTDMRespawnStatus)
	{
		GetWorld()->SpawnActor<APGTDMRespawnStatusController>(
			APGTDMRespawnStatusController::StaticClass(),
			ToWorld(FVector(-980.0f, 1080.0f, 300.0f)),
			GetYawRotation(180.0f),
			SpawnParams
		);
	}
	if (bSpawnTDMTeamBalanceStatus)
	{
		GetWorld()->SpawnActor<APGTDMTeamBalanceStatusController>(
			APGTDMTeamBalanceStatusController::StaticClass(),
			ToWorld(FVector(980.0f, 1080.0f, 300.0f)),
			GetYawRotation(180.0f),
			SpawnParams
		);
	}}

void APGMultiplayerTestArenaBuilder::SpawnBlock(const FString& Name, const FVector& Location, const FVector& Scale)
{
	if (!GetWorld())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AStaticMeshActor* BlockActor = GetWorld()->SpawnActor<AStaticMeshActor>(
		AStaticMeshActor::StaticClass(),
		ToWorld(Location),
		GetYawRotation(0.0f),
		SpawnParams
	);

	if (!BlockActor)
	{
		return;
	}

	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));

	if (CubeMesh)
	{
		BlockActor->GetStaticMeshComponent()->SetStaticMesh(CubeMesh);
	}

	BlockActor->SetActorScale3D(Scale * ArenaScale);
	BlockActor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Static);

#if WITH_EDITOR
	BlockActor->SetActorLabel(Name);
#endif
}

APGTeamSpawnPoint* APGMultiplayerTestArenaBuilder::SpawnTeamSpawn(EPGTeam Team, const FVector& Location, float YawDegrees)
{
	if (!GetWorld() || !TeamSpawnPointClass)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	APGTeamSpawnPoint* SpawnPoint = GetWorld()->SpawnActor<APGTeamSpawnPoint>(
		TeamSpawnPointClass,
		ToWorld(Location),
		GetYawRotation(YawDegrees),
		SpawnParams
	);

	if (SpawnPoint)
	{
		SpawnPoint->SetSpawnTeam(Team);
	}

	return SpawnPoint;
}

bool APGMultiplayerTestArenaBuilder::ShouldSkipBecauseAnotherBuilderExists() const
{
	if (!GetWorld())
	{
		return false;
	}

	TArray<AActor*> FoundBuilders;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGMultiplayerTestArenaBuilder::StaticClass(), FoundBuilders);

	for (AActor* BuilderActor : FoundBuilders)
	{
		if (BuilderActor && BuilderActor != this)
		{
			return true;
		}
	}

	return false;
}

FVector APGMultiplayerTestArenaBuilder::ToWorld(const FVector& LocalLocation) const
{
	return GetActorTransform().TransformPosition(LocalLocation * ArenaScale);
}

FRotator APGMultiplayerTestArenaBuilder::GetYawRotation(float YawDegrees) const
{
	return FRotator(0.0f, GetActorRotation().Yaw + YawDegrees, 0.0f);
}


void APGMultiplayerTestArenaBuilder::BuildTDMClassInfoBoard()
{
	if (!GetWorld())
	{
		return;
	}

	TSubclassOf<APGTDMClassInfoBoard> ClassToSpawn = TDMClassInfoBoardClass;

	if (!ClassToSpawn)
	{
		ClassToSpawn = APGTDMClassInfoBoard::StaticClass();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const FVector BoardLocation = ToWorld(FVector(0.0f, -1325.0f, 18.0f));
	const FRotator BoardRotation = GetYawRotation(0.0f);

	APGTDMClassInfoBoard* Board = GetWorld()->SpawnActor<APGTDMClassInfoBoard>(
		ClassToSpawn,
		BoardLocation,
		BoardRotation,
		SpawnParams
	);

#if WITH_EDITOR
	if (Board)
	{
		Board->SetActorLabel(TEXT("PG_TDM_Class_Info_Board"));
	}
#endif

	// PG TDM class info board spawned
}
// PG TDM class info board inline implementation include
#include "PGTDMClassInfoBoard.inl"


void APGMultiplayerTestArenaBuilder::BuildTDMArenaDirectionSigns()
{
	SpawnTDMArenaSign(
		TEXT("TEAM ONE BASE"),
		TEXT("Spawn / Regroup"),
		FColor(90, 170, 255),
		FVector(-1260.0f, -690.0f, 18.0f),
		35.0f
	);

	SpawnTDMArenaSign(
		TEXT("TEAM TWO BASE"),
		TEXT("Spawn / Regroup"),
		FColor(255, 95, 80),
		FVector(1260.0f, -690.0f, 18.0f),
		-35.0f
	);

	SpawnTDMArenaSign(
		TEXT("CENTER LANE"),
		TEXT("High contact zone"),
		FColor(255, 210, 95),
		FVector(0.0f, 0.0f, 18.0f),
		180.0f
	);

	SpawnTDMArenaSign(
		TEXT("LOADOUT ZONE"),
		TEXT("Choose class before match"),
		FColor(160, 220, 255),
		FVector(0.0f, -895.0f, 18.0f),
		0.0f
	);

	// PG TDM arena direction signs built
}

APGTDMArenaSign* APGMultiplayerTestArenaBuilder::SpawnTDMArenaSign(
	const FString& Header,
	const FString& Body,
	const FColor& Color,
	const FVector& Location,
	float YawDegrees
)
{
	if (!GetWorld())
	{
		return nullptr;
	}

	TSubclassOf<APGTDMArenaSign> ClassToSpawn = TDMArenaSignClass;

	if (!ClassToSpawn)
	{
		ClassToSpawn = APGTDMArenaSign::StaticClass();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	APGTDMArenaSign* Sign = GetWorld()->SpawnActor<APGTDMArenaSign>(
		ClassToSpawn,
		ToWorld(Location),
		GetYawRotation(YawDegrees),
		SpawnParams
	);

	if (Sign)
	{
		Sign->ConfigureSign(Header, Body, Color);

#if WITH_EDITOR
		Sign->SetActorLabel(FString::Printf(TEXT("PG_TDM_Sign_%s"), *Header));
#endif
	}

	// PG TDM arena sign spawned
	return Sign;
}
// PG TDM arena signs inline implementation include
#include "PGTDMArenaSign.inl"


void APGMultiplayerTestArenaBuilder::BuildTDMSpawnZoneMarkers()
{
	SpawnTDMSpawnZoneMarker(
		TEXT("TEAM ONE SPAWN"),
		TEXT("Regroup / Spawn Protection"),
		FColor(80, 170, 255),
		FVector(-1450.0f, 620.0f, 18.0f),
		30.0f
	);

	SpawnTDMSpawnZoneMarker(
		TEXT("TEAM TWO SPAWN"),
		TEXT("Regroup / Spawn Protection"),
		FColor(255, 85, 70),
		FVector(1450.0f, 620.0f, 18.0f),
		-30.0f
	);

	// PG TDM spawn zone markers built
}

APGTDMSpawnZoneMarker* APGMultiplayerTestArenaBuilder::SpawnTDMSpawnZoneMarker(
	const FString& Header,
	const FString& Body,
	const FColor& Color,
	const FVector& Location,
	float YawDegrees
)
{
	if (!GetWorld())
	{
		return nullptr;
	}

	TSubclassOf<APGTDMSpawnZoneMarker> ClassToSpawn = TDMSpawnZoneMarkerClass;

	if (!ClassToSpawn)
	{
		ClassToSpawn = APGTDMSpawnZoneMarker::StaticClass();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	APGTDMSpawnZoneMarker* Marker = GetWorld()->SpawnActor<APGTDMSpawnZoneMarker>(
		ClassToSpawn,
		ToWorld(Location),
		GetYawRotation(YawDegrees),
		SpawnParams
	);

	if (Marker)
	{
		Marker->ConfigureSpawnZoneMarker(Header, Body, Color);

#if WITH_EDITOR
		Marker->SetActorLabel(FString::Printf(TEXT("PG_TDM_SpawnZone_%s"), *Header));
#endif
	}

	// PG TDM spawn zone marker spawned
	return Marker;
}
// PG TDM spawn zone marker inline implementation include
#include "PGTDMSpawnZoneMarker.inl"


void APGMultiplayerTestArenaBuilder::BuildTDMLaneRouteMarkers()
{
	SpawnTDMLaneRouteMarker(
		TEXT("LEFT FLANK"),
		TEXT("Long rotate / Low cover"),
		FColor(120, 210, 255),
		FVector(-760.0f, 55.0f, 18.0f),
		90.0f
	);

	SpawnTDMLaneRouteMarker(
		TEXT("CENTER LANE"),
		TEXT("Fast contact / High danger"),
		FColor(255, 220, 95),
		FVector(0.0f, 330.0f, 18.0f),
		180.0f
	);

	SpawnTDMLaneRouteMarker(
		TEXT("RIGHT FLANK"),
		TEXT("Safe rotate / Angle control"),
		FColor(150, 255, 165),
		FVector(760.0f, 55.0f, 18.0f),
		-90.0f
	);

	SpawnTDMLaneRouteMarker(
		TEXT("MID COVER"),
		TEXT("Hold briefly, then move"),
		FColor(255, 145, 95),
		FVector(0.0f, -250.0f, 18.0f),
		0.0f
	);

	// PG TDM lane route markers built
}

APGTDMLaneRouteMarker* APGMultiplayerTestArenaBuilder::SpawnTDMLaneRouteMarker(
	const FString& Header,
	const FString& Body,
	const FColor& Color,
	const FVector& Location,
	float YawDegrees
)
{
	if (!GetWorld())
	{
		return nullptr;
	}

	TSubclassOf<APGTDMLaneRouteMarker> ClassToSpawn = TDMLaneRouteMarkerClass;

	if (!ClassToSpawn)
	{
		ClassToSpawn = APGTDMLaneRouteMarker::StaticClass();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	APGTDMLaneRouteMarker* Marker = GetWorld()->SpawnActor<APGTDMLaneRouteMarker>(
		ClassToSpawn,
		ToWorld(Location),
		GetYawRotation(YawDegrees),
		SpawnParams
	);

	if (Marker)
	{
		Marker->ConfigureLaneMarker(Header, Body, Color);

#if WITH_EDITOR
		Marker->SetActorLabel(FString::Printf(TEXT("PG_TDM_Lane_%s"), *Header));
#endif
	}

	// PG TDM lane route marker spawned
	return Marker;
}
// PG TDM lane route marker inline implementation include
#include "PGTDMLaneRouteMarker.inl"


void APGMultiplayerTestArenaBuilder::BuildTDMMatchRulesBoard()
{
	if (!GetWorld())
	{
		return;
	}

	TSubclassOf<APGTDMMatchRulesBoard> ClassToSpawn = TDMMatchRulesBoardClass;

	if (!ClassToSpawn)
	{
		ClassToSpawn = APGTDMMatchRulesBoard::StaticClass();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const FVector BoardLocation = ToWorld(FVector(0.0f, -1745.0f, 18.0f));
	const FRotator BoardRotation = GetYawRotation(0.0f);

	APGTDMMatchRulesBoard* Board = GetWorld()->SpawnActor<APGTDMMatchRulesBoard>(
		ClassToSpawn,
		BoardLocation,
		BoardRotation,
		SpawnParams
	);

#if WITH_EDITOR
	if (Board)
	{
		Board->SetActorLabel(TEXT("PG_TDM_Match_Rules_Board"));
	}
#endif

	// PG TDM match rules board spawned
}
// PG TDM match rules board inline implementation include
#include "PGTDMMatchRulesBoard.inl"


void APGMultiplayerTestArenaBuilder::BuildTDMLiveScoreTower()
{
	if (!GetWorld())
	{
		return;
	}

	TSubclassOf<APGTDMLiveScoreTower> ClassToSpawn = TDMLiveScoreTowerClass;

	if (!ClassToSpawn)
	{
		ClassToSpawn = APGTDMLiveScoreTower::StaticClass();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const FVector TowerLocation = ToWorld(FVector(0.0f, 900.0f, 18.0f));
	const FRotator TowerRotation = GetYawRotation(180.0f);

	APGTDMLiveScoreTower* Tower = GetWorld()->SpawnActor<APGTDMLiveScoreTower>(
		ClassToSpawn,
		TowerLocation,
		TowerRotation,
		SpawnParams
	);

#if WITH_EDITOR
	if (Tower)
	{
		Tower->SetActorLabel(TEXT("PG_TDM_Live_Score_Tower"));
	}
#endif

	// PG TDM live score tower spawned
}
// PG TDM live score tower inline implementation include
#include "PGTDMLiveScoreTower.inl"
