#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "PGMultiplayerTypes.h"

#include "PGMultiplayerGameState.generated.h"

UCLASS()
class PROJECTGRAYWAR_API APGMultiplayerGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	APGMultiplayerGameState();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void SetMatchPhase(EPGMultiplayerMatchPhase NewMatchPhase);
	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	EPGMultiplayerMatchPhase GetMatchPhase() const;
	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void SetMatchTimeRemaining(float NewTimeRemaining);
	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	float GetMatchTimeRemaining() const;
	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void AddTeamScore(EPGTeam Team, int32 Amount);
	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	int32 GetTeamScore(EPGTeam Team) const;
	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void ResetTeamScores();
	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer|Score")
	void SetVictoryTargetScore(int32 NewVictoryTargetScore);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Score")
	int32 GetVictoryTargetScore() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Score")
	int32 GetScoreRemainingForTeam(EPGTeam Team) const;
	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer|Score")
	void SetCurrentLeadingTeam(EPGTeam NewLeadingTeam);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Score")
	EPGTeam GetCurrentLeadingTeam() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Score")
	int32 GetScoreLeadAmount() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Score")
	FString GetLeadingTeamDisplayName() const;
	void EvaluateScorePressureForTeam(EPGTeam Team);
	void ResetScorePressureBuckets();
	int32 GetScorePressureBucketForTeam(EPGTeam Team) const;
	void SetScorePressureBucketForTeam(EPGTeam Team, int32 NewBucket);
	FString GetTeamAnnouncementName(EPGTeam Team) const;
	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void SetRoundNumber(int32 NewRoundNumber);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	int32 GetRoundNumber() const;

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void SetLastWinningTeam(EPGTeam NewWinningTeam);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	EPGTeam GetLastWinningTeam() const;
	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	TArray<FPGScoreboardEntry> BuildScoreboardEntries() const;
	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer|KillFeed")
	void AddKillFeedMessage(const FString& Message);

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer|KillFeed")
	void ClearKillFeedMessages();

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|KillFeed")
	TArray<FString> GetKillFeedMessages() const;

protected:
	UPROPERTY(ReplicatedUsing = OnRep_MatchPhase, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer")
	EPGMultiplayerMatchPhase MatchPhase;
	UPROPERTY(ReplicatedUsing = OnRep_MatchTimeRemaining, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer")
	float MatchTimeRemaining;
	UPROPERTY(ReplicatedUsing = OnRep_TeamOneScore, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer")
	int32 TeamOneScore;
	UPROPERTY(ReplicatedUsing = OnRep_TeamTwoScore, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer")
	int32 TeamTwoScore;
	UPROPERTY(ReplicatedUsing = OnRep_VictoryTargetScore, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer|Score")
	int32 VictoryTargetScore;
	UPROPERTY(ReplicatedUsing = OnRep_CurrentLeadingTeam, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer|Score")
	EPGTeam CurrentLeadingTeam;
	UPROPERTY(ReplicatedUsing = OnRep_KillFeedMessages, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer|KillFeed")
	TArray<FString> KillFeedMessages;
	int32 TeamOneScorePressureBucket;
	int32 TeamTwoScorePressureBucket;
	UPROPERTY(ReplicatedUsing = OnRep_RoundNumber, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer")
	int32 RoundNumber;

	UPROPERTY(ReplicatedUsing = OnRep_LastWinningTeam, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer")
	EPGTeam LastWinningTeam;

	UFUNCTION() void OnRep_MatchPhase();
	UFUNCTION() void OnRep_MatchTimeRemaining();
	UFUNCTION() void OnRep_TeamOneScore();
	UFUNCTION() void OnRep_TeamTwoScore();
	UFUNCTION()
	void OnRep_VictoryTargetScore();
	UFUNCTION()
	void OnRep_CurrentLeadingTeam();
	UFUNCTION()
	void OnRep_KillFeedMessages();
	UFUNCTION() void OnRep_RoundNumber();
	UFUNCTION() void OnRep_LastWinningTeam();
};
