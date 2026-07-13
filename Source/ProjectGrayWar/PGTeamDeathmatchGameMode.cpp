#include "PGTeamDeathmatchGameMode.h"

APGTeamDeathmatchGameMode::APGTeamDeathmatchGameMode()
{
	WarmupTimeSeconds = 8.0f;
	MatchTimeSeconds = 600.0f;
	MatchTimerTickInterval = 1.0f;

	TeamScoreLimit = 75;
	KillScoreReward = 100;
	AssistScoreReward = 50;
	TeamKillScorePenalty = -100;

	bAutoAssignTeams = true;
	bFriendlyFireCountsAsPenalty = true;
	bUseTeamSpawnPoints = true;
	bAutoStartMatchAfterWarmup = true;
}

void APGTeamDeathmatchGameMode::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogTemp, Warning, TEXT("Team Deathmatch game mode online"));
}

void APGTeamDeathmatchGameMode::StartMatchRound()
{
	Super::StartMatchRound();

	UE_LOG(LogTemp, Warning, TEXT("Team Deathmatch round live | ScoreLimit: %d"), TeamScoreLimit);
}

void APGTeamDeathmatchGameMode::EndMatchRound()
{
	Super::EndMatchRound();

	UE_LOG(LogTemp, Warning, TEXT("Team Deathmatch round ended"));
}

void APGTeamDeathmatchGameMode::NotifyPlayerKilled(AController* KillerController, AController* VictimController)
{
	Super::NotifyPlayerKilled(KillerController, VictimController);
}
