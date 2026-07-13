#include "PGMultiplayerGameMode.h"

#include "PGCharacter.h"
#include "PGMultiplayerGameState.h"
#include "PGMultiplayerPlayerState.h"
#include "PGPlayerController.h"
#include "PGTeamSpawnPoint.h"

#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

APGMultiplayerGameMode::APGMultiplayerGameMode()
{
	DefaultPawnClass = APGCharacter::StaticClass();
	PlayerControllerClass = APGPlayerController::StaticClass();
	PlayerStateClass = APGMultiplayerPlayerState::StaticClass();
	GameStateClass = APGMultiplayerGameState::StaticClass();

	WarmupTimeSeconds = 10.0f;
	MatchTimeSeconds = 600.0f;
	MatchTimerTickInterval = 1.0f;

	TeamScoreLimit = 0;
	KillScoreReward = 100;
	AssistScoreReward = 50;
	TeamKillScorePenalty = -100;

	bAutoAssignTeams = true;
	bFriendlyFireCountsAsPenalty = true;
	bUseTeamSpawnPoints = true;
	bAutoStartMatchAfterWarmup = true;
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
		// Fix initial PIE spawn: team is assigned after Super::PostLogin,
		// so the first spawn can happen before team spawns are usable.
		MoveControllerToTeamSpawn(NewPlayer);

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
	GetWorldTimerManager().ClearTimer(WarmupTimerHandle);
	GetWorldTimerManager().ClearTimer(MatchTimerHandle);

	if (APGMultiplayerGameState* PGGameState = GetPGGameState())
	{
		PGGameState->SetMatchPhase(EPGMultiplayerMatchPhase::Warmup);
		PGGameState->SetMatchTimeRemaining(WarmupTimeSeconds);
		PGGameState->ResetTeamScores();
	}

	ResetAllPlayerMatchStats();

	if (bAutoStartMatchAfterWarmup)
	{
		if (WarmupTimeSeconds <= 0.0f)
		{
			StartMatchRound();
		}
		else
		{
			GetWorldTimerManager().SetTimer(
				WarmupTimerHandle,
				this,
				&APGMultiplayerGameMode::StartMatchRound,
				WarmupTimeSeconds,
				false
			);
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("Multiplayer warmup started"));
}

void APGMultiplayerGameMode::StartMatchRound()
{
	GetWorldTimerManager().ClearTimer(WarmupTimerHandle);
	GetWorldTimerManager().ClearTimer(MatchTimerHandle);

	if (APGMultiplayerGameState* PGGameState = GetPGGameState())
	{
		PGGameState->SetMatchPhase(EPGMultiplayerMatchPhase::InProgress);
		PGGameState->SetMatchTimeRemaining(MatchTimeSeconds);
		PGGameState->ResetTeamScores();
	}

	ResetAllPlayerMatchStats();

	if (MatchTimeSeconds > 0.0f)
	{
		GetWorldTimerManager().SetTimer(
			MatchTimerHandle,
			this,
			&APGMultiplayerGameMode::TickMatchTimer,
			MatchTimerTickInterval,
			true
		);
	}

	UE_LOG(LogTemp, Warning, TEXT("Multiplayer match round started"));
}

void APGMultiplayerGameMode::EndMatchRound()
{
	GetWorldTimerManager().ClearTimer(WarmupTimerHandle);
	GetWorldTimerManager().ClearTimer(MatchTimerHandle);

	if (APGMultiplayerGameState* PGGameState = GetPGGameState())
	{
		PGGameState->SetMatchPhase(EPGMultiplayerMatchPhase::PostMatch);
		PGGameState->SetMatchTimeRemaining(0.0f);
	}

	const EPGTeam WinningTeam = GetWinningTeam();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Multiplayer match round ended | Winner: %d"),
		static_cast<int32>(WinningTeam)
	);
}

void APGMultiplayerGameMode::NotifyPlayerKilled(AController* KillerController, AController* VictimController)
{
	APGMultiplayerGameState* PGGameState = GetPGGameState();

	if (PGGameState && PGGameState->GetMatchPhase() != EPGMultiplayerMatchPhase::InProgress)
	{
		return;
	}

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

	if (PGGameState)
	{
		PGGameState->AddTeamScore(KillerState->GetPlayerTeam(), 1);
	}

	CheckScoreLimit();
}

void APGMultiplayerGameMode::DebugAwardTeamKill(EPGTeam AwardingTeam, AController* VictimController)
{
	APGMultiplayerGameState* PGGameState = GetPGGameState();

	if (!PGGameState || PGGameState->GetMatchPhase() != EPGMultiplayerMatchPhase::InProgress)
	{
		return;
	}

	if (AwardingTeam != EPGTeam::TeamOne && AwardingTeam != EPGTeam::TeamTwo)
	{
		return;
	}

	APGMultiplayerPlayerState* VictimState = GetPGPlayerStateFromController(VictimController);

	if (VictimState)
	{
		VictimState->AddDeath(1);
	}

	AController* KillerController = FindFirstControllerForTeam(AwardingTeam, VictimController);
	APGMultiplayerPlayerState* KillerState = GetPGPlayerStateFromController(KillerController);

	if (KillerState)
	{
		KillerState->AddKill(1);
		KillerState->AddMatchScore(KillScoreReward);
	}

	PGGameState->AddTeamScore(AwardingTeam, 1);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Debug TDM kill awarded | Team: %d | KillerFound: %s"),
		static_cast<int32>(AwardingTeam),
		KillerState ? TEXT("true") : TEXT("false")
	);

	CheckScoreLimit();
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

int32 APGMultiplayerGameMode::GetTeamScoreLimit() const
{
	return TeamScoreLimit;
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

void APGMultiplayerGameMode::MoveAllPlayersToTeamSpawns()
{
	if (!GetWorld())
	{
		return;
	}

	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		APlayerController* PlayerController = Iterator->Get();

		if (PlayerController)
		{
			MoveControllerToTeamSpawn(PlayerController);
		}
	}
}

void APGMultiplayerGameMode::MoveControllerToTeamSpawn(AController* Controller) const
{
	if (!Controller)
	{
		return;
	}

	APawn* Pawn = Controller->GetPawn();

	if (!Pawn)
	{
		return;
	}

	AActor* TeamSpawn = FindBestTeamSpawn(Controller);

	if (!TeamSpawn)
	{
		return;
	}

	FVector SpawnLocation = TeamSpawn->GetActorLocation();
	SpawnLocation.Z += 92.0f;

	Pawn->SetActorLocation(SpawnLocation, false, nullptr, ETeleportType::TeleportPhysics);
	Pawn->SetActorRotation(TeamSpawn->GetActorRotation());

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Player moved to team spawn | Controller: %s | Spawn: %s"),
		*Controller->GetName(),
		*TeamSpawn->GetName()
	);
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

	// PG fallback spawn team before PostLogin
	if (DesiredTeam == EPGTeam::Neutral && bAutoAssignTeams)
	{
		DesiredTeam = ChooseBalancedTeam();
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

AController* APGMultiplayerGameMode::FindFirstControllerForTeam(EPGTeam Team, AController* ExcludedController) const
{
	if (!GetWorld())
	{
		return nullptr;
	}

	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		APlayerController* PlayerController = Iterator->Get();

		if (!PlayerController || PlayerController == ExcludedController)
		{
			continue;
		}

		const APGMultiplayerPlayerState* PGPlayerState = GetPGPlayerStateFromController(PlayerController);

		if (PGPlayerState && PGPlayerState->GetPlayerTeam() == Team)
		{
			return PlayerController;
		}
	}

	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		APlayerController* PlayerController = Iterator->Get();

		if (!PlayerController)
		{
			continue;
		}

		const APGMultiplayerPlayerState* PGPlayerState = GetPGPlayerStateFromController(PlayerController);

		if (PGPlayerState && PGPlayerState->GetPlayerTeam() == Team)
		{
			return PlayerController;
		}
	}

	return nullptr;
}


void APGMultiplayerGameMode::TickMatchTimer()
{
	APGMultiplayerGameState* PGGameState = GetPGGameState();

	if (!PGGameState || PGGameState->GetMatchPhase() != EPGMultiplayerMatchPhase::InProgress)
	{
		return;
	}

	const float NewTimeRemaining = PGGameState->GetMatchTimeRemaining() - MatchTimerTickInterval;
	PGGameState->SetMatchTimeRemaining(NewTimeRemaining);

	if (NewTimeRemaining <= 0.0f)
	{
		EndMatchRound();
	}
}

void APGMultiplayerGameMode::ResetAllPlayerMatchStats()
{
	if (!GameState)
	{
		return;
	}

	for (APlayerState* BasePlayerState : GameState->PlayerArray)
	{
		if (APGMultiplayerPlayerState* PGPlayerState = Cast<APGMultiplayerPlayerState>(BasePlayerState))
		{
			PGPlayerState->ResetMatchStats();
		}
	}
}

void APGMultiplayerGameMode::CheckScoreLimit()
{
	if (TeamScoreLimit <= 0)
	{
		return;
	}

	APGMultiplayerGameState* PGGameState = GetPGGameState();

	if (!PGGameState)
	{
		return;
	}

	if (PGGameState->GetTeamScore(EPGTeam::TeamOne) >= TeamScoreLimit)
	{
		HandleScoreLimitReached(EPGTeam::TeamOne);
	}
	else if (PGGameState->GetTeamScore(EPGTeam::TeamTwo) >= TeamScoreLimit)
	{
		HandleScoreLimitReached(EPGTeam::TeamTwo);
	}
}

void APGMultiplayerGameMode::HandleScoreLimitReached(EPGTeam WinningTeam)
{
	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Score limit reached | WinningTeam: %d"),
		static_cast<int32>(WinningTeam)
	);

	EndMatchRound();
}

EPGTeam APGMultiplayerGameMode::GetWinningTeam() const
{
	const APGMultiplayerGameState* PGGameState = GetWorld() ? GetWorld()->GetGameState<APGMultiplayerGameState>() : nullptr;

	if (!PGGameState)
	{
		return EPGTeam::Neutral;
	}

	const int32 TeamOneScore = PGGameState->GetTeamScore(EPGTeam::TeamOne);
	const int32 TeamTwoScore = PGGameState->GetTeamScore(EPGTeam::TeamTwo);

	if (TeamOneScore > TeamTwoScore)
	{
		return EPGTeam::TeamOne;
	}

	if (TeamTwoScore > TeamOneScore)
	{
		return EPGTeam::TeamTwo;
	}

	return EPGTeam::Neutral;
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
