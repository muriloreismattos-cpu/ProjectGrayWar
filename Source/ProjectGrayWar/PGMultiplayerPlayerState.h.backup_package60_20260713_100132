#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "PGMultiplayerTypes.h"

#include "PGMultiplayerPlayerState.generated.h"

UCLASS()
class PROJECTGRAYWAR_API APGMultiplayerPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	APGMultiplayerPlayerState();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void SetPlayerTeam(EPGTeam NewTeam);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	EPGTeam GetPlayerTeam() const;

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void AddKill(int32 Amount = 1);

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void AddDeath(int32 Amount = 1);

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void AddAssist(int32 Amount = 1);

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void AddMatchScore(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void ResetMatchStats();

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	int32 GetKills() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	int32 GetDeaths() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	int32 GetAssists() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	int32 GetMatchScore() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	float GetKillDeathRatio() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	FPGScoreboardEntry BuildScoreboardEntry() const;

protected:
	UPROPERTY(ReplicatedUsing = OnRep_PlayerTeam, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer")
	EPGTeam PlayerTeam;

	UPROPERTY(ReplicatedUsing = OnRep_Kills, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer")
	int32 Kills;

	UPROPERTY(ReplicatedUsing = OnRep_Deaths, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer")
	int32 Deaths;

	UPROPERTY(ReplicatedUsing = OnRep_Assists, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer")
	int32 Assists;

	UPROPERTY(ReplicatedUsing = OnRep_MatchScore, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer")
	int32 MatchScore;

	UFUNCTION()
	void OnRep_PlayerTeam();
	UFUNCTION()
	void OnRep_Kills();
	UFUNCTION()
	void OnRep_Deaths();
	UFUNCTION()
	void OnRep_Assists();
	UFUNCTION()
	void OnRep_MatchScore();
};
