#include "PGMultiplayerGameState.h"
#include "PGMultiplayerPlayerState.h"
#include "Net/UnrealNetwork.h"

APGMultiplayerGameState::APGMultiplayerGameState()
{
	MatchPhase = EPGMultiplayerMatchPhase::Warmup;
	MatchTimeRemaining = 0.0f;
	TeamOneScore = 0;
	TeamTwoScore = 0;
	RoundNumber = 0;
	LastWinningTeam = EPGTeam::Neutral;
	SetReplicates(true);
}

void APGMultiplayerGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APGMultiplayerGameState, MatchPhase);
	DOREPLIFETIME(APGMultiplayerGameState, MatchTimeRemaining);
	DOREPLIFETIME(APGMultiplayerGameState, TeamOneScore);
	DOREPLIFETIME(APGMultiplayerGameState, TeamTwoScore);
	DOREPLIFETIME(APGMultiplayerGameState, RoundNumber);
	DOREPLIFETIME(APGMultiplayerGameState, LastWinningTeam);
	DOREPLIFETIME(APGMultiplayerGameState, KillFeedMessages);
}

void APGMultiplayerGameState::SetMatchPhase(EPGMultiplayerMatchPhase NewMatchPhase){ MatchPhase = NewMatchPhase; }
EPGMultiplayerMatchPhase APGMultiplayerGameState::GetMatchPhase() const{ return MatchPhase; }
void APGMultiplayerGameState::SetMatchTimeRemaining(float NewTimeRemaining){ MatchTimeRemaining = FMath::Max(0.0f, NewTimeRemaining); }
float APGMultiplayerGameState::GetMatchTimeRemaining() const{ return MatchTimeRemaining; }
void APGMultiplayerGameState::AddTeamScore(EPGTeam Team, int32 Amount){ if(Team==EPGTeam::TeamOne){TeamOneScore+=Amount;} else if(Team==EPGTeam::TeamTwo){TeamTwoScore+=Amount;} }
int32 APGMultiplayerGameState::GetTeamScore(EPGTeam Team) const{ if(Team==EPGTeam::TeamOne){return TeamOneScore;} if(Team==EPGTeam::TeamTwo){return TeamTwoScore;} return 0; }

void APGMultiplayerGameState::SetRoundNumber(int32 NewRoundNumber)
{
	RoundNumber = FMath::Max(0, NewRoundNumber);
}

int32 APGMultiplayerGameState::GetRoundNumber() const
{
	return RoundNumber;
}

void APGMultiplayerGameState::SetLastWinningTeam(EPGTeam NewWinningTeam)
{
	LastWinningTeam = NewWinningTeam;
}

EPGTeam APGMultiplayerGameState::GetLastWinningTeam() const
{
	return LastWinningTeam;
}
void APGMultiplayerGameState::ResetTeamScores()
{
	TeamOneScore = 0;
	TeamTwoScore = 0;
}
void APGMultiplayerGameState::AddKillFeedMessage(const FString& NewMessage)
{
	if (NewMessage.IsEmpty())
	{
		return;
	}

	KillFeedMessages.Insert(NewMessage, 0);

	const int32 MaxKillFeedMessages = 6;

	while (KillFeedMessages.Num() > MaxKillFeedMessages)
	{
		KillFeedMessages.RemoveAt(KillFeedMessages.Num() - 1);
	}
}

void APGMultiplayerGameState::ClearKillFeedMessages()
{
	KillFeedMessages.Reset();
}

TArray<FString> APGMultiplayerGameState::GetKillFeedMessages() const
{
	return KillFeedMessages;
}
TArray<FPGScoreboardEntry> APGMultiplayerGameState::BuildScoreboardEntries() const
{
	TArray<FPGScoreboardEntry> Entries;
	for (APlayerState* BasePlayerState : PlayerArray)
	{
		if (const APGMultiplayerPlayerState* PGPlayerState = Cast<APGMultiplayerPlayerState>(BasePlayerState))
		{
			Entries.Add(PGPlayerState->BuildScoreboardEntry());
		}
	}
	Entries.Sort([](const FPGScoreboardEntry& A, const FPGScoreboardEntry& B)
	{
		if (A.MatchScore != B.MatchScore){ return A.MatchScore > B.MatchScore; }
		return A.Kills > B.Kills;
	});
	return Entries;
}
void APGMultiplayerGameState::OnRep_MatchPhase(){}
void APGMultiplayerGameState::OnRep_MatchTimeRemaining(){}
void APGMultiplayerGameState::OnRep_TeamOneScore(){}
void APGMultiplayerGameState::OnRep_TeamTwoScore(){}

void APGMultiplayerGameState::OnRep_RoundNumber(){}
void APGMultiplayerGameState::OnRep_LastWinningTeam(){}
void APGMultiplayerGameState::OnRep_KillFeedMessages(){}