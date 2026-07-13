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
	PostMatchTimeSeconds = 8.0f;

	TeamScoreLimit = 0;
	KillScoreReward = 100;
	AssistScoreReward = 50;
	TeamKillScorePenalty = -100;

	bAutoAssignTeams = true;
	bRebalanceTeamsAtRoundStart = true;
	bFriendlyFireCountsAsPenalty = true;
	bUseTeamSpawnPoints = true;
	bAutoStartMatchAfterWarmup = true;
	bAutoRestartAfterPostMatch = true;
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
	GetWorldTimerManager().ClearTimer(PostMatchTimerHandle);

	if (APGMultiplayerGameState* PGGameState = GetPGGameState())
	{
		const bool bShouldAdvanceRound =
			PGGameState->GetRoundNumber() <= 0 ||
			PGGameState->GetMatchPhase() == EPGMultiplayerMatchPhase::PostMatch;

		PGGameState->SetMatchPhase(EPGMultiplayerMatchPhase::Warmup);

		// PG round number advance
		if (bShouldAdvanceRound)
		{
			PGGameState->SetRoundNumber(PGGameState->GetRoundNumber() + 1);
			PGGameState->SetLastWinningTeam(EPGTeam::Neutral);
		}
		PGGameState->SetMatchTimeRemaining(WarmupTimeSeconds);
		PGGameState->ResetTeamScores();
	}

		if (bRebalanceTeamsAtRoundStart)
	{
		// PG rebalance teams at round start
		RebalanceTeamsForRound();
	// PG playable polish warmup team spawn sync
	MoveAllPlayersToTeamSpawns();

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
			// PG warmup countdown replication
			GetWorldTimerManager().SetTimer(
				WarmupTimerHandle,
				this,
				&APGMultiplayerGameMode::TickWarmupTimer,
				MatchTimerTickInterval,
				true
			);
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("Multiplayer warmup started"));
}

void APGMultiplayerGameMode::StartMatchRound()
{
	GetWorldTimerManager().ClearTimer(WarmupTimerHandle);
	GetWorldTimerManager().ClearTimer(MatchTimerHandle);
	GetWorldTimerManager().ClearTimer(PostMatchTimerHandle);

	if (APGMultiplayerGameState* PGGameState = GetPGGameState())
	{
		PGGameState->SetMatchPhase(EPGMultiplayerMatchPhase::InProgress);
		PGGameState->SetMatchTimeRemaining(MatchTimeSeconds);
		PGGameState->ResetTeamScores();
	}

	ResetAllPlayerMatchStats();

	// PG round start player pawn reset
	ResetAllPlayerPawnsForRound();
	// PG playable polish match live team spawn sync
	MoveAllPlayersToTeamSpawns();

	// PG round start team spawn reset
	MoveAllPlayersToTeamSpawns();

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
	GetWorldTimerManager().ClearTimer(PostMatchTimerHandle);

	const EPGTeam WinningTeam = GetWinningTeam();

	if (APGMultiplayerGameState* PGGameState = GetPGGameState())
	{
		PGGameState->SetMatchPhase(EPGMultiplayerMatchPhase::PostMatch);
		PGGameState->SetMatchTimeRemaining(PostMatchTimeSeconds);
		// PG replicated last winning team
		PGGameState->SetLastWinningTeam(WinningTeam);
	}

	// PG postmatch auto restart loop
	if (bAutoRestartAfterPostMatch && PostMatchTimeSeconds > 0.0f)
	{
		GetWorldTimerManager().SetTimer(
			PostMatchTimerHandle,
			this,
			&APGMultiplayerGameMode::TickPostMatchTimer,
			MatchTimerTickInterval,
			true
		);
	}
	else if (bAutoRestartAfterPostMatch)
	{
		StartNextRoundFromPostMatch();
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Multiplayer match round ended | Winner: %d | RestartIn: %.1f"),
		static_cast<int32>(WinningTeam),
		PostMatchTimeSeconds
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

void APGMultiplayerGameMode::RebalanceTeamsForRound()
{
	if (!GetWorld() || !bAutoAssignTeams)
	{
		return;
	}

	TArray<APGMultiplayerPlayerState*> ActivePlayerStates;

	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		APlayerController* PlayerController = Iterator->Get();

		if (!PlayerController)
		{
			continue;
		}

		APGMultiplayerPlayerState* PGPlayerState = GetPGPlayerStateFromController(PlayerController);

		if (!PGPlayerState)
		{
			continue;
		}

		if (PGPlayerState->GetPlayerTeam() == EPGTeam::Spectator)
		{
			continue;
		}

		ActivePlayerStates.Add(PGPlayerState);
	}

	if (ActivePlayerStates.Num() <= 0)
	{
		return;
	}

	int32 TeamOneCount = 0;
	int32 TeamTwoCount = 0;

	for (int32 Index = 0; Index < ActivePlayerStates.Num(); ++Index)
	{
		APGMultiplayerPlayerState* PGPlayerState = ActivePlayerStates[Index];

		if (!PGPlayerState)
		{
			continue;
		}

		const EPGTeam TargetTeam = TeamOneCount <= TeamTwoCount
			? EPGTeam::TeamOne
			: EPGTeam::TeamTwo;

		PGPlayerState->SetPlayerTeam(TargetTeam);

		if (TargetTeam == EPGTeam::TeamOne)
		{
			TeamOneCount++;
		}
		else
		{
			TeamTwoCount++;
		}
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("TDM teams rebalanced | TeamOne: %d | TeamTwo: %d"),
		TeamOneCount,
		TeamTwoCount
	);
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

	// PG advanced team spawn selection
	if (DesiredTeam == EPGTeam::Neutral && bAutoAssignTeams)
	{
		DesiredTeam = ChooseBalancedTeam();
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGTeamSpawnPoint::StaticClass(), FoundActors);

	TArray<APGTeamSpawnPoint*> TeamCandidates;
	TArray<APGTeamSpawnPoint*> NeutralCandidates;
	TArray<APGTeamSpawnPoint*> AnyCandidates;

	for (AActor* Actor : FoundActors)
	{
		APGTeamSpawnPoint* SpawnPoint = Cast<APGTeamSpawnPoint>(Actor);

		if (!SpawnPoint)
		{
			continue;
		}

		AnyCandidates.Add(SpawnPoint);

		if (SpawnPoint->GetSpawnTeam() == DesiredTeam)
		{
			TeamCandidates.Add(SpawnPoint);
		}
		else if (SpawnPoint->GetSpawnTeam() == EPGTeam::Neutral)
		{
			NeutralCandidates.Add(SpawnPoint);
		}
	}

	const TArray<APGTeamSpawnPoint*>* CandidateList = &TeamCandidates;

	if (CandidateList->Num() <= 0 && NeutralCandidates.Num() > 0)
	{
		CandidateList = &NeutralCandidates;
	}

	if (CandidateList->Num() <= 0)
	{
		CandidateList = &AnyCandidates;
	}

	if (CandidateList->Num() <= 0)
	{
		return nullptr;
	}

	APGTeamSpawnPoint* BestSpawn = nullptr;
	float BestScore = -99999999.0f;

	for (APGTeamSpawnPoint* SpawnPoint : *CandidateList)
	{
		if (!SpawnPoint)
		{
			continue;
		}

		const FVector SpawnLocation = SpawnPoint->GetActorLocation();

		float MinEnemyDistance = 999999.0f;
		float MinFriendlyDistance = 999999.0f;
		float MinAnyPawnDistance = 999999.0f;
		int32 EnemyCount = 0;
		int32 FriendlyCount = 0;

		for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
		{
			APlayerController* OtherController = Iterator->Get();

			if (!OtherController || OtherController == Player)
			{
				continue;
			}

			APawn* OtherPawn = OtherController->GetPawn();

			if (!OtherPawn)
			{
				continue;
			}

			const float Distance = FVector::Dist(SpawnLocation, OtherPawn->GetActorLocation());
			MinAnyPawnDistance = FMath::Min(MinAnyPawnDistance, Distance);

			const APGMultiplayerPlayerState* OtherPlayerState = GetPGPlayerStateFromController(OtherController);
			const EPGTeam OtherTeam = OtherPlayerState
				? OtherPlayerState->GetPlayerTeam()
				: EPGTeam::Neutral;

			if (OtherTeam == DesiredTeam && DesiredTeam != EPGTeam::Neutral)
			{
				FriendlyCount++;
				MinFriendlyDistance = FMath::Min(MinFriendlyDistance, Distance);
			}
			else if (OtherTeam != DesiredTeam && OtherTeam != EPGTeam::Neutral)
			{
				EnemyCount++;
				MinEnemyDistance = FMath::Min(MinEnemyDistance, Distance);
			}
		}

		float SpawnScore = FMath::FRandRange(0.0f, 90.0f);

		if (EnemyCount > 0)
		{
			// Prefer spawns far from enemies.
			SpawnScore += FMath::Clamp(MinEnemyDistance, 0.0f, 3200.0f);
		}
		else
		{
			SpawnScore += 1800.0f;
		}

		if (FriendlyCount > 0)
		{
			// Small penalty for spawning directly on top of teammates.
			SpawnScore -= FMath::Max(0.0f, 550.0f - MinFriendlyDistance) * 1.25f;
		}

		// Strong penalty if any pawn is basically occupying this spawn.
		if (MinAnyPawnDistance < 220.0f)
		{
			SpawnScore -= 2800.0f;
		}

		if (SpawnScore > BestScore)
		{
			BestScore = SpawnScore;
			BestSpawn = SpawnPoint;
		}
	}

	if (BestSpawn)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Advanced team spawn selected | Team: %d | Spawn: %s | Score: %.1f"),
			static_cast<int32>(DesiredTeam),
			*BestSpawn->GetName(),
			BestScore
		);
	}

	return BestSpawn ? BestSpawn : (*CandidateList)[0];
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


void APGMultiplayerGameMode::StartNextRoundFromPostMatch()
{
	GetWorldTimerManager().ClearTimer(PostMatchTimerHandle);

	UE_LOG(LogTemp, Warning, TEXT("Starting next multiplayer round from postmatch"));

	StartWarmup();
}

void APGMultiplayerGameMode::TickPostMatchTimer()
{
	APGMultiplayerGameState* PGGameState = GetPGGameState();

	if (!PGGameState || PGGameState->GetMatchPhase() != EPGMultiplayerMatchPhase::PostMatch)
	{
		return;
	}

	const float NewTimeRemaining = PGGameState->GetMatchTimeRemaining() - MatchTimerTickInterval;
	PGGameState->SetMatchTimeRemaining(FMath::Max(0.0f, NewTimeRemaining));

	if (NewTimeRemaining <= 0.0f)
	{
		StartNextRoundFromPostMatch();
	}
}
void APGMultiplayerGameMode::TickWarmupTimer()
{
	APGMultiplayerGameState* PGGameState = GetPGGameState();

	if (!PGGameState || PGGameState->GetMatchPhase() != EPGMultiplayerMatchPhase::Warmup)
	{
		return;
	}

	const float NewTimeRemaining = PGGameState->GetMatchTimeRemaining() - MatchTimerTickInterval;
	PGGameState->SetMatchTimeRemaining(FMath::Max(0.0f, NewTimeRemaining));

	if (NewTimeRemaining <= 0.0f)
	{
		GetWorldTimerManager().ClearTimer(WarmupTimerHandle);
		StartMatchRound();
	}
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

void APGMultiplayerGameMode::ResetAllPlayerPawnsForRound()
{
	if (!GetWorld())
	{
		return;
	}

	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		APlayerController* PlayerController = Iterator->Get();

		if (!PlayerController)
		{
			continue;
		}

		APGCharacter* PGCharacter = Cast<APGCharacter>(PlayerController->GetPawn());

		if (!PGCharacter)
		{
			continue;
		}

		PGCharacter->ForceMultiplayerRoundReset();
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
