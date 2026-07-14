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
	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer|Loadout")
	void SetSelectedLoadout(EPGTDMLoadout NewLoadout);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Loadout")
	EPGTDMLoadout GetSelectedLoadout() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Loadout")
	FString GetLoadoutDisplayName() const;
	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Loadout")
	FString GetLoadoutRoleDescription() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Loadout")
	FString GetLoadoutStatSummary() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Loadout")
	FString GetLoadoutGameplaySummary() const;
	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|COD|CreateClass")
	void SetCreateClassLoadout(const FPGCODCreateClassLoadout& NewLoadout);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|COD|CreateClass")
	FPGCODCreateClassLoadout GetCreateClassLoadout() const;

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|COD|CreateClass")
	void ResetCreateClassLoadoutToDefault();

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|COD|CreateClass")
	FString GetCreateClassSummary() const;
	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|COD|CreateClass")
	void BuildDefaultCreateClassPresets();

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|COD|CreateClass")
	void SetActiveCreateClassIndex(int32 NewClassIndex);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|COD|CreateClass")
	int32 GetActiveCreateClassIndex() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|COD|CreateClass")
	FPGCODCreateClassLoadout GetActiveCreateClassLoadout() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|COD|CreateClass")
	TArray<FPGCODCreateClassLoadout> GetCreateClassPresets() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|COD|CreateClass")
	TArray<FString> GetCreateClassNameList() const;
	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|COD|CreateClass")
	FString GetCreateClassPrimaryWeaponName() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|COD|CreateClass")
	FString GetCreateClassSecondaryWeaponName() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|COD|CreateClass")
	FString GetCreateClassPerkSummary() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|COD|CreateClass")
	FString GetCreateClassEquipmentSummary() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|COD|CreateClass")
	FString GetActiveCreateClassHUDLine() const;
	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|COD|Killstreak")
	void BuildDefaultKillstreakPackage();

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|COD|Killstreak")
	void SetSelectedKillstreaks(const TArray<FPGCODKillstreakSlot>& NewKillstreaks);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|COD|Killstreak")
	TArray<FPGCODKillstreakSlot> GetSelectedKillstreaks() const;

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|COD|Killstreak")
	void ResetEarnedKillstreakRewards();

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|COD|Killstreak")
	void EvaluateCODKillstreakRewards(int32 CurrentStreak);

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|COD|Killstreak")
	void AwardKillstreakReward(EPGCODKillstreakReward Reward);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|COD|Killstreak")
	TArray<EPGCODKillstreakReward> GetEarnedKillstreakRewards() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|COD|Killstreak")
	FString GetKillstreakRewardDisplayName(EPGCODKillstreakReward Reward) const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|COD|Killstreak")
	FString GetKillstreakPackageSummary() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|COD|Killstreak")
	FString GetEarnedKillstreakSummary() const;
	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer|Combat")
	void SetCombatState(float NewHealth, float NewMaxHealth, bool bNewAlive);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Combat")
	float GetReplicatedHealth() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Combat")
	float GetReplicatedMaxHealth() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Combat")
	float GetReplicatedHealth01() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Combat")
	bool IsPlayerAlive() const;
	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer|Combat")
	void SetRespawnState(float NewRespawnTimeRemaining);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Combat")
	float GetReplicatedRespawnTimeRemaining() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	int32 GetKills() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	int32 GetDeaths() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	int32 GetAssists() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	int32 GetMatchScore() const;
	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Streak")
	int32 GetCurrentKillStreak() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Streak")
	int32 GetBestKillStreak() const;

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
	UPROPERTY(ReplicatedUsing = OnRep_CurrentKillStreak, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer|Streak")
	int32 CurrentKillStreak;

	UPROPERTY(ReplicatedUsing = OnRep_BestKillStreak, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer|Streak")
	int32 BestKillStreak;
	UPROPERTY(ReplicatedUsing = OnRep_SelectedLoadout, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer|Loadout")
	EPGTDMLoadout SelectedLoadout;
	UPROPERTY(ReplicatedUsing = OnRep_CreateClassLoadout, BlueprintReadOnly, Category = "ProjectGrayWar|COD|CreateClass")
	FPGCODCreateClassLoadout CreateClassLoadout;
	UPROPERTY(ReplicatedUsing = OnRep_CreateClassPresets, BlueprintReadOnly, Category = "ProjectGrayWar|COD|CreateClass")
	TArray<FPGCODCreateClassLoadout> CreateClassPresets;

	UPROPERTY(ReplicatedUsing = OnRep_ActiveCreateClassIndex, BlueprintReadOnly, Category = "ProjectGrayWar|COD|CreateClass")
	int32 ActiveCreateClassIndex;
	UPROPERTY(ReplicatedUsing = OnRep_SelectedKillstreaks, BlueprintReadOnly, Category = "ProjectGrayWar|COD|Killstreak")
	TArray<FPGCODKillstreakSlot> SelectedKillstreaks;

	UPROPERTY(ReplicatedUsing = OnRep_EarnedKillstreakRewards, BlueprintReadOnly, Category = "ProjectGrayWar|COD|Killstreak")
	TArray<EPGCODKillstreakReward> EarnedKillstreakRewards;

	UPROPERTY(ReplicatedUsing = OnRep_ReplicatedHealth, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer|Combat")
	float ReplicatedHealth;

	UPROPERTY(ReplicatedUsing = OnRep_ReplicatedMaxHealth, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer|Combat")
	float ReplicatedMaxHealth;

	UPROPERTY(ReplicatedUsing = OnRep_ReplicatedAlive, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer|Combat")
	bool bReplicatedAlive;
	UPROPERTY(ReplicatedUsing = OnRep_ReplicatedRespawnTimeRemaining, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer|Combat")
	float ReplicatedRespawnTimeRemaining;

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
	UFUNCTION()
	void OnRep_CurrentKillStreak();

	UFUNCTION()
	void OnRep_BestKillStreak();
	UFUNCTION()
	void OnRep_SelectedLoadout();
	UFUNCTION()
	void OnRep_CreateClassLoadout();
	UFUNCTION()
	void OnRep_CreateClassPresets();

	UFUNCTION()
	void OnRep_ActiveCreateClassIndex();
	UFUNCTION()
	void OnRep_SelectedKillstreaks();

	UFUNCTION()
	void OnRep_EarnedKillstreakRewards();
	UFUNCTION()
	void OnRep_ReplicatedHealth();

	UFUNCTION()
	void OnRep_ReplicatedMaxHealth();

	UFUNCTION()
	void OnRep_ReplicatedAlive();
	UFUNCTION()
	void OnRep_ReplicatedRespawnTimeRemaining();
};
