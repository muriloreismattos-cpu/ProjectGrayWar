#include "PGTDMPlayerHUD.h"

#include "PGCharacter.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "UObject/UnrealType.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "UObject/SoftObjectPtr.h"
#include "InputCoreTypes.h"
#include "Containers/Map.h"
#include "Math/UnrealMathUtility.h"

namespace
{
	struct FPG56ScoreboardRow
	{
		FString Name;
		int32 Team = 0;
		int32 Score = 0;
		int32 Kills = 0;
		int32 Deaths = 0;
		bool bIsLocal = false;
	};

	struct FPG56KillfeedLine
	{
		FString Text;
		float TimeSeconds = 0.0f;
	};

	static TMap<TWeakObjectPtr<APlayerState>, float> GPG56KnownScores;
	static TArray<FPG56KillfeedLine> GPG56Killfeed;

	bool PG56ReadFloatProperty(const UObject* Object, std::initializer_list<const TCHAR*> Names, float& OutValue)
	{
		if (!Object)
		{
			return false;
		}

		for (const TCHAR* Name : Names)
		{
			if (!Name)
			{
				continue;
			}

			FProperty* Property = FindFProperty<FProperty>(Object->GetClass(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
			{
				OutValue = FloatProperty->GetPropertyValue_InContainer(Object);
				return true;
			}

			if (FDoubleProperty* DoubleProperty = CastField<FDoubleProperty>(Property))
			{
				OutValue = static_cast<float>(DoubleProperty->GetPropertyValue_InContainer(Object));
				return true;
			}

			if (FIntProperty* IntProperty = CastField<FIntProperty>(Property))
			{
				OutValue = static_cast<float>(IntProperty->GetPropertyValue_InContainer(Object));
				return true;
			}
		}

		return false;
	}

	int32 PG56ReadIntProperty(const UObject* Object, std::initializer_list<const TCHAR*> Names, int32 DefaultValue)
	{
		float Value = 0.0f;
		return PG56ReadFloatProperty(Object, Names, Value) ? FMath::RoundToInt(Value) : DefaultValue;
	}

	int32 PG56GetTeamId(const APlayerState* PlayerState)
	{
		if (!PlayerState)
		{
			return 0;
		}

		int32 Team = PG56ReadIntProperty(PlayerState, { TEXT("TeamId"), TEXT("TeamID"), TEXT("TeamIndex"), TEXT("TeamNumber"), TEXT("Team") }, -1);
		if (Team >= 0)
		{
			return Team;
		}

		// Fallback: stable split so the board still has two sides during prototype tests.
		return static_cast<int32>(GetTypeHash(PlayerState->GetPlayerName()) % 2u);
	}

	int32 PG56GetKills(const APlayerState* PlayerState)
	{
		if (!PlayerState)
		{
			return 0;
		}

		float Value = 0.0f;
		if (PG56ReadFloatProperty(PlayerState, { TEXT("Kills"), TEXT("KillCount"), TEXT("Eliminations"), TEXT("Score") }, Value))
		{
			return FMath::RoundToInt(Value);
		}

		return FMath::RoundToInt(PlayerState->GetScore());
	}

	int32 PG56GetDeaths(const APlayerState* PlayerState)
	{
		return PG56ReadIntProperty(PlayerState, { TEXT("Deaths"), TEXT("DeathCount"), TEXT("TimesDied") }, 0);
	}

	void PG56CollectScoreboardRows(const UWorld* World, const APlayerState* LocalPlayerState, TArray<FPG56ScoreboardRow>& OutRows, int32& OutTeam0Score, int32& OutTeam1Score)
	{
		OutRows.Reset();
		OutTeam0Score = 0;
		OutTeam1Score = 0;

		if (!World)
		{
			return;
		}

		const AGameStateBase* GameState = World->GetGameState();
		if (!GameState)
		{
			return;
		}

		bool bFoundExplicitScores = false;
		float ScoreA = 0.0f;
		float ScoreB = 0.0f;

		const bool bHasA = PG56ReadFloatProperty(GameState, { TEXT("TeamAScore"), TEXT("Team0Score"), TEXT("TeamOneScore"), TEXT("AlliesScore"), TEXT("BlueScore") }, ScoreA);
		const bool bHasB = PG56ReadFloatProperty(GameState, { TEXT("TeamBScore"), TEXT("Team1Score"), TEXT("TeamTwoScore"), TEXT("AxisScore"), TEXT("RedScore") }, ScoreB);

		if (bHasA && bHasB)
		{
			OutTeam0Score = FMath::RoundToInt(ScoreA);
			OutTeam1Score = FMath::RoundToInt(ScoreB);
			bFoundExplicitScores = true;
		}

		for (APlayerState* PlayerState : GameState->PlayerArray)
		{
			if (!PlayerState)
			{
				continue;
			}

			FPG56ScoreboardRow Row;
			Row.Name = PlayerState->GetPlayerName();
			if (Row.Name.IsEmpty())
			{
				Row.Name = TEXT("Player");
			}

			Row.Team = PG56GetTeamId(PlayerState);
			Row.Score = FMath::RoundToInt(PlayerState->GetScore());
			Row.Kills = PG56GetKills(PlayerState);
			Row.Deaths = PG56GetDeaths(PlayerState);
			Row.bIsLocal = (PlayerState == LocalPlayerState);
			OutRows.Add(Row);

			if (!bFoundExplicitScores)
			{
				if ((Row.Team % 2) == 0)
				{
					OutTeam0Score += Row.Score;
				}
				else
				{
					OutTeam1Score += Row.Score;
				}
			}
		}

		OutRows.Sort([](const FPG56ScoreboardRow& A, const FPG56ScoreboardRow& B)
		{
			if (A.Team != B.Team)
			{
				return A.Team < B.Team;
			}

			if (A.Score != B.Score)
			{
				return A.Score > B.Score;
			}

			return A.Name < B.Name;
		});
	}

	void PG56UpdateKillfeedFromScores(const UWorld* World)
	{
		if (!World)
		{
			return;
		}

		const AGameStateBase* GameState = World->GetGameState();
		if (!GameState)
		{
			return;
		}

		const float Now = World->GetTimeSeconds();

		for (APlayerState* PlayerState : GameState->PlayerArray)
		{
			if (!PlayerState)
			{
				continue;
			}

			const float CurrentScore = PlayerState->GetScore();

			if (!GPG56KnownScores.Contains(PlayerState))
			{
				GPG56KnownScores.Add(PlayerState, CurrentScore);
				continue;
			}

			float& PreviousScore = GPG56KnownScores.FindChecked(PlayerState);
			if (CurrentScore > PreviousScore + 0.1f)
			{
				FString Name = PlayerState->GetPlayerName();
				if (Name.IsEmpty())
				{
					Name = TEXT("Player");
				}

				FPG56KillfeedLine Line;
				Line.Text = FString::Printf(TEXT("%s  +1"), *Name);
				Line.TimeSeconds = Now;
				GPG56Killfeed.Insert(Line, 0);

				while (GPG56Killfeed.Num() > 5)
				{
					GPG56Killfeed.RemoveAt(GPG56Killfeed.Num() - 1);
				}
			}

			PreviousScore = CurrentScore;
		}

		for (int32 Index = GPG56Killfeed.Num() - 1; Index >= 0; --Index)
		{
			if (Now - GPG56Killfeed[Index].TimeSeconds > 6.0f)
			{
				GPG56Killfeed.RemoveAt(Index);
			}
		}
	}
}

namespace
{
	UObject* PG54BGetObjectAssetProperty(const UObject* Owner, std::initializer_list<const TCHAR*> PropertyNames)
	{
		if (!Owner)
		{
			return nullptr;
		}

		for (const TCHAR* Name : PropertyNames)
		{
			if (!Name)
			{
				continue;
			}

			FProperty* Property = FindFProperty<FProperty>(Owner->GetClass(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FObjectPropertyBase* ObjectProperty = CastField<FObjectPropertyBase>(Property))
			{
				return ObjectProperty->GetObjectPropertyValue_InContainer(Owner);
			}

			if (FSoftObjectProperty* SoftObjectProperty = CastField<FSoftObjectProperty>(Property))
			{
				const FSoftObjectPtr SoftObject = SoftObjectProperty->GetPropertyValue_InContainer(Owner);
				return SoftObject.LoadSynchronous();
			}
		}

		return nullptr;
	}

	FString PG54BReadStringFromObject(const UObject* Object, std::initializer_list<const TCHAR*> PropertyNames, const FString& DefaultValue)
	{
		if (!Object)
		{
			return DefaultValue;
		}

		for (const TCHAR* Name : PropertyNames)
		{
			FProperty* Property = FindFProperty<FProperty>(Object->GetClass(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FStrProperty* StringProperty = CastField<FStrProperty>(Property))
			{
				const FString Value = StringProperty->GetPropertyValue_InContainer(Object);
				if (!Value.IsEmpty())
				{
					return Value;
				}
			}

			if (FNameProperty* NameProperty = CastField<FNameProperty>(Property))
			{
				const FString Value = NameProperty->GetPropertyValue_InContainer(Object).ToString();
				if (!Value.IsEmpty() && Value != TEXT("None"))
				{
					return Value;
				}
			}

			if (FTextProperty* TextProperty = CastField<FTextProperty>(Property))
			{
				const FString Value = TextProperty->GetPropertyValue_InContainer(Object).ToString();
				if (!Value.IsEmpty())
				{
					return Value;
				}
			}
		}

		return DefaultValue;
	}

	FString PG54BCleanAssetName(const UObject* Asset)
	{
		if (!Asset)
		{
			return TEXT("");
		}

		FString Name = Asset->GetName();
		Name.RemoveFromStart(TEXT("DA_"));
		Name.RemoveFromStart(TEXT("BP_"));
		Name = Name.Replace(TEXT("_"), TEXT(" "));
		return Name;
	}

	FString PG54BGetHUDWeaponNameFromDataAsset(const APGCharacter* Character, int32 SlotNumber, const FString& FallbackName)
	{
		if (!Character)
		{
			return FallbackName;
		}

		UObject* WeaponAsset = nullptr;
		if (SlotNumber <= 1)
		{
			WeaponAsset = PG54BGetObjectAssetProperty(Character, { TEXT("PrimaryCODWeaponDataAsset"), TEXT("PrimaryWeaponDataAsset"), TEXT("PrimaryWeaponData") });
		}
		else
		{
			WeaponAsset = PG54BGetObjectAssetProperty(Character, { TEXT("SecondaryCODWeaponDataAsset"), TEXT("SecondaryWeaponDataAsset"), TEXT("SecondaryWeaponData") });
		}

		if (!WeaponAsset)
		{
			return FallbackName;
		}

		const FString AssetFallback = PG54BCleanAssetName(WeaponAsset);
		FString Name = PG54BReadStringFromObject(
			WeaponAsset,
			{ TEXT("WeaponName"), TEXT("DisplayName"), TEXT("Name"), TEXT("WeaponId"), TEXT("ItemName"), TEXT("Id") },
			AssetFallback
		);

		if (Name.IsEmpty() || Name.Contains(TEXT("Unnamed")))
		{
			Name = AssetFallback;
		}

		return Name.IsEmpty() ? FallbackName : Name;
	}
}
APGTDMPlayerHUD::APGTDMPlayerHUD()
{
	bDrawCleanHUD = true;
	bRemoveLegacyWidgetsOnBeginPlay = true;
	bAlwaysRemoveLegacyWidgets = true;
	FeedMessageLifetime = 6.0f;
	HUDTextScale = 1.0f;
	LegacyWidgetCleanupFramesRemaining = 0;
	MatchStatusText = TEXT("TEAM DEATHMATCH");
}


void APGTDMPlayerHUD::BeginPlay()
{
	Super::BeginPlay();

	if (bRemoveLegacyWidgetsOnBeginPlay)
	{
		// Run cleanup for a few frames because Pawn widgets may be created after HUD BeginPlay.
		LegacyWidgetCleanupFramesRemaining = 8;
	}
}

namespace
{
	constexpr int32 GPG57DefaultScoreLimit = 75;
	constexpr float GPG57DefaultMatchLengthSeconds = 600.0f;

	float PG57ReadFloatPropertyOrDefault(const UObject* Object, std::initializer_list<const TCHAR*> Names, float DefaultValue)
	{
		if (!Object)
		{
			return DefaultValue;
		}

		for (const TCHAR* Name : Names)
		{
			if (!Name)
			{
				continue;
			}

			FProperty* Property = FindFProperty<FProperty>(Object->GetClass(), FName(Name));
			if (!Property)
			{
				continue;
			}

			if (FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
			{
				return FloatProperty->GetPropertyValue_InContainer(Object);
			}

			if (FDoubleProperty* DoubleProperty = CastField<FDoubleProperty>(Property))
			{
				return static_cast<float>(DoubleProperty->GetPropertyValue_InContainer(Object));
			}

			if (FIntProperty* IntProperty = CastField<FIntProperty>(Property))
			{
				return static_cast<float>(IntProperty->GetPropertyValue_InContainer(Object));
			}
		}

		return DefaultValue;
	}

	int32 PG57ReadIntPropertyOrDefault(const UObject* Object, std::initializer_list<const TCHAR*> Names, int32 DefaultValue)
	{
		return FMath::RoundToInt(PG57ReadFloatPropertyOrDefault(Object, Names, static_cast<float>(DefaultValue)));
	}

	int32 PG57GetScoreLimit(const UWorld* World)
	{
		const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
		return PG57ReadIntPropertyOrDefault(GameState, { TEXT("ScoreLimit"), TEXT("TargetScore"), TEXT("KillLimit"), TEXT("WinningScore"), TEXT("TDMScoreLimit") }, GPG57DefaultScoreLimit);
	}

	float PG57GetMatchLengthSeconds(const UWorld* World)
	{
		const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
		return PG57ReadFloatPropertyOrDefault(GameState, { TEXT("MatchLengthSeconds"), TEXT("TimeLimitSeconds"), TEXT("RoundTimeSeconds"), TEXT("MatchTimeLimit"), TEXT("TimeLimit") }, GPG57DefaultMatchLengthSeconds);
	}

	float PG57GetElapsedSeconds(const UWorld* World)
	{
		if (!World)
		{
			return 0.0f;
		}

		const AGameStateBase* GameState = World->GetGameState();
		if (GameState)
		{
			const float ExplicitElapsed = PG57ReadFloatPropertyOrDefault(GameState, { TEXT("ElapsedTimeSeconds"), TEXT("MatchElapsedSeconds"), TEXT("RoundElapsedSeconds") }, -1.0f);
			if (ExplicitElapsed >= 0.0f)
			{
				return ExplicitElapsed;
			}

		}

		return World->GetTimeSeconds();
	}

	float PG57GetMatchTimeRemainingSeconds(const UWorld* World)
	{
		const float MatchLength = FMath::Max(1.0f, PG57GetMatchLengthSeconds(World));
		const float Elapsed = FMath::Max(0.0f, PG57GetElapsedSeconds(World));
		return FMath::Max(0.0f, MatchLength - Elapsed);
	}

	FString PG57FormatClock(float Seconds)
	{
		const int32 Total = FMath::Max(0, FMath::RoundToInt(Seconds));
		const int32 Minutes = Total / 60;
		const int32 Secs = Total % 60;
		return FString::Printf(TEXT("%02d:%02d"), Minutes, Secs);
	}

	int32 PG57GetLocalTeamFromRows(const TArray<FPG56ScoreboardRow>& Rows)
	{
		for (const FPG56ScoreboardRow& Row : Rows)
		{
			if (Row.bIsLocal)
			{
				return Row.Team % 2;
			}
		}

		return 0;
	}

	FString PG57GetOutcomeText(const TArray<FPG56ScoreboardRow>& Rows, int32 Team0Score, int32 Team1Score, int32 ScoreLimit, bool& bHasEnded)
	{
		bHasEnded = false;

		const bool bHitScoreLimit = Team0Score >= ScoreLimit || Team1Score >= ScoreLimit;
		if (!bHitScoreLimit)
		{
			return TEXT("");
		}

		bHasEnded = true;

		if (Team0Score == Team1Score)
		{
			return TEXT("DRAW");
		}

		const int32 LocalTeam = PG57GetLocalTeamFromRows(Rows);
		const int32 WinningTeam = Team0Score > Team1Score ? 0 : 1;
		return LocalTeam == WinningTeam ? TEXT("VICTORY") : TEXT("DEFEAT");
	}
}

namespace
{
	struct FPG58ScorePopupLine
	{
		FString Text;
		float TimeSeconds = 0.0f;
		float ScoreDelta = 0.0f;
	};

	static TWeakObjectPtr<APlayerState> GPG58TrackedLocalPlayerState;
	static float GPG58LastLocalScore = 0.0f;
	static int32 GPG58LastLocalKills = 0;
	static int32 GPG58LastLocalTeamScore = 0;
static int32 GPG58LocalStreak = 0;
	static float GPG58LastScoreEventTime = -1000.0f;
	static TArray<FPG58ScorePopupLine> GPG58ScorePopups;
void PG58UpdateLocalScoreEvents(const UWorld* World, const APlayerState* LocalPlayerState)
	{
		if (!World || !LocalPlayerState)
		{
			return;
		}

		const float Now = World->GetTimeSeconds();
		const float CurrentScore = LocalPlayerState->GetScore();
		const int32 CurrentKills = PG56GetKills(LocalPlayerState);

		TArray<FPG56ScoreboardRow> Rows;
		int32 Team0Score = 0;
		int32 Team1Score = 0;
		PG56CollectScoreboardRows(World, LocalPlayerState, Rows, Team0Score, Team1Score);

		int32 LocalTeam = 0;
		for (const FPG56ScoreboardRow& Row : Rows)
		{
			if (Row.bIsLocal)
			{
				LocalTeam = Row.Team % 2;
				break;
			}
		}

		const int32 CurrentLocalTeamScore = (LocalTeam == 0) ? Team0Score : Team1Score;

		if (GPG58TrackedLocalPlayerState.Get() != LocalPlayerState)
		{
			GPG58TrackedLocalPlayerState = const_cast<APlayerState*>(LocalPlayerState);
			GPG58LastLocalScore = CurrentScore;
			GPG58LastLocalKills = CurrentKills;
			GPG58LastLocalTeamScore = CurrentLocalTeamScore;
			GPG58LocalStreak = 0;
			GPG58LastScoreEventTime = -1000.0f;
			GPG58ScorePopups.Reset();

			UE_LOG(LogTemp, Warning, TEXT("Package58B armed local score popup tracker. Score=%.1f Kills=%d TeamScore=%d"), CurrentScore, CurrentKills, CurrentLocalTeamScore);
			return;
		}

		float ScoreDelta = CurrentScore - GPG58LastLocalScore;
		const int32 KillDelta = CurrentKills - GPG58LastLocalKills;
		const int32 TeamScoreDelta = CurrentLocalTeamScore - GPG58LastLocalTeamScore;

		bool bScoreEvent = false;
		FString PopupText;

		if (ScoreDelta > 0.1f)
		{
			bScoreEvent = true;
			PopupText = FString::Printf(TEXT("+%d"), FMath::Max(1, FMath::RoundToInt(ScoreDelta)));
		}
		else if (KillDelta > 0)
		{
			bScoreEvent = true;
			ScoreDelta = static_cast<float>(KillDelta * 100);
			PopupText = FString::Printf(TEXT("+%d"), FMath::RoundToInt(ScoreDelta));
		}
		else if (TeamScoreDelta > 0)
		{
			// Fallback: some prototype modes increase team score but not local PlayerState score.
			// This still gives visible feedback so we know the HUD event layer is working.
			bScoreEvent = true;
			ScoreDelta = static_cast<float>(TeamScoreDelta * 100);
			PopupText = FString::Printf(TEXT("+%d"), FMath::RoundToInt(ScoreDelta));
		}

		if (bScoreEvent)
		{
			if (Now - GPG58LastScoreEventTime > 8.0f)
			{
				GPG58LocalStreak = 0;
			}

			GPG58LocalStreak++;
			GPG58LastScoreEventTime = Now;

			FPG58ScorePopupLine Popup;
			Popup.Text = PopupText.IsEmpty() ? TEXT("+100") : PopupText;
			Popup.TimeSeconds = Now;
			Popup.ScoreDelta = ScoreDelta;
			GPG58ScorePopups.Insert(Popup, 0);

			if (GPG58LocalStreak >= 2)
			{
				FPG58ScorePopupLine StreakPopup;
				StreakPopup.Text = FString::Printf(TEXT("%d STREAK"), GPG58LocalStreak);
				StreakPopup.TimeSeconds = Now;
				StreakPopup.ScoreDelta = 0.0f;
				GPG58ScorePopups.Insert(StreakPopup, 0);
			}

			while (GPG58ScorePopups.Num() > 5)
			{
				GPG58ScorePopups.RemoveAt(GPG58ScorePopups.Num() - 1);
			}

			UE_LOG(LogTemp, Warning, TEXT("Package58B score popup fired. ScoreDelta=%.1f KillDelta=%d TeamScoreDelta=%d Text=%s"), ScoreDelta, KillDelta, TeamScoreDelta, *PopupText);
		}
		else if (CurrentScore < GPG58LastLocalScore - 0.1f || CurrentKills < GPG58LastLocalKills)
		{
			GPG58LocalStreak = 0;
			GPG58ScorePopups.Reset();
		}

		GPG58LastLocalScore = CurrentScore;
		GPG58LastLocalKills = CurrentKills;
		GPG58LastLocalTeamScore = CurrentLocalTeamScore;

		for (int32 Index = GPG58ScorePopups.Num() - 1; Index >= 0; --Index)
		{
			if (Now - GPG58ScorePopups[Index].TimeSeconds > 3.0f)
			{
				GPG58ScorePopups.RemoveAt(Index);
			}
		}
	}


	float PG58GetPopupAlpha(const UWorld* World, const FPG58ScorePopupLine& Popup)
	{
		if (!World)
		{
			return 0.0f;
		}

		const float Age = World->GetTimeSeconds() - Popup.TimeSeconds;
		if (Age < 0.0f || Age > 3.0f)
		{
			return 0.0f;
		}

		if (Age < 0.20f)
		{
			return FMath::Clamp(Age / 0.20f, 0.0f, 1.0f);
		}

		if (Age > 2.20f)
		{
			return FMath::Clamp(1.0f - ((Age - 2.20f) / 0.80f), 0.0f, 1.0f);
		}

		return 1.0f;
	}

	float PG58GetPopupYOffset(const UWorld* World, const FPG58ScorePopupLine& Popup)
	{
		if (!World)
		{
			return 0.0f;
		}

		const float Age = FMath::Max(0.0f, World->GetTimeSeconds() - Popup.TimeSeconds);
		return -Age * 18.0f;
	}
}

namespace
{
	static TWeakObjectPtr<APGCharacter> GPG59TrackedCharacterForPopup;
	static int32 GPG59LastScore = 0;
	static int32 GPG59LastKills = 0;
	static float GPG59LastScoreEventTime = -1000.0f;
	static int32 GPG59Streak = 0;

	void PG59UpdateCharacterScoreEvents(const UWorld* World, APGCharacter* Character)
	{
		if (!World || !Character)
		{
			return;
		}

		const int32 CurrentScore = Character->GetHUDCombatScore();
		const int32 CurrentKills = Character->GetHUDCombatKills();
		const float Now = World->GetTimeSeconds();

		if (GPG59TrackedCharacterForPopup.Get() != Character)
		{
			GPG59TrackedCharacterForPopup = Character;
			GPG59LastScore = CurrentScore;
			GPG59LastKills = CurrentKills;
			GPG59LastScoreEventTime = -1000.0f;
			GPG59Streak = 0;
			UE_LOG(LogTemp, Warning, TEXT("Package59 HUD tracker armed | Score=%d Kills=%d"), CurrentScore, CurrentKills);
			return;
		}

		const int32 ScoreDelta = CurrentScore - GPG59LastScore;
		const int32 KillDelta = CurrentKills - GPG59LastKills;

		if (ScoreDelta > 0 || KillDelta > 0)
		{
			if (Now - GPG59LastScoreEventTime > 8.0f)
			{
				GPG59Streak = 0;
			}

			GPG59Streak++;
			GPG59LastScoreEventTime = Now;

			FPG58ScorePopupLine Popup;
			Popup.Text = FString::Printf(TEXT("+%d"), ScoreDelta > 0 ? ScoreDelta : 100);
			Popup.TimeSeconds = Now;
			Popup.ScoreDelta = static_cast<float>(ScoreDelta > 0 ? ScoreDelta : 100);
			GPG58ScorePopups.Insert(Popup, 0);

			if (GPG59Streak >= 2)
			{
				FPG58ScorePopupLine StreakPopup;
				StreakPopup.Text = FString::Printf(TEXT("%d STREAK"), GPG59Streak);
				StreakPopup.TimeSeconds = Now;
				StreakPopup.ScoreDelta = 0.0f;
				GPG58ScorePopups.Insert(StreakPopup, 0);
			}

			while (GPG58ScorePopups.Num() > 5)
			{
				GPG58ScorePopups.RemoveAt(GPG58ScorePopups.Num() - 1);
			}

			UE_LOG(LogTemp, Warning, TEXT("Package59 popup fired | ScoreDelta=%d KillDelta=%d"), ScoreDelta, KillDelta);
		}
		else if (CurrentScore < GPG59LastScore || CurrentKills < GPG59LastKills)
		{
			GPG59Streak = 0;
		}

		GPG59LastScore = CurrentScore;
		GPG59LastKills = CurrentKills;
	}
}

void APGTDMPlayerHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	// Clean HUD: keep legacy UMG overlays away.
	UWidgetLayoutLibrary::RemoveAllWidgets(this);

	APlayerController* PC = GetOwningPlayerController();
	APGCharacter* Character = PC ? Cast<APGCharacter>(PC->GetPawn()) : nullptr;
	APlayerState* LocalPlayerState = PC ? PC->PlayerState : nullptr;

	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : nullptr;

	auto DrawShadowTextLocal = [this, SmallFont](const FString& Text, float X, float Y, float Scale, const FColor& Color, bool bRightAlign)
	{
		if (Text.IsEmpty())
		{
			return;
		}

		float TextWidth = 0.0f;
		float TextHeight = 0.0f;
		GetTextSize(Text, TextWidth, TextHeight, SmallFont, Scale);

		if (bRightAlign)
		{
			X -= TextWidth;
		}

		DrawText(Text, FColor(0, 0, 0, 230), X + 1.5f, Y + 1.5f, SmallFont, Scale, false);
		DrawText(Text, Color, X, Y, SmallFont, Scale, false);
	};

	auto DrawShadowTextAlphaLocal = [this, SmallFont](const FString& Text, float X, float Y, float Scale, float Alpha, bool bCenter)
	{
		if (Text.IsEmpty() || Alpha <= 0.01f)
		{
			return;
		}

		float TextWidth = 0.0f;
		float TextHeight = 0.0f;
		GetTextSize(Text, TextWidth, TextHeight, SmallFont, Scale);

		if (bCenter)
		{
			X -= TextWidth * 0.5f;
		}

		const uint8 A = static_cast<uint8>(FMath::Clamp(Alpha, 0.0f, 1.0f) * 255.0f);
		DrawText(Text, FColor(0, 0, 0, A), X + 1.5f, Y + 1.5f, SmallFont, Scale, false);
		DrawText(Text, FColor(255, 255, 255, A), X, Y, SmallFont, Scale, false);
	};

	const float CX = Canvas->SizeX * 0.5f;
	const float CY = Canvas->SizeY * 0.5f;

	TArray<FPG56ScoreboardRow> ScoreRows;
	int32 Team0Score = 0;
	int32 Team1Score = 0;
	PG56CollectScoreboardRows(GetWorld(), LocalPlayerState, ScoreRows, Team0Score, Team1Score);
	PG56UpdateKillfeedFromScores(GetWorld());
	PG59UpdateCharacterScoreEvents(GetWorld(), Character);

	const int32 ScoreLimit = PG57GetScoreLimit(GetWorld());
	const float TimeRemaining = PG57GetMatchTimeRemainingSeconds(GetWorld());

	// Top compact TDM score + match timer.
	const FString TopLine = FString::Printf(TEXT("TEAM DEATHMATCH   %02d  -  %02d     %s     LIMIT %d"), Team0Score, Team1Score, *PG57FormatClock(TimeRemaining), ScoreLimit);
	float TopW = 0.0f;
	float TopH = 0.0f;
	GetTextSize(TopLine, TopW, TopH, SmallFont, 1.0f);
	DrawShadowTextLocal(TopLine, (Canvas->SizeX - TopW) * 0.5f, 18.0f, 1.0f, FColor::White, false);

	// Minimal crosshair.
	const FLinearColor CrosshairColor = FLinearColor(1.0f, 1.0f, 1.0f, 0.90f);
	DrawLine(CX - 9.0f, CY, CX - 3.0f, CY, CrosshairColor, 1.5f);
	DrawLine(CX + 3.0f, CY, CX + 9.0f, CY, CrosshairColor, 1.5f);
	DrawLine(CX, CY - 9.0f, CX, CY - 3.0f, CrosshairColor, 1.5f);
	DrawLine(CX, CY + 3.0f, CX, CY + 9.0f, CrosshairColor, 1.5f);


	// Package59 restored Canvas hitmarker.
	if (Character)
	{
		const float HitAlpha = Character->GetHUDHitMarkerAlpha();
		if (HitAlpha > 0.01f)
		{
			const float Gap = Character->IsHUDHitMarkerKill() ? 8.0f : 6.0f;
			const float Len = Character->IsHUDHitMarkerKill() ? 15.0f : 11.0f;
			const float Thickness = Character->IsHUDHitMarkerKill() ? 2.2f : 1.7f;
			const FLinearColor HMColor(1.0f, 1.0f, 1.0f, HitAlpha);

			DrawLine(CX - Gap - Len, CY - Gap - Len, CX - Gap, CY - Gap, HMColor, Thickness);
			DrawLine(CX + Gap, CY - Gap, CX + Gap + Len, CY - Gap - Len, HMColor, Thickness);
			DrawLine(CX - Gap - Len, CY + Gap + Len, CX - Gap, CY + Gap, HMColor, Thickness);
			DrawLine(CX + Gap, CY + Gap, CX + Gap + Len, CY + Gap + Len, HMColor, Thickness);

			if (Character->IsHUDHitMarkerHeadshot())
			{
				DrawShadowTextAlphaLocal(TEXT("HEADSHOT"), CX, CY + 28.0f, 0.75f, HitAlpha, true);
			}
			else if (Character->IsHUDHitMarkerKill())
			{
				DrawShadowTextAlphaLocal(TEXT("KILL"), CX, CY + 28.0f, 0.75f, HitAlpha, true);
			}
		}
	}
	// Package58 score popup/streak feedback.
	float PopupY = CY - 78.0f;
	for (int32 Index = 0; Index < GPG58ScorePopups.Num(); ++Index)
	{
		const FPG58ScorePopupLine& Popup = GPG58ScorePopups[Index];
		const float Alpha = PG58GetPopupAlpha(GetWorld(), Popup);
		const float YOffset = PG58GetPopupYOffset(GetWorld(), Popup);
		const float Scale = Popup.Text.Contains(TEXT("STREAK")) ? 1.12f : 1.35f;
		DrawShadowTextAlphaLocal(Popup.Text, CX, PopupY + YOffset + static_cast<float>(Index) * 26.0f, Scale, Alpha, true);
	}

	// Ammo/weapon block.
	const int32 Ammo = Character ? Character->GetHUDCurrentAmmo() : 0;
	const int32 Reserve = Character ? Character->GetHUDReserveAmmo() : 0;

	const int32 SlotNumber = Character ? Character->GetHUDWeaponSlotIndex() + 1 : 1;
	FString WeaponName = Character ? Character->GetHUDWeaponName() : TEXT("MP7");
	if (WeaponName.IsEmpty() || WeaponName.Contains(TEXT("Unnamed")))
	{
		WeaponName = TEXT("MP7");
	}

	WeaponName = PG54BGetHUDWeaponNameFromDataAsset(Character, SlotNumber, WeaponName);

	const FString FireMode = (Character && Character->IsHUDFireModeAuto()) ? TEXT("AUTO") : TEXT("SEMI");

	const FString WeaponLine = FString::Printf(TEXT("SLOT %d - %s [%s]"), SlotNumber, *WeaponName, *FireMode);
	const FString AmmoLine = FString::Printf(TEXT("%d / %d"), Ammo, Reserve);

	const float Right = Canvas->SizeX - 42.0f;
	const float BaseY = Canvas->SizeY - 92.0f;

	DrawShadowTextLocal(WeaponLine, Right, BaseY, 1.0f, FColor::White, true);
	DrawShadowTextLocal(AmmoLine, Right, BaseY + 30.0f, 1.65f, FColor::White, true);

	// Local combat stats.
	int32 LocalKills = 0;
	int32 LocalDeaths = 0;
	int32 LocalScore = 0;

	if (Character)
	{
		LocalKills = Character->GetHUDCombatKills();
		LocalDeaths = Character->GetHUDCombatDeaths();
		LocalScore = Character->GetHUDCombatScore();
	}
	else if (Character)
	{
		LocalKills = Character->GetHUDCombatKills();
		LocalDeaths = Character->GetHUDCombatDeaths();
		LocalScore = Character->GetHUDCombatScore();
	}
	else if (LocalPlayerState)
	{
		LocalKills = PG56GetKills(LocalPlayerState);
		LocalDeaths = PG56GetDeaths(LocalPlayerState);
		LocalScore = FMath::RoundToInt(LocalPlayerState->GetScore());
	}

	DrawShadowTextLocal(TEXT("GRAYWAR CLEAN HUD"), 32.0f, Canvas->SizeY - 74.0f, 0.85f, FColor::White, false);
	DrawShadowTextLocal(FString::Printf(TEXT("K %d   D %d   SCORE %d"), LocalKills, LocalDeaths, LocalScore), 32.0f, Canvas->SizeY - 50.0f, 0.85f, FColor::White, false);

	// Killfeed, top-right.
	const float FeedX = Canvas->SizeX - 44.0f;
	float FeedY = 76.0f;
	for (const FPG56KillfeedLine& Line : GPG56Killfeed)
	{
		DrawShadowTextLocal(Line.Text, FeedX, FeedY, 0.9f, FColor::White, true);
		FeedY += 22.0f;
	}

	// Match point and victory banner. Visual only for now; real match flow comes later.
	const int32 LeadingScore = FMath::Max(Team0Score, Team1Score);
	bool bHasEnded = false;
	const FString OutcomeText = PG57GetOutcomeText(ScoreRows, Team0Score, Team1Score, ScoreLimit, bHasEnded);

	if (bHasEnded)
	{
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.62f), 0.0f, CY - 92.0f, Canvas->SizeX, 184.0f);

		float OutcomeW = 0.0f;
		float OutcomeH = 0.0f;
		GetTextSize(OutcomeText, OutcomeW, OutcomeH, SmallFont, 2.25f);
		DrawShadowTextLocal(OutcomeText, (Canvas->SizeX - OutcomeW) * 0.5f, CY - 54.0f, 2.25f, FColor::White, false);

		const FString SubLine = FString::Printf(TEXT("FINAL SCORE   %02d - %02d"), Team0Score, Team1Score);
		float SubW = 0.0f;
		float SubH = 0.0f;
		GetTextSize(SubLine, SubW, SubH, SmallFont, 1.05f);
		DrawShadowTextLocal(SubLine, (Canvas->SizeX - SubW) * 0.5f, CY + 22.0f, 1.05f, FColor::White, false);
	}
	else if (LeadingScore >= FMath::Max(1, ScoreLimit - 5))
	{
		const FString MatchPoint = TEXT("MATCH POINT");
		float MPW = 0.0f;
		float MPH = 0.0f;
		GetTextSize(MatchPoint, MPW, MPH, SmallFont, 1.1f);
		DrawShadowTextLocal(MatchPoint, (Canvas->SizeX - MPW) * 0.5f, 48.0f, 1.1f, FColor::White, false);
	}

	// Hold TAB scoreboard.
	const bool bShowScoreboard = PC && PC->IsInputKeyDown(EKeys::Tab);
	if (bShowScoreboard)
	{
		const float PanelW = FMath::Min(760.0f, Canvas->SizeX - 120.0f);
		const float PanelH = FMath::Min(520.0f, Canvas->SizeY - 150.0f);
		const float PanelX = (Canvas->SizeX - PanelW) * 0.5f;
		const float PanelY = 92.0f;

		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.72f), PanelX, PanelY, PanelW, PanelH);
		DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.10f), PanelX, PanelY, PanelW, 34.0f);

		DrawShadowTextLocal(TEXT("SCOREBOARD"), PanelX + 20.0f, PanelY + 9.0f, 1.0f, FColor::White, false);
		DrawShadowTextLocal(FString::Printf(TEXT("TEAM 0  %02d     TEAM 1  %02d     %s"), Team0Score, Team1Score, *PG57FormatClock(TimeRemaining)), PanelX + PanelW - 20.0f, PanelY + 9.0f, 1.0f, FColor::White, true);

		float RowY = PanelY + 52.0f;
		DrawShadowTextLocal(TEXT("PLAYER"), PanelX + 24.0f, RowY, 0.85f, FColor::White, false);
		DrawShadowTextLocal(TEXT("TEAM"), PanelX + PanelW - 280.0f, RowY, 0.85f, FColor::White, false);
		DrawShadowTextLocal(TEXT("K"), PanelX + PanelW - 170.0f, RowY, 0.85f, FColor::White, false);
		DrawShadowTextLocal(TEXT("D"), PanelX + PanelW - 110.0f, RowY, 0.85f, FColor::White, false);
		DrawShadowTextLocal(TEXT("SCORE"), PanelX + PanelW - 58.0f, RowY, 0.85f, FColor::White, true);

		RowY += 24.0f;

		const int32 MaxRows = FMath::Min(14, ScoreRows.Num());
		for (int32 Index = 0; Index < MaxRows; ++Index)
		{
			const FPG56ScoreboardRow& Row = ScoreRows[Index];

			if (Row.bIsLocal)
			{
				DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.08f), PanelX + 14.0f, RowY - 2.0f, PanelW - 28.0f, 23.0f);
			}

			const FString PlayerName = Row.bIsLocal ? FString::Printf(TEXT("> %s"), *Row.Name) : Row.Name;
			DrawShadowTextLocal(PlayerName, PanelX + 24.0f, RowY, 0.9f, FColor::White, false);
			DrawShadowTextLocal(FString::Printf(TEXT("%d"), Row.Team), PanelX + PanelW - 270.0f, RowY, 0.9f, FColor::White, false);
			DrawShadowTextLocal(FString::Printf(TEXT("%d"), Row.Kills), PanelX + PanelW - 166.0f, RowY, 0.9f, FColor::White, false);
			DrawShadowTextLocal(FString::Printf(TEXT("%d"), Row.Deaths), PanelX + PanelW - 106.0f, RowY, 0.9f, FColor::White, false);
			DrawShadowTextLocal(FString::Printf(TEXT("%d"), Row.Score), PanelX + PanelW - 58.0f, RowY, 0.9f, FColor::White, true);

			RowY += 26.0f;
		}

		DrawShadowTextLocal(FString::Printf(TEXT("LIMIT %d   HOLD TAB"), ScoreLimit), PanelX + PanelW - 20.0f, PanelY + PanelH - 30.0f, 0.75f, FColor::White, true);
	}
}














APGCharacter* APGTDMPlayerHUD::GetOwningPGCharacter() const
{
	if (APlayerController* PC = GetOwningPlayerController())
	{
		return Cast<APGCharacter>(PC->GetPawn());
	}

	return nullptr;
}

void APGTDMPlayerHUD::AddEventFeedMessage(const FString& Message)
{
	if (Message.IsEmpty())
	{
		return;
	}

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

	FPGTDMHudFeedMessage NewMessage;
	NewMessage.Message = Message;
	NewMessage.ExpireTime = Now + FeedMessageLifetime;

	FeedMessages.Insert(NewMessage, 0);

	constexpr int32 MaxFeedMessages = 6;
	while (FeedMessages.Num() > MaxFeedMessages)
	{
		FeedMessages.RemoveAt(FeedMessages.Num() - 1);
	}
}

void APGTDMPlayerHUD::AddEventFeedEntry(const FString& Message)
{
	AddEventFeedMessage(Message);
}

void APGTDMPlayerHUD::AddTDMEventMessage(const FString& Message)
{
	AddEventFeedMessage(Message);
}

void APGTDMPlayerHUD::AddKillFeedMessage(const FString& Killer, const FString& Victim)
{
	AddEventFeedMessage(FString::Printf(TEXT("%s eliminated %s"), *Killer, *Victim));
}

void APGTDMPlayerHUD::AddKillFeedMessageText(const FString& Message)
{
	AddEventFeedMessage(Message);
}

void APGTDMPlayerHUD::ShowMatchWarning(const FString& Message)
{
	MatchStatusText = Message.IsEmpty() ? TEXT("TEAM DEATHMATCH") : Message;
	AddEventFeedMessage(MatchStatusText);
}

void APGTDMPlayerHUD::SetMatchStatusText(const FString& Message)
{
	MatchStatusText = Message.IsEmpty() ? TEXT("TEAM DEATHMATCH") : Message;
}

int32 APGTDMPlayerHUD::ReadIntPropertyByNames(const UObject* Object, const TCHAR* const* Names, int32 Count, int32 DefaultValue)
{
	if (!Object)
	{
		return DefaultValue;
	}

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FName PropertyName(Names[Index]);

		if (const FIntProperty* IntProperty = FindFProperty<FIntProperty>(Object->GetClass(), PropertyName))
		{
			return IntProperty->GetPropertyValue_InContainer(Object);
		}

		if (const FFloatProperty* FloatProperty = FindFProperty<FFloatProperty>(Object->GetClass(), PropertyName))
		{
			return FMath::RoundToInt(FloatProperty->GetPropertyValue_InContainer(Object));
		}
	}

	return DefaultValue;
}

float APGTDMPlayerHUD::ReadFloatPropertyByNames(const UObject* Object, const TCHAR* const* Names, int32 Count, float DefaultValue)
{
	if (!Object)
	{
		return DefaultValue;
	}

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FName PropertyName(Names[Index]);

		if (const FFloatProperty* FloatProperty = FindFProperty<FFloatProperty>(Object->GetClass(), PropertyName))
		{
			return FloatProperty->GetPropertyValue_InContainer(Object);
		}

		if (const FIntProperty* IntProperty = FindFProperty<FIntProperty>(Object->GetClass(), PropertyName))
		{
			return static_cast<float>(IntProperty->GetPropertyValue_InContainer(Object));
		}
	}

	return DefaultValue;
}

void APGTDMPlayerHUD::DrawShadowText(const FString& Text, float X, float Y, float Scale, const FColor& Color, bool bRightAlign)
{
	if (Text.IsEmpty())
	{
		return;
	}

	UFont* Font = GEngine ? GEngine->GetSmallFont() : nullptr;

	float TextWidth = 0.0f;
	float TextHeight = 0.0f;
	GetTextSize(Text, TextWidth, TextHeight, Font, Scale);

	if (bRightAlign)
	{
		X -= TextWidth;
	}

	DrawText(Text, FColor(0, 0, 0, 220), X + 1.0f, Y + 1.0f, Font, Scale, false);
	DrawText(Text, Color, X, Y, Font, Scale, false);
}

void APGTDMPlayerHUD::DrawCleanCrosshair()
{
	const float CX = Canvas->SizeX * 0.5f;
	const float CY = Canvas->SizeY * 0.5f;

	const FLinearColor CrosshairColor = FLinearColor(1.0f, 1.0f, 1.0f, 0.85f);

	DrawLine(CX - 9.0f, CY, CX - 3.0f, CY, CrosshairColor, 1.5f);
	DrawLine(CX + 3.0f, CY, CX + 9.0f, CY, CrosshairColor, 1.5f);
	DrawLine(CX, CY - 9.0f, CX, CY - 3.0f, CrosshairColor, 1.5f);
	DrawLine(CX, CY + 3.0f, CX, CY + 9.0f, CrosshairColor, 1.5f);
}

void APGTDMPlayerHUD::DrawTopMatchBar()
{
	AGameStateBase* GameState = GetWorld() ? GetWorld()->GetGameState<AGameStateBase>() : nullptr;

	const TCHAR* TeamOneNames[] = { TEXT("TeamOneScore"), TEXT("Team1Score"), TEXT("TeamAScore"), TEXT("BlueTeamScore"), TEXT("AlliesScore") };
	const TCHAR* TeamTwoNames[] = { TEXT("TeamTwoScore"), TEXT("Team2Score"), TEXT("TeamBScore"), TEXT("RedTeamScore"), TEXT("AxisScore") };
	const TCHAR* RemainingNames[] = { TEXT("MatchTimeRemaining"), TEXT("RemainingMatchTime"), TEXT("RemainingTime"), TEXT("TimeRemaining") };

	const int32 TeamOneScore = ReadIntPropertyByNames(GameState, TeamOneNames, UE_ARRAY_COUNT(TeamOneNames), 0);
	const int32 TeamTwoScore = ReadIntPropertyByNames(GameState, TeamTwoNames, UE_ARRAY_COUNT(TeamTwoNames), 0);
	const float TimeRemaining = ReadFloatPropertyByNames(GameState, RemainingNames, UE_ARRAY_COUNT(RemainingNames), -1.0f);

	FString TimeText = TEXT("--:--");
	if (TimeRemaining >= 0.0f)
	{
		const int32 TotalSeconds = FMath::Max(0, FMath::RoundToInt(TimeRemaining));
		TimeText = FString::Printf(TEXT("%02d:%02d"), TotalSeconds / 60, TotalSeconds % 60);
	}

	const FString Title = MatchStatusText.IsEmpty() ? TEXT("TEAM DEATHMATCH") : MatchStatusText;
	const FString TopLine = FString::Printf(TEXT("%s   %d  -  %d   %s"), *Title, TeamOneScore, TeamTwoScore, *TimeText);

	float TextWidth = 0.0f;
	float TextHeight = 0.0f;
	UFont* Font = GEngine ? GEngine->GetSmallFont() : nullptr;
	GetTextSize(TopLine, TextWidth, TextHeight, Font, HUDTextScale);

	DrawShadowText(TopLine, (Canvas->SizeX - TextWidth) * 0.5f, 18.0f, HUDTextScale, FColor::White, false);
}

void APGTDMPlayerHUD::DrawBottomLeftStatus(APGCharacter* Character)
{
	APlayerController* PC = GetOwningPlayerController();
	APlayerState* PlayerState = PC ? PC->PlayerState : nullptr;

	const TCHAR* KillsNames[] = { TEXT("Kills"), TEXT("KillCount"), TEXT("PlayerKills") };
	const TCHAR* DeathsNames[] = { TEXT("Deaths"), TEXT("DeathCount"), TEXT("PlayerDeaths") };
	const TCHAR* HealthNames[] = { TEXT("CurrentHealth"), TEXT("Health") };
	const TCHAR* MaxHealthNames[] = { TEXT("MaxHealth"), TEXT("MaximumHealth") };

	const int32 Kills = ReadIntPropertyByNames(PlayerState, KillsNames, UE_ARRAY_COUNT(KillsNames), 0);
	const int32 Deaths = ReadIntPropertyByNames(PlayerState, DeathsNames, UE_ARRAY_COUNT(DeathsNames), 0);

	const float Health = ReadFloatPropertyByNames(Character, HealthNames, UE_ARRAY_COUNT(HealthNames), -1.0f);
	const float MaxHealth = ReadFloatPropertyByNames(Character, MaxHealthNames, UE_ARRAY_COUNT(MaxHealthNames), -1.0f);

	float X = 32.0f;
	float Y = Canvas->SizeY - 88.0f;

	DrawShadowText(FString::Printf(TEXT("KILLS %d   DEATHS %d"), Kills, Deaths), X, Y, HUDTextScale, FColor::White, false);
	Y += 22.0f;

	if (Health >= 0.0f)
	{
		if (MaxHealth > 0.0f)
		{
			DrawShadowText(FString::Printf(TEXT("HEALTH %.0f / %.0f"), Health, MaxHealth), X, Y, HUDTextScale, FColor::White, false);
		}
		else
		{
			DrawShadowText(FString::Printf(TEXT("HEALTH %.0f"), Health), X, Y, HUDTextScale, FColor::White, false);
		}
	}
	else
	{
		DrawShadowText(TEXT("HEALTH --"), X, Y, HUDTextScale, FColor::White, false);
	}
}

void APGTDMPlayerHUD::DrawBottomRightWeapon(APGCharacter* Character)
{
	const int32 Ammo = Character ? Character->GetHUDCurrentAmmo() : 0;
	const int32 Reserve = Character ? Character->GetHUDReserveAmmo() : 0;
	const FString WeaponName = Character ? Character->GetHUDWeaponName() : TEXT("WEAPON");
	const int32 SlotNumber = Character ? Character->GetHUDWeaponSlotIndex() + 1 : 1;
	const FString FireMode = (Character && Character->IsHUDFireModeAuto()) ? TEXT("AUTO") : TEXT("SEMI");

	const FString WeaponLine = FString::Printf(TEXT("SLOT %d - %s [%s]"), SlotNumber, *WeaponName, *FireMode);
	const FString AmmoLine = FString::Printf(TEXT("%d / %d"), Ammo, Reserve);

	const float Right = Canvas->SizeX - 36.0f;
	const float BaseY = Canvas->SizeY - 92.0f;

	DrawShadowText(WeaponLine, Right, BaseY, HUDTextScale, FColor::White, true);
	DrawShadowText(AmmoLine, Right, BaseY + 30.0f, HUDTextScale * 1.65f, FColor::White, true);
}

void APGTDMPlayerHUD::DrawEventFeed()
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

	for (int32 Index = FeedMessages.Num() - 1; Index >= 0; --Index)
	{
		if (FeedMessages[Index].ExpireTime <= Now)
		{
			FeedMessages.RemoveAt(Index);
		}
	}

	const float X = Canvas->SizeX - 360.0f;
	float Y = 86.0f;

	for (const FPGTDMHudFeedMessage& Message : FeedMessages)
	{
		DrawShadowText(Message.Message, X, Y, HUDTextScale * 0.9f, FColor::White, false);
		Y += 22.0f;
	}
}