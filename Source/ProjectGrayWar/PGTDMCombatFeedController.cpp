#include "PGTDMCombatFeedController.h"

#include "PGMultiplayerGameState.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"

APGTDMCombatFeedController::APGTDMCombatFeedController()
{
	PrimaryActorTick.bCanEverTick = true;

	bShowCombatFeed = true;
	RefreshInterval = 0.20f;
	FeedLineLifetime = 7.0f;
	MaxFeedLines = 6;
	NextRefreshTime = 0.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	FeedLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FeedLight"));
	FeedLight->SetupAttachment(SceneRoot);
	FeedLight->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
	FeedLight->SetLightColor(FLinearColor(1.0f, 0.55f, 0.10f, 1.0f));
	FeedLight->SetIntensity(1500.0f);
	FeedLight->SetAttenuationRadius(520.0f);

	FeedText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("FeedText"));
	FeedText->SetupAttachment(SceneRoot);
	FeedText->SetRelativeLocation(FVector(0.0f, 0.0f, 210.0f));
	FeedText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	FeedText->SetHorizontalAlignment(EHTA_Center);
	FeedText->SetVerticalAlignment(EVRTA_TextCenter);
	FeedText->SetWorldSize(20.0f);
}

void APGTDMCombatFeedController::BeginPlay()
{
	Super::BeginPlay();

	PollScoreboard();
	UpdateFeedText();

	UE_LOG(LogTemp, Warning, TEXT("TDM combat feed controller online"));
}

void APGTDMCombatFeedController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now >= NextRefreshTime)
	{
		PollScoreboard();
		RemoveExpiredLines();
		UpdateFeedText();

		NextRefreshTime = Now + RefreshInterval;
	}
}

void APGTDMCombatFeedController::PollScoreboard()
{
	const APGMultiplayerGameState* PGGameState = GetWorld() ? GetWorld()->GetGameState<APGMultiplayerGameState>() : nullptr;

	if (!PGGameState)
	{
		return;
	}

	const TArray<FPGScoreboardEntry> Entries = PGGameState->BuildScoreboardEntries();

	if (LastKnownKills.Num() <= 0 && LastKnownDeaths.Num() <= 0)
	{
		PrimeScoreboardCache(Entries);
		return;
	}

	TArray<FPGScoreboardEntry> Killers;
	TArray<FPGScoreboardEntry> Victims;

	for (const FPGScoreboardEntry& Entry : Entries)
	{
		const int32* OldKills = LastKnownKills.Find(Entry.PlayerName);
		const int32* OldDeaths = LastKnownDeaths.Find(Entry.PlayerName);
		const int32* OldScore = LastKnownScores.Find(Entry.PlayerName);

		const int32 PreviousKills = OldKills ? *OldKills : Entry.Kills;
		const int32 PreviousDeaths = OldDeaths ? *OldDeaths : Entry.Deaths;
		const int32 PreviousScore = OldScore ? *OldScore : Entry.MatchScore;

		const int32 KillDelta = Entry.Kills - PreviousKills;
		const int32 DeathDelta = Entry.Deaths - PreviousDeaths;
		const int32 ScoreDelta = Entry.MatchScore - PreviousScore;

		for (int32 Index = 0; Index < KillDelta; ++Index)
		{
			Killers.Add(Entry);
		}

		for (int32 Index = 0; Index < DeathDelta; ++Index)
		{
			Victims.Add(Entry);
		}

		if (KillDelta <= 0 && DeathDelta <= 0 && FMath::Abs(ScoreDelta) >= 100)
		{
			AddFeedLine(FString::Printf(
				TEXT("%s %s score %+d"),
				*BuildTeamPrefix(Entry.Team),
				*Entry.PlayerName,
				ScoreDelta
			));
		}

		LastKnownKills.Add(Entry.PlayerName, Entry.Kills);
		LastKnownDeaths.Add(Entry.PlayerName, Entry.Deaths);
		LastKnownScores.Add(Entry.PlayerName, Entry.MatchScore);
	}

	const int32 PairCount = FMath::Min(Killers.Num(), Victims.Num());

	for (int32 Index = 0; Index < PairCount; ++Index)
	{
		const FPGScoreboardEntry& Killer = Killers[Index];
		const FPGScoreboardEntry& Victim = Victims[Index];

		AddFeedLine(FString::Printf(
			TEXT("%s %s eliminated %s %s"),
			*BuildTeamPrefix(Killer.Team),
			*Killer.PlayerName,
			*BuildTeamPrefix(Victim.Team),
			*Victim.PlayerName
		));
	}

	for (int32 Index = PairCount; Index < Killers.Num(); ++Index)
	{
		const FPGScoreboardEntry& Killer = Killers[Index];

		AddFeedLine(FString::Printf(
			TEXT("%s %s scored a kill"),
			*BuildTeamPrefix(Killer.Team),
			*Killer.PlayerName
		));
	}

	for (int32 Index = PairCount; Index < Victims.Num(); ++Index)
	{
		const FPGScoreboardEntry& Victim = Victims[Index];

		AddFeedLine(FString::Printf(
			TEXT("%s %s died"),
			*BuildTeamPrefix(Victim.Team),
			*Victim.PlayerName
		));
	}
}

void APGTDMCombatFeedController::PrimeScoreboardCache(const TArray<FPGScoreboardEntry>& Entries)
{
	for (const FPGScoreboardEntry& Entry : Entries)
	{
		LastKnownKills.Add(Entry.PlayerName, Entry.Kills);
		LastKnownDeaths.Add(Entry.PlayerName, Entry.Deaths);
		LastKnownScores.Add(Entry.PlayerName, Entry.MatchScore);
	}
}

void APGTDMCombatFeedController::AddFeedLine(const FString& NewLine)
{
	if (!GetWorld())
	{
		return;
	}

	FeedLines.Insert(NewLine, 0);
	FeedLineExpireTimes.Insert(GetWorld()->GetTimeSeconds() + FeedLineLifetime, 0);

	while (FeedLines.Num() > MaxFeedLines)
	{
		FeedLines.RemoveAt(FeedLines.Num() - 1);
		FeedLineExpireTimes.RemoveAt(FeedLineExpireTimes.Num() - 1);
	}

	UE_LOG(LogTemp, Warning, TEXT("TDM Combat Feed: %s"), *NewLine);
}

void APGTDMCombatFeedController::RemoveExpiredLines()
{
	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	for (int32 Index = FeedLines.Num() - 1; Index >= 0; --Index)
	{
		if (!FeedLineExpireTimes.IsValidIndex(Index) || FeedLineExpireTimes[Index] <= Now)
		{
			FeedLines.RemoveAt(Index);

			if (FeedLineExpireTimes.IsValidIndex(Index))
			{
				FeedLineExpireTimes.RemoveAt(Index);
			}
		}
	}
}

void APGTDMCombatFeedController::UpdateFeedText()
{
	if (!FeedText)
	{
		return;
	}

	FeedText->SetVisibility(bShowCombatFeed, true);

	FString FinalText = FString::Printf(
		TEXT("COMBAT FEED\n%s\n"),
		*BuildPhaseLine()
	);

	if (FeedLines.Num() <= 0)
	{
		FinalText += TEXT("Waiting for first kill...");
	}
	else
	{
		for (const FString& Line : FeedLines)
		{
			FinalText += FString::Printf(TEXT("\n%s"), *Line);
		}
	}

	FeedText->SetText(FText::FromString(FinalText));
}

FString APGTDMCombatFeedController::BuildTeamPrefix(EPGTeam Team) const
{
	if (Team == EPGTeam::TeamOne)
	{
		return TEXT("[T1]");
	}

	if (Team == EPGTeam::TeamTwo)
	{
		return TEXT("[T2]");
	}

	if (Team == EPGTeam::Spectator)
	{
		return TEXT("[SPEC]");
	}

	return TEXT("[N]");
}

FString APGTDMCombatFeedController::BuildPhaseLine() const
{
	const APGMultiplayerGameState* PGGameState = GetWorld() ? GetWorld()->GetGameState<APGMultiplayerGameState>() : nullptr;

	if (!PGGameState)
	{
		return TEXT("No multiplayer GameState");
	}

	const EPGMultiplayerMatchPhase Phase = PGGameState->GetMatchPhase();

	if (Phase == EPGMultiplayerMatchPhase::Warmup)
	{
		return FString::Printf(TEXT("WARMUP %.0fs"), PGGameState->GetMatchTimeRemaining());
	}

	if (Phase == EPGMultiplayerMatchPhase::InProgress)
	{
		return FString::Printf(TEXT("MATCH LIVE %.0fs"), PGGameState->GetMatchTimeRemaining());
	}

	FString WinnerLabel = TEXT("TIE");

	if (PGGameState->GetLastWinningTeam() == EPGTeam::TeamOne)
	{
		WinnerLabel = TEXT("T1 WINS");
	}
	else if (PGGameState->GetLastWinningTeam() == EPGTeam::TeamTwo)
	{
		WinnerLabel = TEXT("T2 WINS");
	}

	return FString::Printf(
		TEXT("ROUND %d | POST MATCH %.0fs | %s"),
		PGGameState->GetRoundNumber(),
		PGGameState->GetMatchTimeRemaining(),
		*WinnerLabel
	);
}
