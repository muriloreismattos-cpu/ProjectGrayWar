#include "PGMultiplayerGameMode.h"

#include "PGCharacter.h"
#include "PGMultiplayerGameState.h"
#include "PGMultiplayerPlayerState.h"
#include "PGPlayerController.h"
#include "PGTeamSpawnPoint.h"

#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

APGMultiplayerGameMode::APGMultiplayerGameMode()
{
	DefaultPawnClass = APGCharacter::StaticClass();
	PlayerControllerClass = APGPlayerController::StaticClass();
	PlayerStateClass = APGMultiplayerPlayerState::StaticClass();
	GameStateClass = APGMultiplayerGameState::StaticClass();

	WarmupTimeSeconds = 10.0f;
	MatchTimeSeconds = 600.0f;

	KillScoreReward = 100;
	AssistScoreReward = 50;
	TeamKillScorePenalty = -100;

	bAutoAssignTeams = true;
	bFriendlyFireCountsAsPenalty = true;
	bUseTeamSpawnPoints = true;
}

void APGMultiplayerGameMode::BeginPlay()
{
	Super::BeginPlay();

	StartWarmup();

	UE_LOG(LogTemp, Warning, TEXT("ProjectGrayWar multiplayer game mode online"));
}

void APGMultiplayerGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (bAutoAssignTeams)
	{
		AssignTeamToPlayer(NewPlayer);
	}

	if (APGMultiplayerPlayerState* PGPlayerState = GetPGPlayerStateFromController(NewPlayer))
	{
		PGPlayerState->ResetMatchStats();

		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Player joined multiplayer match | %s | Team: %d"),
			*PGPlayerState->GetPlayerName(),
			static_cast<int32>(PGPlayerState->GetPlayerTeam())
		);
	}
}

void APGMultiplayerGameMode::Logout(AController* Exiting)
{
	if (APGMultiplayerPlayerState* PGPlayerState = GetPGPlayerStateFromController(Exiting))
	{
		UE_LOG(LogTemp, Warning, TEXT("Player left multiplayer match | %s"), *PGPlayerState->GetPlayerName());
	}

	Super::Logout(Exiting);
}

AActor* APGMultiplayerGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	if (bUseTeamSpawnPoints)
	{
		if (AActor* TeamSpawn = FindBestTeamSpawn(Player))
		{
			return TeamSpawn;
		}
	}

	return Super::ChoosePlayerStart_Implementation(Player);
}

void APGMultiplayerGameMode::StartWarmup()
{
	if (APGMultiplayerGameState* PGGameState = GetPGGameState())
	{
		PGGameState->SetMatchPhase(EPGMultiplayerMatchPhase::Warmup);
		PGGameState->SetMatchTimeRemaining(WarmupTimeSeconds);
		PGGameState->ResetTeamScores();
	}

	UE_LOG(LogTemp, Warning, TEXT("Multiplayer warmup started"));
}

void APGMultiplayerGameMode::StartMatchRound()
{
	if (APGMultiplayerGameState* PGGameState = GetPGGameState())
	{
		PGGameState->SetMatchPhase(EPGMultiplayerMatchPhase::InProgress);
		PGGameState->SetMatchTimeRemaining(MatchTimeSeconds);
		PGGameState->ResetTeamScores();
	}

	UE_LOG(LogTemp, Warning, TEXT("Multiplayer match round started"));
}

void APGMultiplayerGameMode::EndMatchRound()
{
	if (APGMultiplayerGameState* PGGameState = GetPGGameState())
	{
		PGGameState->SetMatchPhase(EPGMultiplayerMatchPhase::PostMatch);
		PGGameState->SetMatchTimeRemaining(0.0f);
	}

	UE_LOG(LogTemp, Warning, TEXT("Multiplayer match round ended"));
}

void APGMultiplayerGameMode::NotifyPlayerKilled(AController* KillerController, AController* VictimController)
{
	APGMultiplayerPlayerState* KillerState = GetPGPlayerStateFromController(KillerController);
	APGMultiplayerPlayerState* VictimState = GetPGPlayerStateFromController(VictimController);

	if (VictimState)
	{
		VictimState->AddDeath(1);
	}

	if (!KillerState || KillerState == VictimState)
	{
		return;
	}

	const bool bSameTeam = KillerState->GetPlayerTeam() == VictimState->GetPlayerTeam()
		&& KillerState->GetPlayerTeam() != EPGTeam::Neutral;

	if (bSameTeam && bFriendlyFireCountsAsPenalty)
	{
		KillerState->AddMatchScore(TeamKillScorePenalty);
		return;
	}

	KillerState->AddKill(1);
	KillerState->AddMatchScore(KillScoreReward);

	if (APGMultiplayerGameState* PGGameState = GetPGGameState())
	{
		PGGameState->AddTeamScore(KillerState->GetPlayerTeam(), 1);
	}
}

int32 APGMultiplayerGameMode::GetTeamPlayerCount(EPGTeam Team) const
{
	int32 Count = 0;

	if (!GameState)
	{
		return Count;
	}

	for (APlayerState* BasePlayerState : GameState->PlayerArray)
	{
		if (const APGMultiplayerPlayerState* PGPlayerState = Cast<APGMultiplayerPlayerState>(BasePlayerState))
		{
			if (PGPlayerState->GetPlayerTeam() == Team)
			{
				Count++;
			}
		}
	}

	return Count;
}

void APGMultiplayerGameMode::AssignTeamToPlayer(APlayerController* PlayerController)
{
	if (APGMultiplayerPlayerState* PGPlayerState = GetPGPlayerStateFromController(PlayerController))
	{
		PGPlayerState->SetPlayerTeam(ChooseBalancedTeam());
	}
}

EPGTeam APGMultiplayerGameMode::ChooseBalancedTeam() const
{
	const int32 TeamOneCount = GetTeamPlayerCount(EPGTeam::TeamOne);
	const int32 TeamTwoCount = GetTeamPlayerCount(EPGTeam::TeamTwo);

	return TeamOneCount <= TeamTwoCount ? EPGTeam::TeamOne : EPGTeam::TeamTwo;
}

AActor* APGMultiplayerGameMode::FindBestTeamSpawn(AController* Player) const
{
	if (!GetWorld())
	{
		return nullptr;
	}

	EPGTeam DesiredTeam = EPGTeam::Neutral;

	if (const APGMultiplayerPlayerState* PGPlayerState = GetPGPlayerStateFromController(Player))
	{
		DesiredTeam = PGPlayerState->GetPlayerTeam();
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGTeamSpawnPoint::StaticClass(), FoundActors);

	APGTeamSpawnPoint* FirstNeutralSpawn = nullptr;
	APGTeamSpawnPoint* FirstAnySpawn = nullptr;

	for (AActor* Actor : FoundActors)
	{
		APGTeamSpawnPoint* SpawnPoint = Cast<APGTeamSpawnPoint>(Actor);

		if (!SpawnPoint)
		{
			continue;
		}

		if (!FirstAnySpawn)
		{
			FirstAnySpawn = SpawnPoint;
		}

		if (SpawnPoint->GetSpawnTeam() == EPGTeam::Neutral && !FirstNeutralSpawn)
		{
			FirstNeutralSpawn = SpawnPoint;
		}

		if (SpawnPoint->GetSpawnTeam() == DesiredTeam)
		{
			return SpawnPoint;
		}
	}

	if (FirstNeutralSpawn)
	{
		return FirstNeutralSpawn;
	}

	return FirstAnySpawn;
}

APGMultiplayerGameState* APGMultiplayerGameMode::GetPGGameState() const
{
	return GetGameState<APGMultiplayerGameState>();
}

APGMultiplayerPlayerState* APGMultiplayerGameMode::GetPGPlayerStateFromController(AController* Controller) const
{
	if (!Controller)
	{
		return nullptr;
	}

	return Controller->GetPlayerState<APGMultiplayerPlayerState>();
}
