#include "PGMultiplayerScoreboardDebugController.h"

#include "PGMultiplayerGameState.h"
#include "PGMultiplayerTypes.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"

APGMultiplayerScoreboardDebugController::APGMultiplayerScoreboardDebugController()
{
	PrimaryActorTick.bCanEverTick = true;

	bShowScoreboard = true;
	RefreshInterval = 0.25f;
	NextRefreshTime = 0.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	ScoreboardLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ScoreboardLight"));
	ScoreboardLight->SetupAttachment(SceneRoot);
	ScoreboardLight->SetRelativeLocation(FVector(0.0f, 0.0f, 115.0f));
	ScoreboardLight->SetLightColor(FLinearColor(0.1f, 0.45f, 1.0f, 1.0f));
	ScoreboardLight->SetIntensity(1600.0f);
	ScoreboardLight->SetAttenuationRadius(500.0f);

	ScoreboardText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ScoreboardText"));
	ScoreboardText->SetupAttachment(SceneRoot);
	ScoreboardText->SetRelativeLocation(FVector(0.0f, 0.0f, 220.0f));
	ScoreboardText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	ScoreboardText->SetHorizontalAlignment(EHTA_Center);
	ScoreboardText->SetVerticalAlignment(EVRTA_TextCenter);
	ScoreboardText->SetWorldSize(23.0f);
}

void APGMultiplayerScoreboardDebugController::BeginPlay()
{
	Super::BeginPlay();

	UpdateScoreboardText();

	UE_LOG(LogTemp, Warning, TEXT("Multiplayer scoreboard debug controller online"));
}

void APGMultiplayerScoreboardDebugController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now >= NextRefreshTime)
	{
		UpdateScoreboardText();
		NextRefreshTime = Now + RefreshInterval;
	}
}

void APGMultiplayerScoreboardDebugController::UpdateScoreboardText()
{
	if (!ScoreboardText)
	{
		return;
	}

	ScoreboardText->SetVisibility(bShowScoreboard, true);

	APGMultiplayerGameState* PGGameState = GetWorld() ? GetWorld()->GetGameState<APGMultiplayerGameState>() : nullptr;

	if (!PGGameState)
	{
		ScoreboardText->SetText(FText::FromString(TEXT("MULTIPLAYER SCOREBOARD\nNo PGMultiplayerGameState active")));
		return;
	}

	FString ScoreboardString = FString::Printf(
		TEXT("MULTIPLAYER SCOREBOARD\n%s\nTEAM ONE %d  |  TEAM TWO %d\n"),
		*BuildPhaseString(),
		PGGameState->GetTeamScore(EPGTeam::TeamOne),
		PGGameState->GetTeamScore(EPGTeam::TeamTwo)
	);

	const TArray<FPGScoreboardEntry> Entries = PGGameState->BuildScoreboardEntries();

	if (Entries.Num() <= 0)
	{
		ScoreboardString += TEXT("Waiting for players...");
	}
	else
	{
		for (const FPGScoreboardEntry& Entry : Entries)
		{
			const FString TeamName = Entry.Team == EPGTeam::TeamOne
				? FString(TEXT("T1"))
				: (Entry.Team == EPGTeam::TeamTwo ? FString(TEXT("T2")) : FString(TEXT("N")));

			ScoreboardString += FString::Printf(
				TEXT("\n[%s] %s | K:%d D:%d A:%d S:%d"),
				*TeamName,
				*Entry.PlayerName,
				Entry.Kills,
				Entry.Deaths,
				Entry.Assists,
				Entry.MatchScore
			);
		}
	}

	ScoreboardText->SetText(FText::FromString(ScoreboardString));
}

FString APGMultiplayerScoreboardDebugController::BuildPhaseString() const
{
	const APGMultiplayerGameState* PGGameState = GetWorld() ? GetWorld()->GetGameState<APGMultiplayerGameState>() : nullptr;

	if (!PGGameState)
	{
		return TEXT("NO GAMESTATE");
	}

	const EPGMultiplayerMatchPhase Phase = PGGameState->GetMatchPhase();

	if (Phase == EPGMultiplayerMatchPhase::Warmup)
	{
		return FString::Printf(TEXT("WARMUP | %.0fs"), PGGameState->GetMatchTimeRemaining());
	}

	if (Phase == EPGMultiplayerMatchPhase::InProgress)
	{
		return FString::Printf(TEXT("MATCH LIVE | %.0fs"), PGGameState->GetMatchTimeRemaining());
	}

	return TEXT("POST MATCH");
}
