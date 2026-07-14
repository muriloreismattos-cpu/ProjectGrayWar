#include "PGMultiplayerGameState.h"
#include "PGMultiplayerPlayerState.h"
#include "Net/UnrealNetwork.h"

APGMultiplayerGameState::APGMultiplayerGameState()
{
	MatchPhase = EPGMultiplayerMatchPhase::Warmup;
	MatchTimeRemaining = 0.0f;
	TeamOneScore = 0;
	TeamTwoScore = 0;
	VictoryTargetScore = 75;
	CurrentLeadingTeam = EPGTeam::Neutral;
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
	DOREPLIFETIME(APGMultiplayerGameState, VictoryTargetScore);
	DOREPLIFETIME(APGMultiplayerGameState, CurrentLeadingTeam);
	DOREPLIFETIME(APGMultiplayerGameState, RoundNumber);
	DOREPLIFETIME(APGMultiplayerGameState, LastWinningTeam);
	DOREPLIFETIME(APGMultiplayerGameState, KillFeedMessages);
}

void APGMultiplayerGameState::SetMatchPhase(EPGMultiplayerMatchPhase NewMatchPhase){ MatchPhase = NewMatchPhase; }
EPGMultiplayerMatchPhase APGMultiplayerGameState::GetMatchPhase() const{ return MatchPhase; }
void APGMultiplayerGameState::SetMatchTimeRemaining(float NewTimeRemaining){ MatchTimeRemaining = FMath::Max(0.0f, NewTimeRemaining); }
float APGMultiplayerGameState::GetMatchTimeRemaining() const{ return MatchTimeRemaining; }
void APGMultiplayerGameState::AddTeamScore(EPGTeam Team, int32 Amount)
{
	const int32 SafeAmount = FMath::Max(0, Amount);

	if (SafeAmount <= 0)
	{
		return;
	}

	const EPGTeam PreviousLeader = CurrentLeadingTeam;

	switch (Team)
	{
	case EPGTeam::TeamOne:
		TeamOneScore += SafeAmount;
		break;

	case EPGTeam::TeamTwo:
		TeamTwoScore += SafeAmount;
		break;

	default:
		break;
	}

	if (TeamOneScore > TeamTwoScore)
	{
		CurrentLeadingTeam = EPGTeam::TeamOne;
	}
	else if (TeamTwoScore > TeamOneScore)
	{
		CurrentLeadingTeam = EPGTeam::TeamTwo;
	}
	else
	{
		CurrentLeadingTeam = EPGTeam::Neutral;
	}

	if (PreviousLeader != CurrentLeadingTeam)
	{
		if (CurrentLeadingTeam == EPGTeam::TeamOne)
		{
			AddKillFeedMessage(TEXT("TEAM ONE TAKES THE LEAD"));
		}
		else if (CurrentLeadingTeam == EPGTeam::TeamTwo)
		{
			AddKillFeedMessage(TEXT("TEAM TWO TAKES THE LEAD"));
		}
		else
		{
			AddKillFeedMessage(TEXT("SCORE TIED"));
		}
	}

	// PG TDM lead status updated by score
}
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
	CurrentLeadingTeam = EPGTeam::Neutral;

	// PG TDM lead status reset with scores
}
void APGMultiplayerGameState::SetVictoryTargetScore(int32 NewVictoryTargetScore)
{
	VictoryTargetScore = FMath::Max(1, NewVictoryTargetScore);

	// PG TDM victory target replicated
}

int32 APGMultiplayerGameState::GetVictoryTargetScore() const
{
	return VictoryTargetScore;
}

int32 APGMultiplayerGameState::GetScoreRemainingForTeam(EPGTeam Team) const
{
	return FMath::Max(0, VictoryTargetScore - GetTeamScore(Team));
}

void APGMultiplayerGameState::OnRep_VictoryTargetScore(){}

void APGMultiplayerGameState::SetCurrentLeadingTeam(EPGTeam NewLeadingTeam)
{
	CurrentLeadingTeam = NewLeadingTeam;
}

EPGTeam APGMultiplayerGameState::GetCurrentLeadingTeam() const
{
	return CurrentLeadingTeam;
}

int32 APGMultiplayerGameState::GetScoreLeadAmount() const
{
	return FMath::Abs(TeamOneScore - TeamTwoScore);
}

FString APGMultiplayerGameState::GetLeadingTeamDisplayName() const
{
	switch (CurrentLeadingTeam)
	{
	case EPGTeam::TeamOne:
		return TEXT("Team One");

	case EPGTeam::TeamTwo:
		return TEXT("Team Two");

	default:
		return TEXT("Tied");
	}
}

void APGMultiplayerGameState::OnRep_CurrentLeadingTeam(){}

// PG TDM lead status helpers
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

void APGMultiplayerGameState::AddKillFeedMessage(const FString& Message)
{
	if (Message.IsEmpty())
	{
		return;
	}

	KillFeedMessages.Add(Message);

	constexpr int32 MaxKillFeedMessages = 8;

	while (KillFeedMessages.Num() > MaxKillFeedMessages)
	{
		KillFeedMessages.RemoveAt(0);
	}

	// PG restore replicated kill feed implementation
}
void APGMultiplayerGameState::ClearKillFeedMessages()
{
	KillFeedMessages.Empty();

	// PG restore clear kill feed implementation
}
TArray<FString> APGMultiplayerGameState::GetKillFeedMessages() const
{
	return KillFeedMessages;
}
