#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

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
	void StartWarmup();

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void StartMatchRound();

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void EndMatchRound();

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void NotifyPlayerKilled(AController* KillerController, AController* VictimController);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	int32 GetTeamPlayerCount(EPGTeam Team) const;

protected:

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	float WarmupTimeSeconds;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	float MatchTimeSeconds;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	int32 KillScoreReward;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	int32 AssistScoreReward;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	int32 TeamKillScorePenalty;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	bool bAutoAssignTeams;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	bool bFriendlyFireCountsAsPenalty;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	bool bUseTeamSpawnPoints;

	FTimerHandle MatchTimerHandle;

	void AssignTeamToPlayer(APlayerController* PlayerController);
	EPGTeam ChooseBalancedTeam() const;

	AActor* FindBestTeamSpawn(AController* Player) const;

	APGMultiplayerGameState* GetPGGameState() const;
	APGMultiplayerPlayerState* GetPGPlayerStateFromController(AController* Controller) const;
};
