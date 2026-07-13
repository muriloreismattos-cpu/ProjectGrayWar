#pragma once

#include "CoreMinimal.h"

#include "PGMultiplayerTypes.generated.h"

UENUM(BlueprintType)
enum class EPGTeam : uint8
{
	Neutral UMETA(DisplayName = "Neutral"),
	TeamOne UMETA(DisplayName = "Team One"),
	TeamTwo UMETA(DisplayName = "Team Two"),
	Spectator UMETA(DisplayName = "Spectator")
};

UENUM(BlueprintType)
enum class EPGMultiplayerMatchPhase : uint8
{
	Warmup UMETA(DisplayName = "Warmup"),
	InProgress UMETA(DisplayName = "In Progress"),
	PostMatch UMETA(DisplayName = "Post Match")
};

USTRUCT(BlueprintType)
struct FPGScoreboardEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Scoreboard")
	FString PlayerName;

	UPROPERTY(BlueprintReadOnly, Category = "Scoreboard")
	EPGTeam Team;

	UPROPERTY(BlueprintReadOnly, Category = "Scoreboard")
	int32 Kills;

	UPROPERTY(BlueprintReadOnly, Category = "Scoreboard")
	int32 Deaths;

	UPROPERTY(BlueprintReadOnly, Category = "Scoreboard")
	int32 Assists;

	UPROPERTY(BlueprintReadOnly, Category = "Scoreboard")
	int32 MatchScore;

	FPGScoreboardEntry()
	{
		PlayerName = TEXT("Player");
		Team = EPGTeam::Neutral;
		Kills = 0;
		Deaths = 0;
		Assists = 0;
		MatchScore = 0;
	}
};
