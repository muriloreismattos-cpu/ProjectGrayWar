#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TimerManager.h"

#include "PGMultiplayerTypes.h"

#include "PGMultiplayerGameMode.generated.h"

class APGMultiplayerGameState;
class APGMultiplayerPlayerState;

UCLASS()
class PROJECTGRAYWAR_API APGMultiplayerGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:

	APGMultiplayerGameMode();

	virtual void BeginPlay() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	virtual void StartWarmup();

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	virtual void StartMatchRound();

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	virtual void EndMatchRound();
	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	virtual void StartNextRoundFromPostMatch();

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	virtual void NotifyPlayerKilled(AController* KillerController, AController* VictimController);

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer|Debug")
	virtual void DebugAwardTeamKill(EPGTeam AwardingTeam, AController* VictimController);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	int32 GetTeamPlayerCount(EPGTeam Team) const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	int32 GetTeamScoreLimit() const;
	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void MoveAllPlayersToTeamSpawns();

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void MoveControllerToTeamSpawn(AController* Controller) const;

protected:

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	float WarmupTimeSeconds;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	float MatchTimeSeconds;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	float MatchTimerTickInterval;
	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	float PostMatchTimeSeconds;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	int32 TeamScoreLimit;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	int32 KillScoreReward;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	int32 AssistScoreReward;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	int32 TeamKillScorePenalty;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	bool bAutoAssignTeams;
	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	bool bRebalanceTeamsAtRoundStart;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	bool bFriendlyFireCountsAsPenalty;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	bool bUseTeamSpawnPoints;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	bool bAutoStartMatchAfterWarmup;
	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	bool bAutoRestartAfterPostMatch;

	FTimerHandle WarmupTimerHandle;
	FTimerHandle MatchTimerHandle;
	FTimerHandle PostMatchTimerHandle;

	void AssignTeamToPlayer(APlayerController* PlayerController);
	EPGTeam ChooseBalancedTeam() const;
	void RebalanceTeamsForRound();

	AActor* FindBestTeamSpawn(AController* Player) const;
	AController* FindFirstControllerForTeam(EPGTeam Team, AController* ExcludedController = nullptr) const;

	void TickWarmupTimer();
	void TickMatchTimer();
	void TickPostMatchTimer();
	void ResetAllPlayerMatchStats();
	void ResetAllPlayerPawnsForRound();
	void CheckScoreLimit();
	void HandleScoreLimitReached(EPGTeam WinningTeam);
	EPGTeam GetWinningTeam() const;

	APGMultiplayerGameState* GetPGGameState() const;
	APGMultiplayerPlayerState* GetPGPlayerStateFromController(AController* Controller) const;
};
