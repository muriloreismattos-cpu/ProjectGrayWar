#include "PGMultiplayerPlayerState.h"
#include "Net/UnrealNetwork.h"

APGMultiplayerPlayerState::APGMultiplayerPlayerState()
{
	PlayerTeam = EPGTeam::Neutral;
	Kills = 0;
	Deaths = 0;
	Assists = 0;
	MatchScore = 0;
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
}

void APGMultiplayerPlayerState::SetPlayerTeam(EPGTeam NewTeam){ PlayerTeam = NewTeam; }
EPGTeam APGMultiplayerPlayerState::GetPlayerTeam() const{ return PlayerTeam; }
void APGMultiplayerPlayerState::AddKill(int32 Amount){ Kills += FMath::Max(0, Amount); }
void APGMultiplayerPlayerState::AddDeath(int32 Amount){ Deaths += FMath::Max(0, Amount); }
void APGMultiplayerPlayerState::AddAssist(int32 Amount){ Assists += FMath::Max(0, Amount); }
void APGMultiplayerPlayerState::AddMatchScore(int32 Amount){ MatchScore += Amount; }
void APGMultiplayerPlayerState::ResetMatchStats(){ Kills = 0; Deaths = 0; Assists = 0; MatchScore = 0; }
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
