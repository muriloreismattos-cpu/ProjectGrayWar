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


UENUM(BlueprintType)
enum class EPGTDMLoadout : uint8
{
	Assault UMETA(DisplayName = "Assault"),
	SMG UMETA(DisplayName = "SMG"),
	Marksman UMETA(DisplayName = "Marksman"),
	Support UMETA(DisplayName = "Support")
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

UENUM(BlueprintType)
enum class EPGCODPrimaryWeapon : uint8
{
	AssaultRifle UMETA(DisplayName = "Assault Rifle"),
	SMG UMETA(DisplayName = "SMG"),
	MarksmanRifle UMETA(DisplayName = "Marksman Rifle"),
	LMG UMETA(DisplayName = "LMG"),
	SniperRifle UMETA(DisplayName = "Sniper Rifle")
};

UENUM(BlueprintType)
enum class EPGCODSecondaryWeapon : uint8
{
	Pistol UMETA(DisplayName = "Pistol"),
	MachinePistol UMETA(DisplayName = "Machine Pistol"),
	Launcher UMETA(DisplayName = "Launcher")
};

UENUM(BlueprintType)
enum class EPGCODPerkSlot1 : uint8
{
	Lightweight UMETA(DisplayName = "Lightweight"),
	Scavenger UMETA(DisplayName = "Scavenger"),
	FlakJacket UMETA(DisplayName = "Flak Jacket")
};

UENUM(BlueprintType)
enum class EPGCODPerkSlot2 : uint8
{
	Quickdraw UMETA(DisplayName = "Quickdraw"),
	ColdBlooded UMETA(DisplayName = "Cold Blooded"),
	Hardline UMETA(DisplayName = "Hardline")
};

UENUM(BlueprintType)
enum class EPGCODPerkSlot3 : uint8
{
	Marathon UMETA(DisplayName = "Marathon"),
	DeadSilence UMETA(DisplayName = "Dead Silence"),
	TacticalMask UMETA(DisplayName = "Tactical Mask")
};

UENUM(BlueprintType)
enum class EPGCODLethalEquipment : uint8
{
	Frag UMETA(DisplayName = "Frag"),
	Semtex UMETA(DisplayName = "Semtex"),
	Claymore UMETA(DisplayName = "Claymore")
};

UENUM(BlueprintType)
enum class EPGCODTacticalEquipment : uint8
{
	Flashbang UMETA(DisplayName = "Flashbang"),
	Smoke UMETA(DisplayName = "Smoke"),
	Stun UMETA(DisplayName = "Stun")
};

USTRUCT(BlueprintType)
struct PROJECTGRAYWAR_API FPGCODCreateClassLoadout
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectGrayWar|COD|CreateClass")
	FString ClassName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectGrayWar|COD|CreateClass")
	EPGCODPrimaryWeapon PrimaryWeapon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectGrayWar|COD|CreateClass")
	EPGCODSecondaryWeapon SecondaryWeapon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectGrayWar|COD|CreateClass")
	EPGCODPerkSlot1 Perk1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectGrayWar|COD|CreateClass")
	EPGCODPerkSlot2 Perk2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectGrayWar|COD|CreateClass")
	EPGCODPerkSlot3 Perk3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectGrayWar|COD|CreateClass")
	EPGCODLethalEquipment Lethal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectGrayWar|COD|CreateClass")
	EPGCODTacticalEquipment Tactical;

	FPGCODCreateClassLoadout()
	{
		ClassName = TEXT("Assault");
		PrimaryWeapon = EPGCODPrimaryWeapon::AssaultRifle;
		SecondaryWeapon = EPGCODSecondaryWeapon::Pistol;
		Perk1 = EPGCODPerkSlot1::Lightweight;
		Perk2 = EPGCODPerkSlot2::Quickdraw;
		Perk3 = EPGCODPerkSlot3::Marathon;
		Lethal = EPGCODLethalEquipment::Frag;
		Tactical = EPGCODTacticalEquipment::Flashbang;
	}
};


UENUM(BlueprintType)
enum class EPGCODKillstreakReward : uint8
{
	UAV UMETA(DisplayName = "UAV"),
	CounterUAV UMETA(DisplayName = "Counter UAV"),
	PrecisionAirstrike UMETA(DisplayName = "Precision Airstrike"),
	AttackHelicopter UMETA(DisplayName = "Attack Helicopter"),
	ChopperGunner UMETA(DisplayName = "Chopper Gunner")
};

USTRUCT(BlueprintType)
struct PROJECTGRAYWAR_API FPGCODKillstreakSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectGrayWar|COD|Killstreak")
	EPGCODKillstreakReward Reward;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectGrayWar|COD|Killstreak")
	int32 RequiredKills;

	FPGCODKillstreakSlot()
	{
		Reward = EPGCODKillstreakReward::UAV;
		RequiredKills = 3;
	}

	FPGCODKillstreakSlot(EPGCODKillstreakReward InReward, int32 InRequiredKills)
	{
		Reward = InReward;
		RequiredKills = InRequiredKills;
	}
};

// PG COD killstreak data foundation
// PG COD create class data foundation
