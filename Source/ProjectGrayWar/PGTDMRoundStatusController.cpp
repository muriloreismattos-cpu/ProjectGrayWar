#include "PGTDMRoundStatusController.h"

#include "PGMultiplayerGameState.h"
#include "PGMultiplayerTypes.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"

APGTDMRoundStatusController::APGTDMRoundStatusController()
{
	PrimaryActorTick.bCanEverTick = true;

	bShowRoundStatus = true;
	RefreshInterval = 0.15f;
	TimeSinceLastRefresh = 999.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	StatusText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StatusText"));
	StatusText->SetupAttachment(SceneRoot);
	StatusText->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
	StatusText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	StatusText->SetHorizontalAlignment(EHTA_Center);
	StatusText->SetVerticalAlignment(EVRTA_TextCenter);
	StatusText->SetWorldSize(42.0f);
	StatusText->SetTextRenderColor(FColor(235, 235, 235));
	StatusText->SetText(FText::FromString(TEXT("TDM ROUND STATUS")));

	StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
	StatusLight->SetupAttachment(SceneRoot);
	StatusLight->SetRelativeLocation(FVector(0.0f, 0.0f, 70.0f));
	StatusLight->Intensity = 2600.0f;
	StatusLight->AttenuationRadius = 650.0f;
	StatusLight->SetLightColor(FLinearColor(0.78f, 0.86f, 1.0f));
}

void APGTDMRoundStatusController::BeginPlay()
{
	Super::BeginPlay();
	RefreshStatus();
}

void APGTDMRoundStatusController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	TimeSinceLastRefresh += DeltaTime;

	if (TimeSinceLastRefresh >= RefreshInterval)
	{
		RefreshStatus();
		TimeSinceLastRefresh = 0.0f;
	}
}

void APGTDMRoundStatusController::RefreshStatus()
{
	if (!StatusText)
	{
		return;
	}

	StatusText->SetVisibility(bShowRoundStatus);
	StatusText->SetText(FText::FromString(BuildStatusText()));

	if (StatusLight)
	{
		StatusLight->SetVisibility(bShowRoundStatus);
	}
}

FString APGTDMRoundStatusController::BuildStatusText() const
{
	const APGMultiplayerGameState* PGGameState = GetWorld()
		? GetWorld()->GetGameState<APGMultiplayerGameState>()
		: nullptr;

	if (!PGGameState)
	{
		return TEXT("TDM ROUND STATUS\n\nGameState not found\nSet GameMode to PGTeamDeathmatchGameMode");
	}

	const int32 TeamOneScore = PGGameState->GetTeamScore(EPGTeam::TeamOne);
	const int32 TeamTwoScore = PGGameState->GetTeamScore(EPGTeam::TeamTwo);
	const int32 RoundNumber = PGGameState->GetRoundNumber();

	const FString LeaderText = TeamOneScore > TeamTwoScore
		? TEXT("TEAM ONE LEADS")
		: TeamTwoScore > TeamOneScore
			? TEXT("TEAM TWO LEADS")
			: TEXT("MATCH TIED");

	const FString WinnerLine = PGGameState->GetMatchPhase() == EPGMultiplayerMatchPhase::PostMatch
		? FString::Printf(TEXT("\n%s"), *GetWinnerText())
		: TEXT("");

	return FString::Printf(
		TEXT("TEAM DEATHMATCH\nROUND %d\n\n%s\nTIME %.0fs\n\nTEAM ONE  %d  x  %d  TEAM TWO\n%s%s"),
		RoundNumber,
		*GetPhaseText(),
		PGGameState->GetMatchTimeRemaining(),
		TeamOneScore,
		TeamTwoScore,
		*LeaderText,
		*WinnerLine
	);
}

FString APGTDMRoundStatusController::GetPhaseText() const
{
	const APGMultiplayerGameState* PGGameState = GetWorld()
		? GetWorld()->GetGameState<APGMultiplayerGameState>()
		: nullptr;

	if (!PGGameState)
	{
		return TEXT("NO GAMESTATE");
	}

	switch (PGGameState->GetMatchPhase())
	{
	case EPGMultiplayerMatchPhase::Warmup:
		return TEXT("WARMUP");
	case EPGMultiplayerMatchPhase::InProgress:
		return TEXT("MATCH LIVE");
	case EPGMultiplayerMatchPhase::PostMatch:
		return TEXT("POST MATCH");
	default:
		return TEXT("UNKNOWN PHASE");
	}
}

FString APGTDMRoundStatusController::GetWinnerText() const
{
	const APGMultiplayerGameState* PGGameState = GetWorld()
		? GetWorld()->GetGameState<APGMultiplayerGameState>()
		: nullptr;

	if (!PGGameState)
	{
		return TEXT("WINNER UNKNOWN");
	}

	switch (PGGameState->GetLastWinningTeam())
	{
	case EPGTeam::TeamOne:
		return TEXT("TEAM ONE WINS");
	case EPGTeam::TeamTwo:
		return TEXT("TEAM TWO WINS");
	default:
		return TEXT("ROUND DRAW");
	}
}
