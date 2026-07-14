#include "PGTDMPlayerHUD.h"

#include "PGMultiplayerGameState.h"
#include "PGMultiplayerPlayerState.h"
#include "PGMultiplayerTypes.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"

void APGTDMPlayerHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas || !GetWorld())
	{
		return;
	}

	const APGMultiplayerGameState* PGGameState = GetWorld()->GetGameState<APGMultiplayerGameState>();

	if (!PGGameState)
	{
		float Y = 24.0f;
		DrawLine(TEXT("PROJECT GRAY WAR"), 24.0f, Y, FColor::White, 1.15f);
		DrawLine(TEXT("No APGMultiplayerGameState found."), 24.0f, Y, FColor::Red, 0.9f);
		DrawLine(TEXT("Set GameMode to PGTeamDeathmatchGameMode."), 24.0f, Y, FColor::Yellow, 0.9f);
		return;
	}

	const APlayerController* OwningPC = GetOwningPlayerController();
	const APGMultiplayerPlayerState* LocalPlayerState = OwningPC
		? Cast<APGMultiplayerPlayerState>(OwningPC->PlayerState)
		: nullptr;

	DrawTopMatchBar(PGGameState);
	DrawLocalPlayerPanel(LocalPlayerState, PGGameState);
	DrawMiniScoreboard(PGGameState);
	DrawKillFeedPanel(PGGameState);
	DrawPhaseBanner(PGGameState);
}

void APGTDMPlayerHUD::DrawLine(const FString& Text, float X, float& Y, const FColor& Color, float Scale)
{
	DrawText(Text, Color, X, Y, GetHUDFont(), Scale, false);
	Y += 22.0f * FMath::Max(Scale, 0.75f);
}

void APGTDMPlayerHUD::DrawTopMatchBar(const APGMultiplayerGameState* PGGameState)
{
	if (!PGGameState || !Canvas)
	{
		return;
	}

	const FString TopLine = FString::Printf(
		TEXT("TEAM DEATHMATCH   |   ROUND %d   |   %s   |   %.0fs"),
		PGGameState->GetRoundNumber(),
		*GetPhaseLabel(PGGameState),
		PGGameState->GetMatchTimeRemaining()
	);

	const FString ScoreLine = FString::Printf(
		TEXT("TEAM ONE  %d     x     %d  TEAM TWO"),
		PGGameState->GetTeamScore(EPGTeam::TeamOne),
		PGGameState->GetTeamScore(EPGTeam::TeamTwo)
	);

	float Y = 20.0f;
	DrawText(TopLine, FColor::White, Canvas->SizeX * 0.5f - 260.0f, Y, GetHUDFont(), 1.0f, false);
	Y += 24.0f;
	DrawText(ScoreLine, FColor::Yellow, Canvas->SizeX * 0.5f - 185.0f, Y, GetHUDFont(), 1.1f, false);
}

void APGTDMPlayerHUD::DrawLocalPlayerPanel(const APGMultiplayerPlayerState* PGPlayerState, const APGMultiplayerGameState* PGGameState)
{
	float Y = Canvas ? Canvas->SizeY - 178.0f : 540.0f;
	const float X = 24.0f;

	DrawLine(TEXT("LOCAL PLAYER"), X, Y, FColor::White, 0.95f);

	if (!PGPlayerState)
	{
		DrawLine(TEXT("No local multiplayer PlayerState"), X, Y, FColor::Red, 0.85f);
		return;
	}

	const EPGTeam LocalTeam = PGPlayerState->GetPlayerTeam();
	DrawLine(
		FString::Printf(TEXT("Team: %s"), *GetTeamLabel(LocalTeam)),
		X,
		Y,
		GetTeamColor(LocalTeam),
		0.9f
	);

	DrawLine(
		FString::Printf(
			TEXT("K/D/A: %d / %d / %d    Score: %d"),
			PGPlayerState->GetKills(),
			PGPlayerState->GetDeaths(),
			PGPlayerState->GetAssists(),
			PGPlayerState->GetMatchScore()
		),
		X,
		Y,
		FColor::White,
		0.9f
	);

		DrawLine(
		FString::Printf(TEXT("Loadout: %s"), *PGPlayerState->GetLoadoutDisplayName()),
		X,
		Y,
		FColor::Silver,
		0.85f
	); // PG TDM local loadout HUD
		DrawLine(
		FString::Printf(
			TEXT("Streak: %d    Best: %d"),
			PGPlayerState->GetCurrentKillStreak(),
			PGPlayerState->GetBestKillStreak()
		),
		X,
		Y,
		FColor::Yellow,
		0.85f
	); // PG TDM local streak HUD
		DrawLine(
		PGPlayerState->GetLoadoutRoleDescription(),
		X,
		Y,
		FColor::Silver,
		0.78f
	); // PG TDM class identity HUD

	DrawLine(
		PGPlayerState->GetLoadoutStatSummary(),
		X,
		Y,
		FColor::Silver,
		0.74f
	); // PG TDM class stats HUD
		DrawLine(PGPlayerState->GetActiveCreateClassHUDLine(), X, Y, FColor::Silver, 0.76f); // PG COD create class HUD line
	DrawLine(PGPlayerState->GetCreateClassPerkSummary(), X, Y, FColor::Silver, 0.72f); // PG COD create class perks HUD line
	DrawLine(PGPlayerState->GetKillstreakPackageSummary(), X, Y, FColor::Silver, 0.70f); // PG COD killstreak package HUD line
	DrawLine(PGPlayerState->GetEarnedKillstreakSummary(), X, Y, FColor::Silver, 0.68f); // PG COD earned killstreak HUD line
const bool bAlive = PGPlayerState->IsPlayerAlive();

	if (bAlive)
	{
		DrawLine(
			FString::Printf(
				TEXT("HP: %.0f / %.0f"),
				PGPlayerState->GetReplicatedHealth(),
				PGPlayerState->GetReplicatedMaxHealth()
			),
			X,
			Y,
			FColor::Green,
			0.9f
		);
	}
	else
	{
		DrawLine(
			FString::Printf(TEXT("DEAD - Respawn in %.1fs"), PGPlayerState->GetReplicatedRespawnTimeRemaining()),
			X,
			Y,
			FColor::Red,
			0.9f
		);
	}

	if (PGGameState && PGGameState->GetMatchPhase() != EPGMultiplayerMatchPhase::InProgress)
	{
		DrawLine(TEXT("Weapons locked until MATCH LIVE"), X, Y, FColor::Silver, 0.82f);
	}
}

void APGTDMPlayerHUD::DrawMiniScoreboard(const APGMultiplayerGameState* PGGameState)
{
	if (!PGGameState || !Canvas)
	{
		return;
	}

	TArray<FPGScoreboardEntry> Entries = PGGameState->BuildScoreboardEntries();

	const float X = Canvas->SizeX - 330.0f;
	float Y = 100.0f;

	DrawLine(TEXT("SCOREBOARD"), X, Y, FColor::White, 0.95f);
	DrawLine(TEXT("TEAM   K   D   SCORE   PLAYER"), X, Y, FColor::Silver, 0.72f);

	const int32 MaxEntriesToDraw = FMath::Min(Entries.Num(), 8);

	for (int32 Index = 0; Index < MaxEntriesToDraw; ++Index)
	{
		const FPGScoreboardEntry& Entry = Entries[Index];

		const FString Line = FString::Printf(
			TEXT("%s    %02d  %02d  %04d    %s"),
			*GetTeamLabel(Entry.Team),
			Entry.Kills,
			Entry.Deaths,
			Entry.MatchScore,
			*Entry.PlayerName
		);

		DrawLine(Line, X, Y, GetTeamColor(Entry.Team), 0.72f);
	}
}

void APGTDMPlayerHUD::DrawKillFeedPanel(const APGMultiplayerGameState* PGGameState)
{
	if (!PGGameState || !Canvas)
	{
		return;
	}

	const TArray<FString> Messages = PGGameState->GetKillFeedMessages();

	if (Messages.Num() <= 0)
	{
		return;
	}

	const float X = Canvas->SizeX - 390.0f;
	float Y = Canvas->SizeY - 210.0f;

	DrawLine(TEXT("EVENT FEED"), X, Y, FColor::White, 0.82f);

	const int32 MaxLines = FMath::Min(Messages.Num(), 6);

	for (int32 Index = 0; Index < MaxLines; ++Index)
	{
		DrawLine(Messages[Index], X, Y, FColor::Yellow, 0.76f);
	}
}
void APGTDMPlayerHUD::DrawPhaseBanner(const APGMultiplayerGameState* PGGameState)
{
	if (!PGGameState || !Canvas)
	{
		return;
	}

	const EPGMultiplayerMatchPhase Phase = PGGameState->GetMatchPhase();

	if (Phase == EPGMultiplayerMatchPhase::InProgress)
	{
		return;
	}

	FString BannerText;

	if (Phase == EPGMultiplayerMatchPhase::Warmup)
	{
		BannerText = FString::Printf(TEXT("MATCH STARTS IN %.0f"), PGGameState->GetMatchTimeRemaining());
	}
	else if (Phase == EPGMultiplayerMatchPhase::PostMatch)
	{
		FString WinnerText = TEXT("ROUND DRAW");

		if (PGGameState->GetLastWinningTeam() == EPGTeam::TeamOne)
		{
			WinnerText = TEXT("TEAM ONE WINS");
		}
		else if (PGGameState->GetLastWinningTeam() == EPGTeam::TeamTwo)
		{
			WinnerText = TEXT("TEAM TWO WINS");
		}

		BannerText = FString::Printf(TEXT("%s   |   NEXT ROUND IN %.0f"), *WinnerText, PGGameState->GetMatchTimeRemaining());
	}
	else
	{
		BannerText = TEXT("WAITING FOR MATCH");
	}

	DrawText(
		BannerText,
		FColor::Yellow,
		Canvas->SizeX * 0.5f - 210.0f,
		Canvas->SizeY * 0.5f - 60.0f,
		GetHUDFont(),
		1.35f,
		false
	);
}

FString APGTDMPlayerHUD::GetPhaseLabel(const APGMultiplayerGameState* PGGameState) const
{
	if (!PGGameState)
	{
		return TEXT("NO GAMESTATE");
	}

	switch (PGGameState->GetMatchPhase())
	{
	case EPGMultiplayerMatchPhase::Warmup:
		return TEXT("WARMUP");
	case EPGMultiplayerMatchPhase::InProgress:
		return TEXT("MATCH LIVE");
	case EPGMultiplayerMatchPhase::PostMatch:
		return TEXT("POST MATCH");
	default:
		return TEXT("UNKNOWN");
	}
}

FString APGTDMPlayerHUD::GetTeamLabelFromState(const APGMultiplayerPlayerState* PGPlayerState) const
{
	return PGPlayerState ? GetTeamLabel(PGPlayerState->GetPlayerTeam()) : TEXT("NO TEAM");
}

FString APGTDMPlayerHUD::GetTeamLabel(EPGTeam Team) const
{
	switch (Team)
	{
	case EPGTeam::TeamOne:
		return TEXT("T1");
	case EPGTeam::TeamTwo:
		return TEXT("T2");
	case EPGTeam::Spectator:
		return TEXT("SPEC");
	default:
		return TEXT("N");
	}
}

FColor APGTDMPlayerHUD::GetTeamColor(EPGTeam Team) const
{
	switch (Team)
	{
	case EPGTeam::TeamOne:
		return FColor(90, 170, 255);
	case EPGTeam::TeamTwo:
		return FColor(255, 95, 80);
	case EPGTeam::Spectator:
		return FColor::Silver;
	default:
		return FColor::White;
	}
}

UFont* APGTDMPlayerHUD::GetHUDFont() const
{
	return GEngine ? GEngine->GetSmallFont() : nullptr;
}
