#include "PGMultiplayerPlayerState.h"
#include "Net/UnrealNetwork.h"

APGMultiplayerPlayerState::APGMultiplayerPlayerState()
{
	PlayerTeam = EPGTeam::Neutral;
	Kills = 0;
	Deaths = 0;
	Assists = 0;
	MatchScore = 0;
	CurrentKillStreak = 0;
	BestKillStreak = 0;
	SelectedLoadout = EPGTDMLoadout::Assault;
	CreateClassLoadout = FPGCODCreateClassLoadout();
	ActiveCreateClassIndex = 0;
	BuildDefaultCreateClassPresets();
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
	DOREPLIFETIME(APGMultiplayerPlayerState, CurrentKillStreak);
	DOREPLIFETIME(APGMultiplayerPlayerState, BestKillStreak);
	DOREPLIFETIME(APGMultiplayerPlayerState, SelectedLoadout);
	DOREPLIFETIME(APGMultiplayerPlayerState, CreateClassLoadout);
	DOREPLIFETIME(APGMultiplayerPlayerState, CreateClassPresets);
	DOREPLIFETIME(APGMultiplayerPlayerState, ActiveCreateClassIndex);
	DOREPLIFETIME(APGMultiplayerPlayerState, ReplicatedHealth);
	DOREPLIFETIME(APGMultiplayerPlayerState, ReplicatedMaxHealth);
	DOREPLIFETIME(APGMultiplayerPlayerState, bReplicatedAlive);
	DOREPLIFETIME(APGMultiplayerPlayerState, ReplicatedRespawnTimeRemaining);
}

void APGMultiplayerPlayerState::SetPlayerTeam(EPGTeam NewTeam){ PlayerTeam = NewTeam; }
EPGTeam APGMultiplayerPlayerState::GetPlayerTeam() const{ return PlayerTeam; }
void APGMultiplayerPlayerState::AddKill(int32 Amount)
{
	const int32 SafeAmount = FMath::Max(0, Amount);

	if (SafeAmount <= 0)
	{
		return;
	}

	Kills += SafeAmount;
	CurrentKillStreak += SafeAmount;
	BestKillStreak = FMath::Max(BestKillStreak, CurrentKillStreak);

	// PG TDM killstreak add kill
}
void APGMultiplayerPlayerState::AddDeath(int32 Amount)
{
	const int32 SafeAmount = FMath::Max(0, Amount);

	if (SafeAmount <= 0)
	{
		return;
	}

	Deaths += SafeAmount;
	CurrentKillStreak = 0;

	// PG TDM killstreak reset on death
}
void APGMultiplayerPlayerState::AddAssist(int32 Amount){ Assists += FMath::Max(0, Amount); }
void APGMultiplayerPlayerState::AddMatchScore(int32 Amount){ MatchScore += Amount; }
void APGMultiplayerPlayerState::ResetMatchStats()
{
	Kills = 0;
	Deaths = 0;
	Assists = 0;
	MatchScore = 0;
	CurrentKillStreak = 0;
	BestKillStreak = 0;

	// PG TDM killstreak reset match stats
}
int32 APGMultiplayerPlayerState::GetKills() const{ return Kills; }
int32 APGMultiplayerPlayerState::GetDeaths() const{ return Deaths; }
int32 APGMultiplayerPlayerState::GetAssists() const{ return Assists; }
int32 APGMultiplayerPlayerState::GetMatchScore() const{ return MatchScore; }

int32 APGMultiplayerPlayerState::GetCurrentKillStreak() const
{
	return CurrentKillStreak;
}

int32 APGMultiplayerPlayerState::GetBestKillStreak() const
{
	return BestKillStreak;
}
float APGMultiplayerPlayerState::GetKillDeathRatio() const{ return Deaths <= 0 ? static_cast<float>(Kills) : static_cast<float>(Kills) / static_cast<float>(Deaths); }

void APGMultiplayerPlayerState::SetSelectedLoadout(EPGTDMLoadout NewLoadout)
{
	SelectedLoadout = NewLoadout;
}

EPGTDMLoadout APGMultiplayerPlayerState::GetSelectedLoadout() const
{
	return SelectedLoadout;
}

FString APGMultiplayerPlayerState::GetLoadoutDisplayName() const
{
	switch (SelectedLoadout)
	{
	case EPGTDMLoadout::Assault:
		return TEXT("Assault");
	case EPGTDMLoadout::SMG:
		return TEXT("SMG");
	case EPGTDMLoadout::Marksman:
		return TEXT("Marksman");
	case EPGTDMLoadout::Support:
		return TEXT("Support");
	default:
		return TEXT("Unknown");
	}
}


void APGMultiplayerPlayerState::BuildDefaultCreateClassPresets()
{
	CreateClassPresets.Empty();

	FPGCODCreateClassLoadout AssaultClass;
	AssaultClass.ClassName = TEXT("Assault");
	AssaultClass.PrimaryWeapon = EPGCODPrimaryWeapon::AssaultRifle;
	AssaultClass.SecondaryWeapon = EPGCODSecondaryWeapon::Pistol;
	AssaultClass.Perk1 = EPGCODPerkSlot1::Lightweight;
	AssaultClass.Perk2 = EPGCODPerkSlot2::Quickdraw;
	AssaultClass.Perk3 = EPGCODPerkSlot3::Marathon;
	AssaultClass.Lethal = EPGCODLethalEquipment::Frag;
	AssaultClass.Tactical = EPGCODTacticalEquipment::Flashbang;
	CreateClassPresets.Add(AssaultClass);

	FPGCODCreateClassLoadout RusherClass;
	RusherClass.ClassName = TEXT("Rusher");
	RusherClass.PrimaryWeapon = EPGCODPrimaryWeapon::SMG;
	RusherClass.SecondaryWeapon = EPGCODSecondaryWeapon::MachinePistol;
	RusherClass.Perk1 = EPGCODPerkSlot1::Lightweight;
	RusherClass.Perk2 = EPGCODPerkSlot2::Hardline;
	RusherClass.Perk3 = EPGCODPerkSlot3::DeadSilence;
	RusherClass.Lethal = EPGCODLethalEquipment::Semtex;
	RusherClass.Tactical = EPGCODTacticalEquipment::Stun;
	CreateClassPresets.Add(RusherClass);

	FPGCODCreateClassLoadout MarksmanClass;
	MarksmanClass.ClassName = TEXT("Marksman");
	MarksmanClass.PrimaryWeapon = EPGCODPrimaryWeapon::MarksmanRifle;
	MarksmanClass.SecondaryWeapon = EPGCODSecondaryWeapon::Pistol;
	MarksmanClass.Perk1 = EPGCODPerkSlot1::Scavenger;
	MarksmanClass.Perk2 = EPGCODPerkSlot2::ColdBlooded;
	MarksmanClass.Perk3 = EPGCODPerkSlot3::TacticalMask;
	MarksmanClass.Lethal = EPGCODLethalEquipment::Claymore;
	MarksmanClass.Tactical = EPGCODTacticalEquipment::Smoke;
	CreateClassPresets.Add(MarksmanClass);

	FPGCODCreateClassLoadout SupportClass;
	SupportClass.ClassName = TEXT("Support");
	SupportClass.PrimaryWeapon = EPGCODPrimaryWeapon::LMG;
	SupportClass.SecondaryWeapon = EPGCODSecondaryWeapon::Launcher;
	SupportClass.Perk1 = EPGCODPerkSlot1::FlakJacket;
	SupportClass.Perk2 = EPGCODPerkSlot2::Hardline;
	SupportClass.Perk3 = EPGCODPerkSlot3::TacticalMask;
	SupportClass.Lethal = EPGCODLethalEquipment::Frag;
	SupportClass.Tactical = EPGCODTacticalEquipment::Smoke;
	CreateClassPresets.Add(SupportClass);

	FPGCODCreateClassLoadout SniperClass;
	SniperClass.ClassName = TEXT("Sniper");
	SniperClass.PrimaryWeapon = EPGCODPrimaryWeapon::SniperRifle;
	SniperClass.SecondaryWeapon = EPGCODSecondaryWeapon::Pistol;
	SniperClass.Perk1 = EPGCODPerkSlot1::Scavenger;
	SniperClass.Perk2 = EPGCODPerkSlot2::ColdBlooded;
	SniperClass.Perk3 = EPGCODPerkSlot3::DeadSilence;
	SniperClass.Lethal = EPGCODLethalEquipment::Claymore;
	SniperClass.Tactical = EPGCODTacticalEquipment::Flashbang;
	CreateClassPresets.Add(SniperClass);

	ActiveCreateClassIndex = FMath::Clamp(ActiveCreateClassIndex, 0, CreateClassPresets.Num() - 1);
	CreateClassLoadout = CreateClassPresets.IsValidIndex(ActiveCreateClassIndex) ? CreateClassPresets[ActiveCreateClassIndex] : FPGCODCreateClassLoadout();

	// PG COD default create class presets built
}

void APGMultiplayerPlayerState::SetActiveCreateClassIndex(int32 NewClassIndex)
{
	if (CreateClassPresets.Num() <= 0)
	{
		BuildDefaultCreateClassPresets();
	}

	ActiveCreateClassIndex = FMath::Clamp(NewClassIndex, 0, FMath::Max(0, CreateClassPresets.Num() - 1));

	if (CreateClassPresets.IsValidIndex(ActiveCreateClassIndex))
	{
		CreateClassLoadout = CreateClassPresets[ActiveCreateClassIndex];
	}

	// PG COD active create class selected
}

int32 APGMultiplayerPlayerState::GetActiveCreateClassIndex() const
{
	return ActiveCreateClassIndex;
}

FPGCODCreateClassLoadout APGMultiplayerPlayerState::GetActiveCreateClassLoadout() const
{
	if (CreateClassPresets.IsValidIndex(ActiveCreateClassIndex))
	{
		return CreateClassPresets[ActiveCreateClassIndex];
	}

	return CreateClassLoadout;
}

TArray<FPGCODCreateClassLoadout> APGMultiplayerPlayerState::GetCreateClassPresets() const
{
	return CreateClassPresets;
}

TArray<FString> APGMultiplayerPlayerState::GetCreateClassNameList() const
{
	TArray<FString> Names;

	for (const FPGCODCreateClassLoadout& Preset : CreateClassPresets)
	{
		Names.Add(Preset.ClassName);
	}

	return Names;
}

void APGMultiplayerPlayerState::OnRep_CreateClassPresets(){}
void APGMultiplayerPlayerState::OnRep_ActiveCreateClassIndex(){}

// PG COD create class presets helpers
void APGMultiplayerPlayerState::SetCreateClassLoadout(const FPGCODCreateClassLoadout& NewLoadout)
{
	CreateClassLoadout = NewLoadout;

	if (CreateClassLoadout.ClassName.IsEmpty())
	{
		CreateClassLoadout.ClassName = TEXT("Custom Class");
	}

	// PG COD create class loadout replicated
}

FPGCODCreateClassLoadout APGMultiplayerPlayerState::GetCreateClassLoadout() const
{
	return CreateClassLoadout;
}

void APGMultiplayerPlayerState::ResetCreateClassLoadoutToDefault()
{
	CreateClassLoadout = FPGCODCreateClassLoadout();
	ActiveCreateClassIndex = 0;
	BuildDefaultCreateClassPresets();

	// PG COD create class loadout reset
}

FString APGMultiplayerPlayerState::GetCreateClassSummary() const
{
	return FString::Printf(
		TEXT("%s | Primary %d | Secondary %d | Perks %d/%d/%d"),
		*CreateClassLoadout.ClassName,
		static_cast<int32>(CreateClassLoadout.PrimaryWeapon),
		static_cast<int32>(CreateClassLoadout.SecondaryWeapon),
		static_cast<int32>(CreateClassLoadout.Perk1),
		static_cast<int32>(CreateClassLoadout.Perk2),
		static_cast<int32>(CreateClassLoadout.Perk3)
	);
}

void APGMultiplayerPlayerState::OnRep_CreateClassLoadout(){}

// PG COD create class PlayerState helpers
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

FString APGMultiplayerPlayerState::GetLoadoutRoleDescription() const
{
	switch (SelectedLoadout)
	{
	case EPGTDMLoadout::Assault:
		return TEXT("Assault - balanced rifleman");

	case EPGTDMLoadout::SMG:
		return TEXT("SMG - fast CQB pressure");

	case EPGTDMLoadout::Marksman:
		return TEXT("Marksman - precision lane holder");

	case EPGTDMLoadout::Support:
		return TEXT("Support - armored anchor");

	default:
		return TEXT("Unknown loadout");
	}
}

FString APGMultiplayerPlayerState::GetLoadoutStatSummary() const
{
	switch (SelectedLoadout)
	{
	case EPGTDMLoadout::Assault:
		return TEXT("HP 100 | Armor 25 | Speed 600");

	case EPGTDMLoadout::SMG:
		return TEXT("HP 90 | Armor 10 | Speed 665");

	case EPGTDMLoadout::Marksman:
		return TEXT("HP 100 | Armor 5 | Speed 565");

	case EPGTDMLoadout::Support:
		return TEXT("HP 115 | Armor 35 | Speed 535");

	default:
		return TEXT("HP ? | Armor ? | Speed ?");
	}
}

FString APGMultiplayerPlayerState::GetLoadoutGameplaySummary() const
{
	switch (SelectedLoadout)
	{
	case EPGTDMLoadout::Assault:
		return TEXT("balanced health, armor, and movement");

	case EPGTDMLoadout::SMG:
		return TEXT("fastest movement, lower survivability");

	case EPGTDMLoadout::Marksman:
		return TEXT("slower precision class with light armor");

	case EPGTDMLoadout::Support:
		return TEXT("highest survivability, slowest movement");

	default:
		return TEXT("unknown role");
	}
}

// PG TDM loadout identity summaries
void APGMultiplayerPlayerState::OnRep_SelectedLoadout(){}
void APGMultiplayerPlayerState::OnRep_CurrentKillStreak(){}
void APGMultiplayerPlayerState::OnRep_BestKillStreak(){}

void APGMultiplayerPlayerState::SetCombatState(float NewHealth, float NewMaxHealth, bool bNewAlive)
{
	ReplicatedMaxHealth = FMath::Max(1.0f, NewMaxHealth);
	ReplicatedHealth = FMath::Clamp(NewHealth, 0.0f, ReplicatedMaxHealth);
	bReplicatedAlive = bNewAlive;

	// PG PlayerState missing combat implementation fix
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

	// PG PlayerState missing respawn implementation fix
}
float APGMultiplayerPlayerState::GetReplicatedRespawnTimeRemaining() const
{
	return ReplicatedRespawnTimeRemaining;
}
