#include "PGMultiplayerPlayerState.h"
#include "Net/UnrealNetwork.h"

APGMultiplayerPlayerState::APGMultiplayerPlayerState()
{
	PlayerTeam = EPGTeam::Neutral;
	Kills = 0;
	Deaths = 0;
	Assists = 0;
	MatchScore = 0;
	ReplicatedHealth = 100.0f;
	ReplicatedMaxHealth = 100.0f;
	bReplicatedAlive = true;
	ReplicatedRespawnTimeRemaining = 0.0f;
	SetReplicates(true);
}

void APGMultiplayerPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APGMultiplayerPlayerState, PlayerTeam);
	DOREPLIFETIME(APGMultiplayerPlayerState, Kills);
	DOREPLIFETIME(APGMultiplayerPlayerState, Deaths);
	DOREPLIFETIME(APGMultiplayerPlayerState, Assists);
	DOREPLIFETIME(APGMultiplayerPlayerState, MatchScore);
	DOREPLIFETIME(APGMultiplayerPlayerState, ReplicatedHealth);
	DOREPLIFETIME(APGMultiplayerPlayerState, ReplicatedMaxHealth);
	DOREPLIFETIME(APGMultiplayerPlayerState, bReplicatedAlive);
	DOREPLIFETIME(APGMultiplayerPlayerState, ReplicatedRespawnTimeRemaining);
}

void APGMultiplayerPlayerState::SetPlayerTeam(EPGTeam NewTeam){ PlayerTeam = NewTeam; }
EPGTeam APGMultiplayerPlayerState::GetPlayerTeam() const{ return PlayerTeam; }
void APGMultiplayerPlayerState::AddKill(int32 Amount){ Kills += FMath::Max(0, Amount); }
void APGMultiplayerPlayerState::AddDeath(int32 Amount){ Deaths += FMath::Max(0, Amount); }
void APGMultiplayerPlayerState::AddAssist(int32 Amount){ Assists += FMath::Max(0, Amount); }
void APGMultiplayerPlayerState::AddMatchScore(int32 Amount){ MatchScore += Amount; }
void APGMultiplayerPlayerState::ResetMatchStats(){ Kills = 0; Deaths = 0; Assists = 0; MatchScore = 0;
	// PG reset respawn countdown for new match
	ReplicatedRespawnTimeRemaining = 0.0f;
	// Reset combat state for new round
	ReplicatedHealth = ReplicatedMaxHealth > 0.0f ? ReplicatedMaxHealth : 100.0f;
	bReplicatedAlive = true;
	ReplicatedRespawnTimeRemaining = 0.0f;
	ReplicatedHealth = 100.0f;
	ReplicatedMaxHealth = 100.0f;
	bReplicatedAlive = true;
	ReplicatedRespawnTimeRemaining = 0.0f; }
void APGMultiplayerPlayerState::SetCombatState(float NewHealth, float NewMaxHealth, bool bNewAlive)
{
	ReplicatedMaxHealth = FMath::Max(1.0f, NewMaxHealth);
	ReplicatedHealth = FMath::Clamp(NewHealth, 0.0f, ReplicatedMaxHealth);
	bReplicatedAlive = bNewAlive && ReplicatedHealth > 0.0f;
}

float APGMultiplayerPlayerState::GetReplicatedHealth() const
{
	return ReplicatedHealth;
}

float APGMultiplayerPlayerState::GetReplicatedMaxHealth() const
{
	return ReplicatedMaxHealth;
}

float APGMultiplayerPlayerState::GetReplicatedHealth01() const
{
	if (ReplicatedMaxHealth <= 0.0f)
	{
		return 0.0f;
	}

	return FMath::Clamp(ReplicatedHealth / ReplicatedMaxHealth, 0.0f, 1.0f);
}

bool APGMultiplayerPlayerState::IsPlayerAlive() const
{
	return bReplicatedAlive;
}
void APGMultiplayerPlayerState::SetRespawnState(float NewRespawnTimeRemaining)
{
	ReplicatedRespawnTimeRemaining = FMath::Max(0.0f, NewRespawnTimeRemaining);
}

float APGMultiplayerPlayerState::GetReplicatedRespawnTimeRemaining() const
{
	return ReplicatedRespawnTimeRemaining;
}
int32 APGMultiplayerPlayerState::GetKills() const{ return Kills; }
int32 APGMultiplayerPlayerState::GetDeaths() const{ return Deaths; }
int32 APGMultiplayerPlayerState::GetAssists() const{ return Assists; }
int32 APGMultiplayerPlayerState::GetMatchScore() const{ return MatchScore; }
float APGMultiplayerPlayerState::GetKillDeathRatio() const{ return Deaths <= 0 ? static_cast<float>(Kills) : static_cast<float>(Kills) / static_cast<float>(Deaths); }
FPGScoreboardEntry APGMultiplayerPlayerState::BuildScoreboardEntry() const
{
	FPGScoreboardEntry Entry;
		const FString BasePlayerName = GetPlayerName().IsEmpty()
		? FString(TEXT("Player"))
		: GetPlayerName();

	// PG unique scoreboard display name
	Entry.PlayerName = FString::Printf(
		TEXT("%s_%d"),
		*BasePlayerName,
		GetPlayerId()
	);
	Entry.Team = PlayerTeam;
	Entry.Kills = Kills;
	Entry.Deaths = Deaths;
	Entry.Assists = Assists;
	Entry.MatchScore = MatchScore;
	return Entry;
}
void APGMultiplayerPlayerState::OnRep_PlayerTeam(){}
void APGMultiplayerPlayerState::OnRep_Kills(){}
void APGMultiplayerPlayerState::OnRep_Deaths(){}
void APGMultiplayerPlayerState::OnRep_Assists(){}
void APGMultiplayerPlayerState::OnRep_MatchScore(){}

void APGMultiplayerPlayerState::OnRep_ReplicatedHealth()
{
}

void APGMultiplayerPlayerState::OnRep_ReplicatedMaxHealth()
{
}

void APGMultiplayerPlayerState::OnRep_ReplicatedAlive()
{
}

void APGMultiplayerPlayerState::OnRep_ReplicatedRespawnTimeRemaining()
{
}