#include "PGTDMModeInfoController.h"

#include "PGMultiplayerGameMode.h"
#include "PGMultiplayerGameState.h"
#include "PGMultiplayerTypes.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"

APGTDMModeInfoController::APGTDMModeInfoController()
{
	PrimaryActorTick.bCanEverTick = true;

	bShowInfo = true;
	RefreshInterval = 0.25f;
	NextRefreshTime = 0.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	InfoLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("InfoLight"));
	InfoLight->SetupAttachment(SceneRoot);
	InfoLight->SetRelativeLocation(FVector(0.0f, 0.0f, 110.0f));
	InfoLight->SetLightColor(FLinearColor(0.0f, 0.65f, 1.0f, 1.0f));
	InfoLight->SetIntensity(1800.0f);
	InfoLight->SetAttenuationRadius(520.0f);

	InfoText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("InfoText"));
	InfoText->SetupAttachment(SceneRoot);
	InfoText->SetRelativeLocation(FVector(0.0f, 0.0f, 215.0f));
	InfoText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	InfoText->SetHorizontalAlignment(EHTA_Center);
	InfoText->SetVerticalAlignment(EVRTA_TextCenter);
	InfoText->SetWorldSize(23.0f);
}

void APGTDMModeInfoController::BeginPlay()
{
	Super::BeginPlay();

	UpdateInfoText();

	UE_LOG(LogTemp, Warning, TEXT("TDM mode info controller online"));
}

void APGTDMModeInfoController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now >= NextRefreshTime)
	{
		UpdateInfoText();
		NextRefreshTime = Now + RefreshInterval;
	}
}

void APGTDMModeInfoController::UpdateInfoText()
{
	if (!InfoText)
	{
		return;
	}

	InfoText->SetVisibility(bShowInfo, true);

	const APGMultiplayerGameState* PGGameState = GetWorld() ? GetWorld()->GetGameState<APGMultiplayerGameState>() : nullptr;
	const APGMultiplayerGameMode* PGGameMode = GetWorld() ? GetWorld()->GetAuthGameMode<APGMultiplayerGameMode>() : nullptr;

	const int32 ScoreLimit = PGGameMode ? PGGameMode->GetTeamScoreLimit() : 0;
	const int32 TeamOneScore = PGGameState ? PGGameState->GetTeamScore(EPGTeam::TeamOne) : 0;
	const int32 TeamTwoScore = PGGameState ? PGGameState->GetTeamScore(EPGTeam::TeamTwo) : 0;

	const FString Label = FString::Printf(
		TEXT("TEAM DEATHMATCH TEST\n%s\nTEAM ONE %d  |  TEAM TWO %d\nSCORE LIMIT: %d\n%s"),
		*BuildPhaseLine(),
		TeamOneScore,
		TeamTwoScore,
		ScoreLimit,
		*BuildWinnerLine()
	);

	InfoText->SetText(FText::FromString(Label));
}

FString APGTDMModeInfoController::BuildPhaseLine() const
{
	const APGMultiplayerGameState* PGGameState = GetWorld() ? GetWorld()->GetGameState<APGMultiplayerGameState>() : nullptr;

	if (!PGGameState)
	{
		return TEXT("Set World Settings GameMode = PGTeamDeathmatchGameMode");
	}

	const EPGMultiplayerMatchPhase Phase = PGGameState->GetMatchPhase();

	if (Phase == EPGMultiplayerMatchPhase::Warmup)
	{
		return FString::Printf(TEXT("WARMUP %.0fs"), PGGameState->GetMatchTimeRemaining());
	}

	if (Phase == EPGMultiplayerMatchPhase::InProgress)
	{
		return FString::Printf(TEXT("MATCH LIVE %.0fs"), PGGameState->GetMatchTimeRemaining());
	}

	return TEXT("POST MATCH");
}

FString APGTDMModeInfoController::BuildWinnerLine() const
{
	const APGMultiplayerGameState* PGGameState = GetWorld() ? GetWorld()->GetGameState<APGMultiplayerGameState>() : nullptr;

	if (!PGGameState || PGGameState->GetMatchPhase() != EPGMultiplayerMatchPhase::PostMatch)
	{
		return TEXT("Objective: first team to score limit wins.");
	}

	const int32 TeamOneScore = PGGameState->GetTeamScore(EPGTeam::TeamOne);
	const int32 TeamTwoScore = PGGameState->GetTeamScore(EPGTeam::TeamTwo);

	if (TeamOneScore > TeamTwoScore)
	{
		return TEXT("WINNER: TEAM ONE");
	}

	if (TeamTwoScore > TeamOneScore)
	{
		return TEXT("WINNER: TEAM TWO");
	}

	return TEXT("DRAW");
}
