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
void APGTDMPlayerHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	// Package52D/54B Clean HUD:
	// Remove legacy UMG overlays every frame. The frozen "30 / 90" / "FRAG STAM" layer came from old UI.
	UWidgetLayoutLibrary::RemoveAllWidgets(this);

	APlayerController* PC = GetOwningPlayerController();
	APGCharacter* Character = PC ? Cast<APGCharacter>(PC->GetPawn()) : nullptr;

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

	const float CX = Canvas->SizeX * 0.5f;
	const float CY = Canvas->SizeY * 0.5f;

	const FString TopLine = TEXT("TEAM DEATHMATCH");
	float TopW = 0.0f;
	float TopH = 0.0f;
	GetTextSize(TopLine, TopW, TopH, SmallFont, 1.0f);
	DrawShadowTextLocal(TopLine, (Canvas->SizeX - TopW) * 0.5f, 18.0f, 1.0f, FColor::White, false);

	const FLinearColor CrosshairColor = FLinearColor(1.0f, 1.0f, 1.0f, 0.90f);
	DrawLine(CX - 9.0f, CY, CX - 3.0f, CY, CrosshairColor, 1.5f);
	DrawLine(CX + 3.0f, CY, CX + 9.0f, CY, CrosshairColor, 1.5f);
	DrawLine(CX, CY - 9.0f, CX, CY - 3.0f, CrosshairColor, 1.5f);
	DrawLine(CX, CY + 3.0f, CX, CY + 9.0f, CrosshairColor, 1.5f);

	const int32 Ammo = Character ? Character->GetHUDCurrentAmmo() : 0;
	const int32 Reserve = Character ? Character->GetHUDReserveAmmo() : 0;

	const int32 SlotNumber = Character ? Character->GetHUDWeaponSlotIndex() + 1 : 1;
	FString WeaponName = Character ? Character->GetHUDWeaponName() : TEXT("MP7");
	if (WeaponName.IsEmpty() || WeaponName.Contains(TEXT("Unnamed")))
	{
		WeaponName = TEXT("MP7");
	}

	// Package54B: prefer the configured COD Weapon Data Asset display/name for the current slot.
	WeaponName = PG54BGetHUDWeaponNameFromDataAsset(Character, SlotNumber, WeaponName);

	const FString FireMode = (Character && Character->IsHUDFireModeAuto()) ? TEXT("AUTO") : TEXT("SEMI");

	const FString WeaponLine = FString::Printf(TEXT("SLOT %d - %s [%s]"), SlotNumber, *WeaponName, *FireMode);
	const FString AmmoLine = FString::Printf(TEXT("%d / %d"), Ammo, Reserve);

	const float Right = Canvas->SizeX - 42.0f;
	const float BaseY = Canvas->SizeY - 92.0f;

	DrawShadowTextLocal(WeaponLine, Right, BaseY, 1.0f, FColor::White, true);
	DrawShadowTextLocal(AmmoLine, Right, BaseY + 30.0f, 1.65f, FColor::White, true);

	DrawShadowTextLocal(TEXT("GRAYWAR CLEAN HUD"), 32.0f, Canvas->SizeY - 52.0f, 0.85f, FColor::White, false);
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