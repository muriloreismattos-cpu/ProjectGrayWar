#include "PGTDMPlayerHUD.h"



#include "PGCharacter.h"
#include "Camera/CameraComponent.h"
#include <initializer_list>
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "InputCoreTypes.h"
#include "UObject/SoftObjectPtr.h"
#include "UObject/UnrealType.h"

namespace
{
	struct FPG65HudSnapshot
	{
		float Health = 100.0f;
		float MaxHealth = 100.0f;
		float Armor = 0.0f;
		float MaxArmor = 100.0f;

		int32 Ammo = 0;
		int32 ReserveAmmo = 0;
		int32 WeaponSlot = 1;
		FString WeaponName = TEXT("GW WEAPON");
		FString FireMode = TEXT("AUTO");

		int32 Kills = 0;
		int32 Deaths = 0;
		int32 Score = 0;
		int32 Streak = 0;
		int32 TeamId = 0;

		bool bADS = false;
		bool bDead = false;

		float HitMarkerAlpha = 0.0f;
		bool bHitMarkerKill = false;
		bool bHitMarkerHeadshot = false;
	};

	struct FPG65ScorePopup
	{
		bool bHasBaseline = false;
		TWeakObjectPtr<APlayerState> BaselinePlayerState;
		TWeakObjectPtr<APawn> BaselinePawn;
		int32 LastScore = 0;
		int32 LastKills = 0;
		FString Text;
		float StartTime = -1000.0f;
		float LastEventTime = -1000.0f;
		int32 Streak = 0;
	};

	struct FPG65FeedLine
	{
		FString Text;
		float TimeSeconds = 0.0f;
	};

	struct FPG65PlayerTrack
	{
		bool bHasBaseline = false;
		int32 Kills = 0;
		int32 Deaths = 0;
	};

	static FPG65ScorePopup GPG65Popup;
	static TArray<FPG65FeedLine> GPG65SyntheticKillfeed;
	static TMap<FString, FPG65PlayerTrack> GPG65PlayerTracks;
	static bool bGPG65WidgetCleanupDone = false;

	struct FPG65EGuaranteedPopupState
	{
		bool bHasBaseline = false;
		TWeakObjectPtr<APlayerState> PlayerState;
		TWeakObjectPtr<APawn> Pawn;
		int32 LastScore = 0;
		int32 LastKills = 0;
		bool bWasHitKill = false;
		int32 Streak = 0;
		FString Text;
		float StartTime = -1000.0f;
		float LastTriggerTime = -1000.0f;
	};

	static FPG65EGuaranteedPopupState GPG65EGuaranteedPopup;

	TArray<FName> PG65Names(std::initializer_list<const TCHAR*> InNames)
	{
		TArray<FName> Out;
		for (const TCHAR* Name : InNames)
		{
			Out.Add(FName(Name));
		}
		return Out;
	}

	bool PG65FunctionHasOnlyReturnParam(const UFunction* Function)
	{
		if (!Function)
		{
			return false;
		}

		for (TFieldIterator<FProperty> It(Function); It; ++It)
		{
			const FProperty* Property = *It;
			if (!Property || !Property->HasAnyPropertyFlags(CPF_Parm))
			{
				continue;
			}

			if (!Property->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				return false;
			}
		}

		return true;
	}

	const FProperty* PG65FindReturnProperty(const UFunction* Function)
	{
		if (!Function)
		{
			return nullptr;
		}

		for (TFieldIterator<FProperty> It(Function); It; ++It)
		{
			const FProperty* Property = *It;
			if (Property && Property->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				return Property;
			}
		}

		return nullptr;
	}

	bool PG65ReadNumericPropertyValue(const FProperty* Property, const void* ValuePtr, double& OutValue)
	{
		if (!Property || !ValuePtr)
		{
			return false;
		}

		if (const FEnumProperty* EnumProperty = CastField<FEnumProperty>(Property))
		{
			const FNumericProperty* Underlying = EnumProperty->GetUnderlyingProperty();
			OutValue = static_cast<double>(Underlying->GetSignedIntPropertyValue(ValuePtr));
			return true;
		}

		if (const FByteProperty* ByteProperty = CastField<FByteProperty>(Property))
		{
			OutValue = static_cast<double>(ByteProperty->GetPropertyValue(ValuePtr));
			return true;
		}

		if (const FNumericProperty* NumericProperty = CastField<FNumericProperty>(Property))
		{
		if (NumericProperty->IsInteger())
		{
			// UE 5.6 compatibility: FNumericProperty does not expose IsUnsigned().
			OutValue = static_cast<double>(NumericProperty->GetSignedIntPropertyValue(ValuePtr));
			return true;
		}

			if (NumericProperty->IsFloatingPoint())
			{
				OutValue = NumericProperty->GetFloatingPointPropertyValue(ValuePtr);
				return true;
			}
		}

		if (const FBoolProperty* BoolProperty = CastField<FBoolProperty>(Property))
		{
			OutValue = BoolProperty->GetPropertyValue(ValuePtr) ? 1.0 : 0.0;
			return true;
		}

		return false;
	}

	bool PG65ReadBoolPropertyValue(const FProperty* Property, const void* ValuePtr, bool& OutValue)
	{
		if (!Property || !ValuePtr)
		{
			return false;
		}

		if (const FBoolProperty* BoolProperty = CastField<FBoolProperty>(Property))
		{
			OutValue = BoolProperty->GetPropertyValue(ValuePtr);
			return true;
		}

		double NumericValue = 0.0;
		if (PG65ReadNumericPropertyValue(Property, ValuePtr, NumericValue))
		{
			OutValue = !FMath::IsNearlyZero(NumericValue);
			return true;
		}

		return false;
	}

	bool PG65ReadStringPropertyValue(const FProperty* Property, const void* ValuePtr, FString& OutValue)
	{
		if (!Property || !ValuePtr)
		{
			return false;
		}

		if (const FTextProperty* TextProperty = CastField<FTextProperty>(Property))
		{
			OutValue = TextProperty->GetPropertyValue(ValuePtr).ToString();
			return !OutValue.IsEmpty();
		}

		if (const FStrProperty* StrProperty = CastField<FStrProperty>(Property))
		{
			OutValue = StrProperty->GetPropertyValue(ValuePtr);
			return !OutValue.IsEmpty();
		}

		if (const FNameProperty* NameProperty = CastField<FNameProperty>(Property))
		{
			OutValue = NameProperty->GetPropertyValue(ValuePtr).ToString();
			return !OutValue.IsEmpty();
		}

		if (const FEnumProperty* EnumProperty = CastField<FEnumProperty>(Property))
		{
			const FNumericProperty* Underlying = EnumProperty->GetUnderlyingProperty();
			const int64 RawValue = Underlying->GetSignedIntPropertyValue(ValuePtr);
			if (const UEnum* Enum = EnumProperty->GetEnum())
			{
				OutValue = Enum->GetNameStringByValue(RawValue);
				return !OutValue.IsEmpty();
			}
		}

		if (const FByteProperty* ByteProperty = CastField<FByteProperty>(Property))
		{
			const uint8 RawValue = ByteProperty->GetPropertyValue(ValuePtr);
			if (const UEnum* Enum = ByteProperty->Enum)
			{
				OutValue = Enum->GetNameStringByValue(RawValue);
				return !OutValue.IsEmpty();
			}

			OutValue = FString::FromInt(static_cast<int32>(RawValue));
			return true;
		}

		return false;
	}

	FProperty* PG65FindProperty(const UObject* Object, const TArray<FName>& Names)
	{
		if (!Object)
		{
			return nullptr;
		}

		for (const FName& Name : Names)
		{
			if (FProperty* Property = FindFProperty<FProperty>(Object->GetClass(), Name))
			{
				return Property;
			}
		}

		return nullptr;
	}

	bool PG65ReadFloatProperty(const UObject* Object, const TArray<FName>& Names, float& OutValue)
	{
		if (!Object)
		{
			return false;
		}

		if (FProperty* Property = PG65FindProperty(Object, Names))
		{
			double NumericValue = 0.0;
			if (PG65ReadNumericPropertyValue(Property, Property->ContainerPtrToValuePtr<void>(Object), NumericValue))
			{
				OutValue = static_cast<float>(NumericValue);
				return true;
			}
		}

		return false;
	}

	bool PG65ReadIntProperty(const UObject* Object, const TArray<FName>& Names, int32& OutValue)
	{
		if (!Object)
		{
			return false;
		}

		if (FProperty* Property = PG65FindProperty(Object, Names))
		{
			double NumericValue = 0.0;
			if (PG65ReadNumericPropertyValue(Property, Property->ContainerPtrToValuePtr<void>(Object), NumericValue))
			{
				OutValue = FMath::RoundToInt(NumericValue);
				return true;
			}
		}

		return false;
	}

	bool PG65ReadBoolProperty(const UObject* Object, const TArray<FName>& Names, bool& OutValue)
	{
		if (!Object)
		{
			return false;
		}

		if (FProperty* Property = PG65FindProperty(Object, Names))
		{
			return PG65ReadBoolPropertyValue(Property, Property->ContainerPtrToValuePtr<void>(Object), OutValue);
		}

		return false;
	}

	bool PG65ReadStringProperty(const UObject* Object, const TArray<FName>& Names, FString& OutValue)
	{
		if (!Object)
		{
			return false;
		}

		if (FProperty* Property = PG65FindProperty(Object, Names))
		{
			return PG65ReadStringPropertyValue(Property, Property->ContainerPtrToValuePtr<void>(Object), OutValue);
		}

		return false;
	}

	bool PG65ReadStructFieldNumeric(const UObject* Object, const TArray<FName>& StructNames, const TArray<FName>& FieldNames, double& OutValue)
	{
		if (!Object)
		{
			return false;
		}

		for (const FName& StructName : StructNames)
		{
			const FStructProperty* StructProperty = FindFProperty<FStructProperty>(Object->GetClass(), StructName);
			if (!StructProperty || !StructProperty->Struct)
			{
				continue;
			}

			const void* StructPtr = StructProperty->ContainerPtrToValuePtr<void>(Object);
			for (const FName& FieldName : FieldNames)
			{
				const FProperty* Field = StructProperty->Struct->FindPropertyByName(FieldName);
				if (Field && PG65ReadNumericPropertyValue(Field, Field->ContainerPtrToValuePtr<void>(StructPtr), OutValue))
				{
					return true;
				}
			}
		}

		return false;
	}

	bool PG65ReadStructFieldString(const UObject* Object, const TArray<FName>& StructNames, const TArray<FName>& FieldNames, FString& OutValue)
	{
		if (!Object)
		{
			return false;
		}

		for (const FName& StructName : StructNames)
		{
			const FStructProperty* StructProperty = FindFProperty<FStructProperty>(Object->GetClass(), StructName);
			if (!StructProperty || !StructProperty->Struct)
			{
				continue;
			}

			const void* StructPtr = StructProperty->ContainerPtrToValuePtr<void>(Object);
			for (const FName& FieldName : FieldNames)
			{
				const FProperty* Field = StructProperty->Struct->FindPropertyByName(FieldName);
				if (Field && PG65ReadStringPropertyValue(Field, Field->ContainerPtrToValuePtr<void>(StructPtr), OutValue))
				{
					return true;
				}
			}
		}

		return false;
	}

	bool PG65CallNoParamNumber(UObject* Object, const TArray<FName>& FunctionNames, double& OutValue)
	{
		if (!Object)
		{
			return false;
		}

		for (const FName& FunctionName : FunctionNames)
		{
			UFunction* Function = Object->FindFunction(FunctionName);
			if (!Function || !PG65FunctionHasOnlyReturnParam(Function))
			{
				continue;
			}

			const FProperty* ReturnProperty = PG65FindReturnProperty(Function);
			if (!ReturnProperty)
			{
				continue;
			}

			TArray<uint8> Params;
			Params.SetNumZeroed(Function->ParmsSize);
			Function->InitializeStruct(Params.GetData());
			Object->ProcessEvent(Function, Params.GetData());

			const bool bOK = PG65ReadNumericPropertyValue(ReturnProperty, ReturnProperty->ContainerPtrToValuePtr<void>(Params.GetData()), OutValue);

			Function->DestroyStruct(Params.GetData());

			if (bOK)
			{
				return true;
			}
		}

		return false;
	}

	bool PG65CallNoParamBool(UObject* Object, const TArray<FName>& FunctionNames, bool& OutValue)
	{
		if (!Object)
		{
			return false;
		}

		for (const FName& FunctionName : FunctionNames)
		{
			UFunction* Function = Object->FindFunction(FunctionName);
			if (!Function || !PG65FunctionHasOnlyReturnParam(Function))
			{
				continue;
			}

			const FProperty* ReturnProperty = PG65FindReturnProperty(Function);
			if (!ReturnProperty)
			{
				continue;
			}

			TArray<uint8> Params;
			Params.SetNumZeroed(Function->ParmsSize);
			Function->InitializeStruct(Params.GetData());
			Object->ProcessEvent(Function, Params.GetData());

			const bool bOK = PG65ReadBoolPropertyValue(ReturnProperty, ReturnProperty->ContainerPtrToValuePtr<void>(Params.GetData()), OutValue);

			Function->DestroyStruct(Params.GetData());

			if (bOK)
			{
				return true;
			}
		}

		return false;
	}

	bool PG65CallNoParamString(UObject* Object, const TArray<FName>& FunctionNames, FString& OutValue)
	{
		if (!Object)
		{
			return false;
		}

		for (const FName& FunctionName : FunctionNames)
		{
			UFunction* Function = Object->FindFunction(FunctionName);
			if (!Function || !PG65FunctionHasOnlyReturnParam(Function))
			{
				continue;
			}

			const FProperty* ReturnProperty = PG65FindReturnProperty(Function);
			if (!ReturnProperty)
			{
				continue;
			}

			TArray<uint8> Params;
			Params.SetNumZeroed(Function->ParmsSize);
			Function->InitializeStruct(Params.GetData());
			Object->ProcessEvent(Function, Params.GetData());

			FString LocalValue;
			const bool bOK = PG65ReadStringPropertyValue(ReturnProperty, ReturnProperty->ContainerPtrToValuePtr<void>(Params.GetData()), LocalValue);

			Function->DestroyStruct(Params.GetData());

			if (bOK && !LocalValue.IsEmpty())
			{
				OutValue = LocalValue;
				return true;
			}
		}

		return false;
	}

	bool PG65ReadFloatAny(UObject* Object, const TArray<FName>& FunctionNames, const TArray<FName>& PropertyNames, float& OutValue)
	{
		double NumberValue = 0.0;
		if (PG65CallNoParamNumber(Object, FunctionNames, NumberValue))
		{
			OutValue = static_cast<float>(NumberValue);
			return true;
		}

		return PG65ReadFloatProperty(Object, PropertyNames, OutValue);
	}

	bool PG65ReadIntAny(UObject* Object, const TArray<FName>& FunctionNames, const TArray<FName>& PropertyNames, int32& OutValue)
	{
		double NumberValue = 0.0;
		if (PG65CallNoParamNumber(Object, FunctionNames, NumberValue))
		{
			OutValue = FMath::RoundToInt(NumberValue);
			return true;
		}

		return PG65ReadIntProperty(Object, PropertyNames, OutValue);
	}

	bool PG65ReadBoolAny(UObject* Object, const TArray<FName>& FunctionNames, const TArray<FName>& PropertyNames, bool& OutValue)
	{
		if (PG65CallNoParamBool(Object, FunctionNames, OutValue))
		{
			return true;
		}

		return PG65ReadBoolProperty(Object, PropertyNames, OutValue);
	}

	bool PG65ReadStringAny(UObject* Object, const TArray<FName>& FunctionNames, const TArray<FName>& PropertyNames, FString& OutValue)
	{
		if (PG65CallNoParamString(Object, FunctionNames, OutValue))
		{
			return true;
		}

		return PG65ReadStringProperty(Object, PropertyNames, OutValue);
	}

	bool PG65ReadExplicitKills(UObject* Object, int32& OutKills)
	{
		return PG65ReadIntAny(
			Object,
			PG65Names({ TEXT("GetKills"), TEXT("GetKillCount"), TEXT("GetEliminations"), TEXT("GetTotalKills"), TEXT("GetMatchKills"), TEXT("GetHUDCombatKills") }),
			PG65Names({ TEXT("Kills"), TEXT("KillCount"), TEXT("Eliminations"), TEXT("TotalKills"), TEXT("MatchKills"), TEXT("HUDCombatKills"), TEXT("PGHUDCombatKills") }),
			OutKills);
	}

	bool PG65ReadExplicitDeaths(UObject* Object, int32& OutDeaths)
	{
		return PG65ReadIntAny(
			Object,
			PG65Names({ TEXT("GetDeaths"), TEXT("GetDeathCount"), TEXT("GetTotalDeaths"), TEXT("GetHUDCombatDeaths") }),
			PG65Names({ TEXT("Deaths"), TEXT("DeathCount"), TEXT("TotalDeaths"), TEXT("MatchDeaths"), TEXT("HUDCombatDeaths"), TEXT("PGHUDCombatDeaths") }),
			OutDeaths);
	}

	int32 PG65GetPlayerScore(APlayerState* PlayerState)
	{
		if (!PlayerState)
		{
			return 0;
		}

		int32 ScoreValue = 0;
		if (PG65ReadIntAny(
			PlayerState,
			PG65Names({ TEXT("GetMatchScore"), TEXT("GetCombatScore"), TEXT("GetHUDCombatScore") }),
			PG65Names({ TEXT("MatchScore"), TEXT("CombatScore"), TEXT("HUDCombatScore"), TEXT("PGHUDCombatScore") }),
			ScoreValue))
		{
			return ScoreValue;
		}

		return FMath::RoundToInt(PlayerState->GetScore());
	}

	int32 PG65GetPlayerTeam(APlayerState* PlayerState)
	{
		if (!PlayerState)
		{
			return 0;
		}

		int32 TeamValue = 0;
		if (PG65ReadIntAny(
			PlayerState,
			PG65Names({ TEXT("GetPlayerTeam"), TEXT("GetTeam"), TEXT("GetTeamId"), TEXT("GetTeamID") }),
			PG65Names({ TEXT("PlayerTeam"), TEXT("Team"), TEXT("TeamId"), TEXT("TeamID") }),
			TeamValue))
		{
			// Normalize common enum layout: Neutral=0, TeamOne=1, TeamTwo=2.
			if (TeamValue == 2)
			{
				return 1;
			}

			return TeamValue % 2;
		}

		return static_cast<int32>(GetTypeHash(PlayerState->GetPlayerName()) % 2u);
	}

	bool PG65ReadStringArrayFromGameState(UObject* Object, const TArray<FName>& Names, TArray<FString>& OutLines)
	{
		OutLines.Reset();

		if (!Object)
		{
			return false;
		}

		for (const FName& Name : Names)
		{
			FArrayProperty* ArrayProperty = FindFProperty<FArrayProperty>(Object->GetClass(), Name);
			if (!ArrayProperty)
			{
				continue;
			}

			const void* ArrayPtr = ArrayProperty->ContainerPtrToValuePtr<void>(Object);
			FScriptArrayHelper Helper(ArrayProperty, ArrayPtr);

			for (int32 Index = 0; Index < Helper.Num(); ++Index)
			{
				const void* ElementPtr = Helper.GetRawPtr(Index);
				FString Line;

				if (PG65ReadStringPropertyValue(ArrayProperty->Inner, ElementPtr, Line))
				{
					OutLines.Add(Line);
					continue;
				}

				if (const FStructProperty* StructInner = CastField<FStructProperty>(ArrayProperty->Inner))
				{
					for (const FName& FieldName : PG65Names({ TEXT("Message"), TEXT("Text"), TEXT("Line"), TEXT("Description") }))
					{
						const FProperty* Field = StructInner->Struct ? StructInner->Struct->FindPropertyByName(FieldName) : nullptr;
						if (Field && PG65ReadStringPropertyValue(Field, Field->ContainerPtrToValuePtr<void>(ElementPtr), Line))
						{
							OutLines.Add(Line);
							break;
						}
					}
				}
			}

			if (OutLines.Num() > 0)
			{
				return true;
			}
		}

		return false;
	}

	FString PG65CleanWeaponName(const FString& RawName)
	{
		FString Name = RawName;
		Name.RemoveFromStart(TEXT("DA_"));
		Name.RemoveFromStart(TEXT("BP_"));
		Name.RemoveFromEnd(TEXT("_C"));
		Name = Name.Replace(TEXT("_"), TEXT(" "));
		return Name.IsEmpty() ? FString(TEXT("GW WEAPON")) : Name;
	}

	FString PG65ReadWeaponName(UObject* Pawn, int32 WeaponSlot)
	{
		FString WeaponName;
		if (PG65ReadStringAny(
			Pawn,
			PG65Names({ TEXT("GetHUDWeaponName"), TEXT("GetCurrentWeaponName"), TEXT("GetEquippedWeaponName") }),
			PG65Names({ TEXT("CurrentWeaponName"), TEXT("EquippedWeaponName"), TEXT("WeaponName") }),
			WeaponName))
		{
			return PG65CleanWeaponName(WeaponName);
		}

		if (PG65ReadStructFieldString(
			Pawn,
			PG65Names({ TEXT("CurrentWeaponConfig"), TEXT("EquippedWeaponConfig"), TEXT("CurrentWeapon"), TEXT("RuntimeWeaponConfig") }),
			PG65Names({ TEXT("DisplayName"), TEXT("WeaponName"), TEXT("Name"), TEXT("WeaponId"), TEXT("WeaponID") }),
			WeaponName))
		{
			return PG65CleanWeaponName(WeaponName);
		}

		const FName AssetPropertyName = WeaponSlot <= 1 ? TEXT("PrimaryCODWeaponDataAsset") : TEXT("SecondaryCODWeaponDataAsset");
		if (FObjectPropertyBase* ObjectProperty = Pawn ? FindFProperty<FObjectPropertyBase>(Pawn->GetClass(), AssetPropertyName) : nullptr)
		{
			if (UObject* Asset = ObjectProperty->GetObjectPropertyValue_InContainer(Pawn))
			{
				if (PG65ReadStringProperty(Asset, PG65Names({ TEXT("WeaponName"), TEXT("DisplayName"), TEXT("Name") }), WeaponName))
				{
					return PG65CleanWeaponName(WeaponName);
				}

				return PG65CleanWeaponName(Asset->GetName());
			}
		}

		return WeaponSlot <= 1 ? FString(TEXT("GW AR Test")) : FString(TEXT("GW Pistol Test"));
	}

	FString PG65ReadFireMode(UObject* Pawn)
	{
		FString ModeString;
		if (PG65ReadStringProperty(Pawn, PG65Names({ TEXT("CurrentFireMode"), TEXT("FireMode"), TEXT("DefaultFireMode") }), ModeString))
		{
			const FString Upper = ModeString.ToUpper();
			if (Upper.Contains(TEXT("BURST")))
			{
				return TEXT("BURST");
			}
			if (Upper.Contains(TEXT("SEMI")) || Upper.Contains(TEXT("SINGLE")))
			{
				return TEXT("SEMI");
			}
			if (Upper.Contains(TEXT("AUTO")))
			{
				return TEXT("AUTO");
			}
		}

		double ModeNumeric = 0.0;
		if (PG65ReadStructFieldNumeric(
			Pawn,
			PG65Names({ TEXT("CurrentWeaponConfig"), TEXT("EquippedWeaponConfig"), TEXT("CurrentWeapon"), TEXT("RuntimeWeaponConfig") }),
			PG65Names({ TEXT("DefaultFireMode"), TEXT("FireMode") }),
			ModeNumeric))
		{
			if (FMath::RoundToInt(ModeNumeric) == 2)
			{
				return TEXT("BURST");
			}
			if (FMath::RoundToInt(ModeNumeric) == 0)
			{
				return TEXT("SEMI");
			}
			return TEXT("AUTO");
		}

		int32 ModeInt = 1;
		if (PG65ReadIntProperty(Pawn, PG65Names({ TEXT("CurrentFireMode"), TEXT("FireMode") }), ModeInt))
		{
			if (ModeInt == 2)
			{
				return TEXT("BURST");
			}
			if (ModeInt == 0)
			{
				return TEXT("SEMI");
			}
			return TEXT("AUTO");
		}

		bool bAuto = true;
		if (PG65ReadBoolProperty(Pawn, PG65Names({ TEXT("bSupportsAuto"), TEXT("bIsAutomatic"), TEXT("bCurrentWeaponAutomatic") }), bAuto))
		{
			return bAuto ? TEXT("AUTO") : TEXT("SEMI");
		}

		return TEXT("AUTO");
	}

	float PG65GetMatchTimeRemaining(UObject* GameState, const UWorld* World)
	{
		float TimeRemaining = 0.0f;
		if (PG65ReadFloatAny(
			GameState,
			PG65Names({ TEXT("GetMatchTimeRemaining"), TEXT("GetTimeRemaining") }),
			PG65Names({ TEXT("MatchTimeRemaining"), TEXT("TimeRemaining"), TEXT("RemainingTime") }),
			TimeRemaining))
		{
			return FMath::Max(0.0f, TimeRemaining);
		}

		float MatchLength = 600.0f;
		PG65ReadFloatProperty(GameState, PG65Names({ TEXT("MatchLengthSeconds"), TEXT("MatchDuration"), TEXT("MatchTimeSeconds") }), MatchLength);

		float StartTime = 0.0f;
		if (PG65ReadFloatProperty(GameState, PG65Names({ TEXT("MatchStartTime"), TEXT("RoundStartTime") }), StartTime) && World)
		{
			return FMath::Max(0.0f, MatchLength - (World->GetTimeSeconds() - StartTime));
		}

		return World ? FMath::Max(0.0f, MatchLength - World->GetTimeSeconds()) : MatchLength;
	}

	FString PG65FormatTime(float Seconds)
	{
		const int32 Total = FMath::Max(0, FMath::RoundToInt(Seconds));
		return FString::Printf(TEXT("%02d:%02d"), Total / 60, Total % 60);
	}

	void PG65ReadTeamScores(UObject* GameState, const UWorld* World, int32& OutTeam0, int32& OutTeam1)
	{
		OutTeam0 = 0;
		OutTeam1 = 0;

		if (GameState)
		{
			bool bGot0 = PG65ReadIntAny(
				GameState,
				PG65Names({ TEXT("GetTeamOneScore"), TEXT("GetTeam0Score"), TEXT("GetBlueScore") }),
				PG65Names({ TEXT("TeamOneScore"), TEXT("Team0Score"), TEXT("Team0Kills"), TEXT("BlueScore"), TEXT("TeamAScore") }),
				OutTeam0);

			bool bGot1 = PG65ReadIntAny(
				GameState,
				PG65Names({ TEXT("GetTeamTwoScore"), TEXT("GetTeam1Score"), TEXT("GetRedScore") }),
				PG65Names({ TEXT("TeamTwoScore"), TEXT("Team1Score"), TEXT("Team1Kills"), TEXT("RedScore"), TEXT("TeamBScore") }),
				OutTeam1);

			if (bGot0 && bGot1)
			{
				return;
			}
		}

		if (const AGameStateBase* BaseGameState = World ? World->GetGameState() : nullptr)
		{
			for (APlayerState* PlayerState : BaseGameState->PlayerArray)
			{
				if (!PlayerState)
				{
					continue;
				}

				int32 Kills = 0;
				if (!PG65ReadExplicitKills(PlayerState, Kills))
				{
					const int32 Score = FMath::RoundToInt(PlayerState->GetScore());
					Kills = Score >= 100 ? FMath::FloorToInt(Score / 100.0f) : Score;
				}

				if (PG65GetPlayerTeam(PlayerState) == 0)
				{
					OutTeam0 += Kills;
				}
				else
				{
					OutTeam1 += Kills;
				}
			}
		}
	}

	int32 PG65GetScoreLimit(UObject* GameState)
	{
		int32 Limit = 75;
		PG65ReadIntAny(
			GameState,
			PG65Names({ TEXT("GetVictoryTargetScore"), TEXT("GetScoreLimit"), TEXT("GetKillLimit") }),
			PG65Names({ TEXT("VictoryTargetScore"), TEXT("TeamScoreLimit"), TEXT("ScoreLimit"), TEXT("KillLimit"), TEXT("TargetScore"), TEXT("TDMScoreLimit") }),
			Limit);
		return FMath::Max(1, Limit);
	}

	void PG65CollectSnapshot(APlayerController* PC, FPG65HudSnapshot& Out)
	{
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		UObject* PawnObject = Pawn;
		APlayerState* PlayerState = PC ? PC->PlayerState : nullptr;

		PG65ReadFloatAny(
			PawnObject,
			PG65Names({ TEXT("GetCurrentHealth"), TEXT("GetHealth"), TEXT("GetHUDHealth") }),
			PG65Names({ TEXT("CurrentHealth"), TEXT("Health"), TEXT("PlayerHealth") }),
			Out.Health);

		PG65ReadFloatAny(
			PawnObject,
			PG65Names({ TEXT("GetMaxHealth"), TEXT("GetHUDMaxHealth") }),
			PG65Names({ TEXT("MaxHealth"), TEXT("MaximumHealth"), TEXT("PlayerMaxHealth") }),
			Out.MaxHealth);

		Out.MaxHealth = FMath::Max(1.0f, Out.MaxHealth);
		Out.Health = FMath::Clamp(Out.Health, 0.0f, Out.MaxHealth);

		PG65ReadFloatAny(
			PawnObject,
			PG65Names({ TEXT("GetArmor"), TEXT("GetCurrentArmor"), TEXT("GetHUDArmor") }),
			PG65Names({ TEXT("Armor"), TEXT("CurrentArmor"), TEXT("PlayerArmor") }),
			Out.Armor);

		PG65ReadFloatAny(
			PawnObject,
			PG65Names({ TEXT("GetMaxArmor"), TEXT("GetHUDMaxArmor") }),
			PG65Names({ TEXT("MaxArmor"), TEXT("MaximumArmor"), TEXT("PlayerMaxArmor") }),
			Out.MaxArmor);

		Out.MaxArmor = FMath::Max(1.0f, Out.MaxArmor);
		Out.Armor = FMath::Clamp(Out.Armor, 0.0f, Out.MaxArmor);

		PG65ReadIntAny(
			PawnObject,
			PG65Names({ TEXT("GetHUDCurrentAmmo"), TEXT("GetCurrentAmmo"), TEXT("GetCurrentAmmoInMagazine"), TEXT("GetAmmoInMagazine") }),
			PG65Names({ TEXT("CurrentAmmo"), TEXT("CurrentAmmoInMagazine"), TEXT("AmmoInMagazine"), TEXT("CurrentWeaponAmmo"), TEXT("MagazineAmmo") }),
			Out.Ammo);

		PG65ReadIntAny(
			PawnObject,
			PG65Names({ TEXT("GetHUDReserveAmmo"), TEXT("GetReserveAmmo"), TEXT("GetCurrentReserveAmmo") }),
			PG65Names({ TEXT("ReserveAmmo"), TEXT("CurrentReserveAmmo"), TEXT("CurrentWeaponReserveAmmo"), TEXT("StoredAmmo") }),
			Out.ReserveAmmo);

		int32 ZeroBasedSlot = 0;
		if (PG65ReadIntAny(
			PawnObject,
			PG65Names({ TEXT("GetHUDWeaponSlotIndex"), TEXT("GetCurrentWeaponSlotIndex"), TEXT("GetCurrentWeaponIndex") }),
			PG65Names({ TEXT("CurrentWeaponSlotIndex"), TEXT("CurrentWeaponIndex"), TEXT("EquippedWeaponIndex") }),
			ZeroBasedSlot))
		{
			Out.WeaponSlot = ZeroBasedSlot + 1;
		}

		Out.WeaponName = PG65ReadWeaponName(PawnObject, Out.WeaponSlot);
		Out.FireMode = PG65ReadFireMode(PawnObject);

		if (!PG65ReadExplicitKills(PawnObject, Out.Kills))
		{
			PG65ReadExplicitKills(PlayerState, Out.Kills);
		}

		if (!PG65ReadExplicitDeaths(PawnObject, Out.Deaths))
		{
			PG65ReadExplicitDeaths(PlayerState, Out.Deaths);
		}

		if (!PG65ReadIntAny(
			PawnObject,
			PG65Names({ TEXT("GetHUDCombatScore"), TEXT("GetCombatScore"), TEXT("GetMatchScore") }),
			PG65Names({ TEXT("HUDCombatScore"), TEXT("PGHUDCombatScore"), TEXT("CombatScore"), TEXT("MatchScore") }),
			Out.Score))
		{
			Out.Score = PG65GetPlayerScore(PlayerState);
		}

		PG65ReadIntAny(
			PawnObject,
			PG65Names({ TEXT("GetHUDCombatStreak"), TEXT("GetCurrentKillStreak"), TEXT("GetKillStreak") }),
			PG65Names({ TEXT("HUDCombatStreak"), TEXT("PGHUDCombatStreak"), TEXT("CurrentStreak"), TEXT("CurrentKillStreak"), TEXT("KillStreak") }),
			Out.Streak);

		Out.TeamId = PG65GetPlayerTeam(PlayerState);

		PG65ReadBoolAny(
			PawnObject,
			PG65Names({ TEXT("IsADS"), TEXT("IsAiming"), TEXT("IsAimDownSights"), TEXT("GetIsADS") }),
			PG65Names({ TEXT("bIsADS"), TEXT("bIsAiming"), TEXT("bAimDownSights"), TEXT("bWantsToADS"), TEXT("bIsAimDownSights") }),
			Out.bADS);

		PG65ReadBoolAny(
			PawnObject,
			PG65Names({ TEXT("IsDead"), TEXT("GetIsDead") }),
			PG65Names({ TEXT("bIsDead"), TEXT("bDead") }),
			Out.bDead);

		PG65ReadFloatAny(
			PawnObject,
			PG65Names({ TEXT("GetHUDHitMarkerAlpha"), TEXT("GetHitMarkerAlpha") }),
			PG65Names({ TEXT("HUDHitMarkerAlpha"), TEXT("HitMarkerAlpha") }),
			Out.HitMarkerAlpha);

		PG65ReadBoolAny(
			PawnObject,
			PG65Names({ TEXT("IsHUDHitMarkerKill"), TEXT("WasLastHitKill") }),
			PG65Names({ TEXT("bLastHitMarkerKill"), TEXT("bHUDHitMarkerKill"), TEXT("bHitMarkerKill") }),
			Out.bHitMarkerKill);

		PG65ReadBoolAny(
			PawnObject,
			PG65Names({ TEXT("IsHUDHitMarkerHeadshot"), TEXT("WasLastHitHeadshot") }),
			PG65Names({ TEXT("bLastHitMarkerHeadshot"), TEXT("bHUDHitMarkerHeadshot"), TEXT("bHitMarkerHeadshot") }),
			Out.bHitMarkerHeadshot);
	}

	void PG65PushSyntheticFeed(const UWorld* World, const FString& Text)
	{
		if (!World || Text.IsEmpty())
		{
			return;
		}

		FPG65FeedLine Line;
		Line.Text = Text;
		Line.TimeSeconds = World->GetTimeSeconds();
		GPG65SyntheticKillfeed.Insert(Line, 0);

		while (GPG65SyntheticKillfeed.Num() > 6)
		{
			GPG65SyntheticKillfeed.RemoveAt(GPG65SyntheticKillfeed.Num() - 1);
		}
	}

	void PG65UpdateSyntheticKillfeed(const UWorld* World)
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

		for (APlayerState* PlayerState : GameState->PlayerArray)
		{
			if (!PlayerState)
			{
				continue;
			}

			int32 Kills = 0;
			int32 Deaths = 0;
			const bool bHasKills = PG65ReadExplicitKills(PlayerState, Kills);
			const bool bHasDeaths = PG65ReadExplicitDeaths(PlayerState, Deaths);

			if (!bHasKills && !bHasDeaths)
			{
				continue;
			}

			const FString Key = PlayerState->GetPlayerName().IsEmpty()
				? FString::Printf(TEXT("Player_%p"), PlayerState)
				: PlayerState->GetPlayerName();

			FPG65PlayerTrack& Track = GPG65PlayerTracks.FindOrAdd(Key);
			if (!Track.bHasBaseline)
			{
				Track.bHasBaseline = true;
				Track.Kills = Kills;
				Track.Deaths = Deaths;
				continue;
			}

			if (bHasKills && Kills > Track.Kills)
			{
				PG65PushSyntheticFeed(World, FString::Printf(TEXT("%s ELIMINATION"), *PlayerState->GetPlayerName()));
			}

			if (bHasDeaths && Deaths > Track.Deaths)
			{
				PG65PushSyntheticFeed(World, FString::Printf(TEXT("%s DOWN"), *PlayerState->GetPlayerName()));
			}

			Track.Kills = Kills;
			Track.Deaths = Deaths;
		}

		const float Now = World->GetTimeSeconds();
		for (int32 Index = GPG65SyntheticKillfeed.Num() - 1; Index >= 0; --Index)
		{
			if (Now - GPG65SyntheticKillfeed[Index].TimeSeconds > 6.0f)
			{
				GPG65SyntheticKillfeed.RemoveAt(Index);
			}
		}
	}

	void PG65UpdateScorePopup(const UWorld* World, APlayerState* PlayerState, APawn* Pawn, const FPG65HudSnapshot& Snapshot)
	{
		if (!World)
		{
			return;
		}

		if (GPG65Popup.BaselinePlayerState.Get() != PlayerState || GPG65Popup.BaselinePawn.Get() != Pawn)
		{
			GPG65Popup = FPG65ScorePopup();
			GPG65Popup.bHasBaseline = true;
			GPG65Popup.BaselinePlayerState = PlayerState;
			GPG65Popup.BaselinePawn = Pawn;
			GPG65Popup.LastScore = Snapshot.Score;
			GPG65Popup.LastKills = Snapshot.Kills;
			return;
		}

		const float Now = World->GetTimeSeconds();

		if (!GPG65Popup.bHasBaseline)
		{
			GPG65Popup.bHasBaseline = true;
			GPG65Popup.LastScore = Snapshot.Score;
			GPG65Popup.LastKills = Snapshot.Kills;
			return;
		}

		const int32 ScoreDelta = Snapshot.Score - GPG65Popup.LastScore;
		const int32 KillDelta = Snapshot.Kills - GPG65Popup.LastKills;

		// Professional rule: popup only on elimination or big score event.
		// This avoids the old bug where +10/hit or score replication spam created fake popups.
		if (KillDelta > 0 || ScoreDelta >= 100)
		{
			int32 PopupScore = ScoreDelta >= 100 ? ScoreDelta : KillDelta * 100;
			if (PopupScore <= 0)
			{
				PopupScore = 100;
			}

			if (Now - GPG65Popup.LastEventTime > 8.0f)
			{
				GPG65Popup.Streak = 0;
			}

			GPG65Popup.Streak += FMath::Max(1, KillDelta);
			GPG65Popup.LastEventTime = Now;
			GPG65Popup.StartTime = Now;
			GPG65Popup.Text = FString::Printf(TEXT("+%d"), PopupScore);

			if (GPG65Popup.Streak >= 2)
			{
				GPG65Popup.Text += FString::Printf(TEXT("   %d STREAK"), GPG65Popup.Streak);
			}
		}
		else if (ScoreDelta < 0 || KillDelta < 0 || Snapshot.bDead)
		{
			GPG65Popup.Text.Empty();
			GPG65Popup.Streak = 0;
		}

		GPG65Popup.LastScore = Snapshot.Score;
		GPG65Popup.LastKills = Snapshot.Kills;

		if (!GPG65Popup.Text.IsEmpty() && Now - GPG65Popup.StartTime > 1.45f)
		{
			GPG65Popup.Text.Empty();
		}
	}

	void Package65DApplyRuntimeHudFixes(APlayerController* PC, UObject* GameState, const UWorld* World, FPG65HudSnapshot& Snapshot)
	{
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;

		bool bUsedDirectCharacterValues = false;
		if (APGCharacter* PGCharacter = Pawn ? Cast<APGCharacter>(Pawn) : nullptr)
		{
			Snapshot.Ammo = FMath::Max(0, static_cast<int32>(PGCharacter->GetHUDCurrentAmmo()));
			bUsedDirectCharacterValues = true;
			Snapshot.ReserveAmmo = FMath::Max(0, static_cast<int32>(PGCharacter->GetHUDReserveAmmo()));
			bUsedDirectCharacterValues = true;
			Snapshot.HitMarkerAlpha = static_cast<float>(PGCharacter->GetHUDHitMarkerAlpha());
			bUsedDirectCharacterValues = true;
			Snapshot.bHitMarkerKill = PGCharacter->IsHUDHitMarkerKill();
			bUsedDirectCharacterValues = true;
			Snapshot.bHitMarkerHeadshot = PGCharacter->IsHUDHitMarkerHeadshot();
			bUsedDirectCharacterValues = true;
		}

		// Fallback: older GrayWar sources often keep ammo inside the active weapon struct.
		if (Pawn && (Snapshot.Ammo <= 0 || Snapshot.ReserveAmmo <= 0))
		{
			double AmmoValue = 0.0;
			if (Snapshot.Ammo <= 0 && PG65ReadStructFieldNumeric(
				Pawn,
				PG65Names({ TEXT("CurrentWeaponConfig"), TEXT("EquippedWeaponConfig"), TEXT("CurrentWeapon"), TEXT("RuntimeWeaponConfig"), TEXT("WeaponConfig") }),
				PG65Names({ TEXT("CurrentAmmo"), TEXT("CurrentAmmoInMagazine"), TEXT("AmmoInMagazine"), TEXT("MagazineAmmo"), TEXT("Ammo"), TEXT("LoadedAmmo"), TEXT("ClipAmmo") }),
				AmmoValue))
			{
				Snapshot.Ammo = FMath::Max(0, FMath::RoundToInt(AmmoValue));
			}

			double ReserveValue = 0.0;
			if (Snapshot.ReserveAmmo <= 0 && PG65ReadStructFieldNumeric(
				Pawn,
				PG65Names({ TEXT("CurrentWeaponConfig"), TEXT("EquippedWeaponConfig"), TEXT("CurrentWeapon"), TEXT("RuntimeWeaponConfig"), TEXT("WeaponConfig") }),
				PG65Names({ TEXT("ReserveAmmo"), TEXT("CurrentReserveAmmo"), TEXT("InitialReserveAmmo"), TEXT("StoredAmmo"), TEXT("AmmoReserve"), TEXT("Reserve"), TEXT("TotalAmmo") }),
				ReserveValue))
			{
				Snapshot.ReserveAmmo = FMath::Max(0, FMath::RoundToInt(ReserveValue));
			}
		}

		// ADS fallback by camera FOV. If the ADS bool is private/non-reflected, the camera still narrows.
		if (Pawn)
		{
			if (const UCameraComponent* Camera = Pawn->FindComponentByClass<UCameraComponent>())
			{
				if (Camera->FieldOfView < 84.0f)
				{
					Snapshot.bADS = true;
				}
			}
		}

		if (bUsedDirectCharacterValues)
		{
			UE_LOG(LogTemp, Verbose, TEXT("Package65D direct APGCharacter HUD values applied."));
		}
	}

	void Package65DUpdateYellowPopupFromKillfeed(const UWorld* World, UObject* GameState, APlayerState* LocalPlayerState)
	{
		static TWeakObjectPtr<APlayerState> TrackedPlayerState;
		static bool bHasKillfeedBaseline = false;
		static int32 LastLocalKillLineCount = 0;

		if (TrackedPlayerState.Get() != LocalPlayerState)
		{
			TrackedPlayerState = LocalPlayerState;
			bHasKillfeedBaseline = false;
			LastLocalKillLineCount = 0;
		}

		if (!World || !GameState || !LocalPlayerState)
		{
			return;
		}

		TArray<FString> Lines;
		if (!PG65ReadStringArrayFromGameState(
			GameState,
			PG65Names({ TEXT("KillFeedMessages"), TEXT("KillfeedMessages"), TEXT("RecentKillFeedMessages"), TEXT("KillFeed"), TEXT("Killfeed") }),
			Lines))
		{
			return;
		}

		const FString LocalName = LocalPlayerState->GetPlayerName();
		if (LocalName.IsEmpty())
		{
			return;
		}

		int32 LocalKillLineCount = 0;
		for (const FString& Line : Lines)
		{
			const FString Lower = Line.ToLower();
			const bool bLooksLikeKill =
				Lower.Contains(TEXT(" eliminated ")) ||
				Lower.Contains(TEXT(" killed ")) ||
				Lower.Contains(TEXT(" elim ")) ||
				Lower.Contains(TEXT(" matou ")) ||
				Lower.Contains(TEXT(" eliminou "));

			if (!bLooksLikeKill || !Line.Contains(LocalName))
			{
				continue;
			}

			const int32 LocalPos = Line.Find(LocalName, ESearchCase::IgnoreCase);
			int32 ActionPos = Line.Find(TEXT(" eliminated "), ESearchCase::IgnoreCase);
			if (ActionPos == INDEX_NONE) ActionPos = Line.Find(TEXT(" killed "), ESearchCase::IgnoreCase);
			if (ActionPos == INDEX_NONE) ActionPos = Line.Find(TEXT(" matou "), ESearchCase::IgnoreCase);
			if (ActionPos == INDEX_NONE) ActionPos = Line.Find(TEXT(" eliminou "), ESearchCase::IgnoreCase);

			if (ActionPos == INDEX_NONE || LocalPos <= ActionPos)
			{
				LocalKillLineCount++;
			}
		}

		if (!bHasKillfeedBaseline)
		{
			bHasKillfeedBaseline = true;
			LastLocalKillLineCount = LocalKillLineCount;
			return;
		}

		if (LocalKillLineCount > LastLocalKillLineCount)
		{
			GPG65Popup.StartTime = World->GetTimeSeconds();
			GPG65Popup.LastEventTime = GPG65Popup.StartTime;
			GPG65Popup.Text = TEXT("+100");
			GPG65Popup.Streak = FMath::Max(1, GPG65Popup.Streak + 1);
			if (GPG65Popup.Streak >= 2)
			{
				GPG65Popup.Text += FString::Printf(TEXT("   %d STREAK"), GPG65Popup.Streak);
			}
		}

		LastLocalKillLineCount = LocalKillLineCount;
	}
	void Package65EUpdateGuaranteedYellowPopup(const UWorld* World, APlayerState* LocalPlayerState, APawn* Pawn, const FPG65HudSnapshot& Snapshot)
	{
		if (!World)
		{
			return;
		}

		const float Now = World->GetTimeSeconds();

		if (GPG65EGuaranteedPopup.PlayerState.Get() != LocalPlayerState || GPG65EGuaranteedPopup.Pawn.Get() != Pawn)
		{
			GPG65EGuaranteedPopup = FPG65EGuaranteedPopupState();
			GPG65EGuaranteedPopup.PlayerState = LocalPlayerState;
			GPG65EGuaranteedPopup.Pawn = Pawn;
			GPG65EGuaranteedPopup.bHasBaseline = true;
			GPG65EGuaranteedPopup.LastScore = Snapshot.Score;
			GPG65EGuaranteedPopup.LastKills = Snapshot.Kills;
			GPG65EGuaranteedPopup.bWasHitKill = Snapshot.bHitMarkerKill && Snapshot.HitMarkerAlpha > 0.05f;
			return;
		}

		if (!GPG65EGuaranteedPopup.bHasBaseline)
		{
			GPG65EGuaranteedPopup.bHasBaseline = true;
			GPG65EGuaranteedPopup.LastScore = Snapshot.Score;
			GPG65EGuaranteedPopup.LastKills = Snapshot.Kills;
			GPG65EGuaranteedPopup.bWasHitKill = Snapshot.bHitMarkerKill && Snapshot.HitMarkerAlpha > 0.05f;
			return;
		}

		const int32 ScoreDelta = Snapshot.Score - GPG65EGuaranteedPopup.LastScore;
		const int32 KillDelta = Snapshot.Kills - GPG65EGuaranteedPopup.LastKills;
		const bool bHitKillNow = Snapshot.bHitMarkerKill && Snapshot.HitMarkerAlpha > 0.05f;

		bool bShouldPopup = false;
		int32 PopupScore = 100;

		// Primary trigger: the values already visible in the HUD changed.
		if (KillDelta > 0)
		{
			bShouldPopup = true;
			PopupScore = FMath::Max(100, KillDelta * 100);
		}
		else if (ScoreDelta >= 100)
		{
			bShouldPopup = true;
			PopupScore = 100;
		}

		// Fallback trigger: kill hitmarker event.
		// Gated so it cannot spam every frame while the hitmarker fades.
		if (!bShouldPopup && bHitKillNow && !GPG65EGuaranteedPopup.bWasHitKill && (Now - GPG65EGuaranteedPopup.LastTriggerTime) > 0.55f)
		{
			bShouldPopup = true;
			PopupScore = 100;
		}

		if (bShouldPopup)
		{
			if (Now - GPG65EGuaranteedPopup.LastTriggerTime > 8.0f || Snapshot.bDead)
			{
				GPG65EGuaranteedPopup.Streak = 0;
			}

			GPG65EGuaranteedPopup.Streak += FMath::Max(1, KillDelta);
			GPG65EGuaranteedPopup.StartTime = Now;
			GPG65EGuaranteedPopup.LastTriggerTime = Now;
			GPG65EGuaranteedPopup.Text = FString::Printf(TEXT("+%d"), PopupScore);

			if (GPG65EGuaranteedPopup.Streak >= 2)
			{
				GPG65EGuaranteedPopup.Text += FString::Printf(TEXT("   %d STREAK"), GPG65EGuaranteedPopup.Streak);
			}

			// Prevent duplicate old popup layer if the previous detector starts working too.
			GPG65Popup.Text.Empty();

			UE_LOG(LogTemp, Verbose, TEXT("Package65E yellow popup fired. ScoreDelta=%d KillDelta=%d HitKill=%s"),
				ScoreDelta,
				KillDelta,
				bHitKillNow ? TEXT("YES") : TEXT("NO"));
		}
		else if (ScoreDelta < 0 || KillDelta < 0 || Snapshot.bDead)
		{
			GPG65EGuaranteedPopup.Text.Empty();
			GPG65EGuaranteedPopup.Streak = 0;
		}

		GPG65EGuaranteedPopup.LastScore = Snapshot.Score;
		GPG65EGuaranteedPopup.LastKills = Snapshot.Kills;
		GPG65EGuaranteedPopup.bWasHitKill = bHitKillNow;

		if (!GPG65EGuaranteedPopup.Text.IsEmpty() && (Now - GPG65EGuaranteedPopup.StartTime) > 1.45f)
		{
			GPG65EGuaranteedPopup.Text.Empty();
		}
	}
	void PG65DrawText(AHUD* HUD, UFont* Font, const FString& Text, float X, float Y, float Scale, const FLinearColor& Color, bool bCenter = false, bool bRight = false)
	{
		if (!HUD || Text.IsEmpty())
		{
			return;
		}

		float W = 0.0f;
		float H = 0.0f;
		HUD->GetTextSize(Text, W, H, Font, Scale);

		if (bCenter)
		{
			X -= W * 0.5f;
		}
		else if (bRight)
		{
			X -= W;
		}

		const FColor ShadowColor(0, 0, 0, FMath::RoundToInt(Color.A * 220.0f));
		const FColor TextColor = Color.ToFColor(true);

		HUD->DrawText(Text, ShadowColor, X + 1.5f, Y + 1.5f, Font, Scale, false);
		HUD->DrawText(Text, TextColor, X, Y, Font, Scale, false);
	}

	void PG65DrawPanel(AHUD* HUD, float X, float Y, float W, float H, float Alpha = 0.42f)
	{
		if (!HUD)
		{
			return;
		}

		HUD->DrawRect(FLinearColor(0.015f, 0.018f, 0.022f, Alpha), X, Y, W, H);
		HUD->DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.045f), X, Y, W, 1.0f);
		HUD->DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.035f), X, Y + H - 1.0f, W, 1.0f);
	}

	void PG65DrawBar(AHUD* HUD, float X, float Y, float W, float H, float Percent, const FLinearColor& FillColor)
	{
		if (!HUD)
		{
			return;
		}

		const float P = FMath::Clamp(Percent, 0.0f, 1.0f);
		HUD->DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), X, Y, W, H);
		HUD->DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.10f), X, Y, W, 1.0f);
		HUD->DrawRect(FillColor, X + 2.0f, Y + 2.0f, FMath::Max(0.0f, (W - 4.0f) * P), H - 4.0f);
	}

	void PG65DrawCrosshair(AHUD* HUD, float CX, float CY, bool bADS)
	{
		if (!HUD || bADS)
		{
			return;
		}

		const FLinearColor C(0.92f, 0.96f, 1.0f, 0.88f);
		const float Gap = 7.0f;
		const float Len = 9.0f;
		const float Thick = 1.5f;

		HUD->DrawLine(CX - Gap - Len, CY, CX - Gap, CY, C, Thick);
		HUD->DrawLine(CX + Gap, CY, CX + Gap + Len, CY, C, Thick);
		HUD->DrawLine(CX, CY - Gap - Len, CX, CY - Gap, C, Thick);
		HUD->DrawLine(CX, CY + Gap, CX, CY + Gap + Len, C, Thick);
	}

	void PG65DrawHitMarker(AHUD* HUD, float CX, float CY, const FPG65HudSnapshot& Snapshot)
	{
		if (!HUD || Snapshot.HitMarkerAlpha <= 0.01f)
		{
			return;
		}

		const float Alpha = FMath::Clamp(Snapshot.HitMarkerAlpha, 0.0f, 1.0f);
		const float Gap = Snapshot.bHitMarkerKill ? 8.0f : 6.0f;
		const float Len = Snapshot.bHitMarkerKill ? 16.0f : 12.0f;
		const float Thick = Snapshot.bHitMarkerKill ? 2.35f : 1.75f;
		const FLinearColor Color = Snapshot.bHitMarkerHeadshot
			? FLinearColor(1.0f, 0.86f, 0.32f, Alpha)
			: FLinearColor(1.0f, 1.0f, 1.0f, Alpha);

		HUD->DrawLine(CX - Gap - Len, CY - Gap - Len, CX - Gap, CY - Gap, Color, Thick);
		HUD->DrawLine(CX + Gap, CY - Gap, CX + Gap + Len, CY - Gap - Len, Color, Thick);
		HUD->DrawLine(CX - Gap - Len, CY + Gap + Len, CX - Gap, CY + Gap, Color, Thick);
		HUD->DrawLine(CX + Gap, CY + Gap, CX + Gap + Len, CY + Gap + Len, Color, Thick);
	}

	void PG65DrawScoreboard(AHUD* HUD, UFont* Font, APlayerController* PC, const UWorld* World, int32 Team0, int32 Team1, float CanvasW, float CanvasH)
	{
		if (!HUD || !PC || !World || !PC->IsInputKeyDown(EKeys::Tab))
		{
			return;
		}

		const float W = FMath::Min(860.0f, CanvasW - 140.0f);
		const float H = FMath::Min(560.0f, CanvasH - 150.0f);
		const float X = (CanvasW - W) * 0.5f;
		const float Y = 86.0f;

		PG65DrawPanel(HUD, X, Y, W, H, 0.78f);
		HUD->DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.08f), X, Y, W, 42.0f);

		PG65DrawText(HUD, Font, TEXT("TEAM DEATHMATCH"), X + 24.0f, Y + 12.0f, 1.05f, FLinearColor::White);
		PG65DrawText(HUD, Font, FString::Printf(TEXT("TEAM 1  %02d     TEAM 2  %02d"), Team0, Team1), X + W - 24.0f, Y + 12.0f, 1.05f, FLinearColor::White, false, true);

		const float HeaderY = Y + 62.0f;
		PG65DrawText(HUD, Font, TEXT("PLAYER"), X + 28.0f, HeaderY, 0.80f, FLinearColor(0.72f, 0.78f, 0.84f, 1.0f));
		PG65DrawText(HUD, Font, TEXT("TEAM"), X + W - 325.0f, HeaderY, 0.80f, FLinearColor(0.72f, 0.78f, 0.84f, 1.0f));
		PG65DrawText(HUD, Font, TEXT("K"), X + W - 205.0f, HeaderY, 0.80f, FLinearColor(0.72f, 0.78f, 0.84f, 1.0f));
		PG65DrawText(HUD, Font, TEXT("D"), X + W - 145.0f, HeaderY, 0.80f, FLinearColor(0.72f, 0.78f, 0.84f, 1.0f));
		PG65DrawText(HUD, Font, TEXT("SCORE"), X + W - 36.0f, HeaderY, 0.80f, FLinearColor(0.72f, 0.78f, 0.84f, 1.0f), false, true);

		float RowY = HeaderY + 28.0f;
		const AGameStateBase* GameState = World->GetGameState();
		if (!GameState)
		{
			return;
		}

		for (APlayerState* RowPS : GameState->PlayerArray)
		{
			if (!RowPS)
			{
				continue;
			}

			const bool bLocal = RowPS == PC->PlayerState;
			const FLinearColor RowColor = bLocal ? FLinearColor(1.0f, 1.0f, 1.0f, 1.0f) : FLinearColor(0.78f, 0.82f, 0.86f, 0.95f);

			if (bLocal)
			{
				HUD->DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.065f), X + 18.0f, RowY - 3.0f, W - 36.0f, 24.0f);
			}

			int32 Kills = 0;
			int32 Deaths = 0;
			PG65ReadExplicitKills(RowPS, Kills);
			PG65ReadExplicitDeaths(RowPS, Deaths);
			const int32 Score = PG65GetPlayerScore(RowPS);
			const int32 Team = PG65GetPlayerTeam(RowPS);

			PG65DrawText(HUD, Font, bLocal ? FString::Printf(TEXT("> %s"), *RowPS->GetPlayerName()) : RowPS->GetPlayerName(), X + 28.0f, RowY, 0.86f, RowColor);
			PG65DrawText(HUD, Font, Team == 0 ? TEXT("TEAM 1") : TEXT("TEAM 2"), X + W - 325.0f, RowY, 0.86f, RowColor);
			PG65DrawText(HUD, Font, FString::FromInt(Kills), X + W - 205.0f, RowY, 0.86f, RowColor);
			PG65DrawText(HUD, Font, FString::FromInt(Deaths), X + W - 145.0f, RowY, 0.86f, RowColor);
			PG65DrawText(HUD, Font, FString::FromInt(Score), X + W - 36.0f, RowY, 0.86f, RowColor, false, true);

			RowY += 27.0f;
			if (RowY > Y + H - 32.0f)
			{
				break;
			}
		}
	}

	void PG65DrawKillfeed(AHUD* HUD, UFont* Font, UObject* GameState, const UWorld* World, float CanvasW)
	{
		if (!HUD || !World)
		{
			return;
		}

		TArray<FString> Lines;
		const bool bHasRealKillfeed = PG65ReadStringArrayFromGameState(
			GameState,
			PG65Names({ TEXT("KillFeedMessages"), TEXT("KillfeedMessages"), TEXT("RecentKillFeedMessages"), TEXT("KillFeed"), TEXT("Killfeed") }),
			Lines);

		if (!bHasRealKillfeed)
		{
			PG65UpdateSyntheticKillfeed(World);
			for (const FPG65FeedLine& Line : GPG65SyntheticKillfeed)
			{
				Lines.Add(Line.Text);
			}
		}

		const int32 MaxLines = 5;
		const int32 Start = FMath::Max(0, Lines.Num() - MaxLines);

		float Y = 96.0f;
		for (int32 Index = Lines.Num() - 1; Index >= Start; --Index)
		{
			if (!Lines.IsValidIndex(Index) || Lines[Index].IsEmpty())
			{
				continue;
			}

			PG65DrawText(HUD, Font, Lines[Index], CanvasW - 34.0f, Y, 0.82f, FLinearColor(0.88f, 0.92f, 0.98f, 0.92f), false, true);
			Y += 23.0f;
		}
	}
}

APGTDMPlayerHUD::APGTDMPlayerHUD()
{
}

void APGTDMPlayerHUD::BeginPlay()
{
	Super::BeginPlay();

	if (!bGPG65WidgetCleanupDone)
	{
		if (APlayerController* PC = GetOwningPlayerController())
		{
			UWidgetLayoutLibrary::RemoveAllWidgets(PC);
			bGPG65WidgetCleanupDone = true;
		}
	}
}

void APGTDMPlayerHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	UFont* Font = GEngine ? GEngine->GetSmallFont() : nullptr;
	APlayerController* PC = GetOwningPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	APlayerState* LocalPlayerState = PC ? PC->PlayerState : nullptr;
	UWorld* World = GetWorld();
	UObject* GameState = World ? World->GetGameState() : nullptr;

	FPG65HudSnapshot Snapshot;
	PG65CollectSnapshot(PC, Snapshot);
	Package65DApplyRuntimeHudFixes(PC, GameState, World, Snapshot);
	PG65UpdateScorePopup(World, LocalPlayerState, Pawn, Snapshot);
	Package65EUpdateGuaranteedYellowPopup(World, LocalPlayerState, Pawn, Snapshot);
	Package65DUpdateYellowPopupFromKillfeed(World, GameState, LocalPlayerState);

	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;
	const float CX = W * 0.5f;
	const float CY = H * 0.5f;

	int32 Team0 = 0;
	int32 Team1 = 0;
	PG65ReadTeamScores(GameState, World, Team0, Team1);

	const int32 ScoreLimit = PG65GetScoreLimit(GameState);
	const FString TimerText = PG65FormatTime(PG65GetMatchTimeRemaining(GameState, World));

	// Top match bar.
	const float TopW = 560.0f;
	const float TopX = CX - TopW * 0.5f;
	PG65DrawPanel(this, TopX, 14.0f, TopW, 46.0f, 0.48f);
	PG65DrawText(this, Font, TEXT("TEAM DEATHMATCH"), CX, 22.0f, 0.82f, FLinearColor(0.78f, 0.84f, 0.90f, 1.0f), true);
	PG65DrawText(this, Font, FString::Printf(TEXT("%02d  -  %02d"), Team0, Team1), CX, 37.0f, 1.18f, FLinearColor::White, true);
	PG65DrawText(this, Font, TimerText, TopX + TopW - 24.0f, 32.0f, 0.90f, FLinearColor(0.88f, 0.92f, 0.96f, 1.0f), false, true);
	PG65DrawText(this, Font, FString::Printf(TEXT("LIMIT %d"), ScoreLimit), TopX + 24.0f, 32.0f, 0.74f, FLinearColor(0.70f, 0.76f, 0.82f, 1.0f));

	PG65DrawCrosshair(this, CX, CY, Snapshot.bADS);
	PG65DrawHitMarker(this, CX, CY, Snapshot);

	// Center elimination score popup. Lifetime is below 2 seconds by design.
	const float PopupAge = World ? World->GetTimeSeconds() - GPG65Popup.StartTime : 999.0f;
	if (!GPG65Popup.Text.IsEmpty() && PopupAge >= 0.0f && PopupAge <= 1.45f)
	{
		const float Fade = PopupAge > 1.05f ? FMath::Clamp(1.0f - ((PopupAge - 1.05f) / 0.40f), 0.0f, 1.0f) : 1.0f;
		const float FloatY = CY - 120.0f - PopupAge * 16.0f;
		PG65DrawText(this, Font, GPG65Popup.Text, CX, FloatY, 1.85f, FLinearColor(1.0f, 0.82f, 0.22f, Fade), true);
	}
	else if (PopupAge > 1.45f)
	{
		GPG65Popup.Text.Empty();
	}

	// Package65E guaranteed yellow +100 popup. Independent from the older detector.
	const float Popup65EAge = World ? World->GetTimeSeconds() - GPG65EGuaranteedPopup.StartTime : 999.0f;
	if (!GPG65EGuaranteedPopup.Text.IsEmpty() && Popup65EAge >= 0.0f && Popup65EAge <= 1.45f)
	{
		const float Fade65E = Popup65EAge > 1.05f ? FMath::Clamp(1.0f - ((Popup65EAge - 1.05f) / 0.40f), 0.0f, 1.0f) : 1.0f;
		const float Float65EY = CY - 154.0f - Popup65EAge * 18.0f;
		PG65DrawText(this, Font, GPG65EGuaranteedPopup.Text, CX, Float65EY, 2.05f, FLinearColor(1.0f, 0.82f, 0.18f, Fade65E), true);
	}
	else if (Popup65EAge > 1.45f)
	{
		GPG65EGuaranteedPopup.Text.Empty();
	}
	PG65DrawKillfeed(this, Font, GameState, World, W);

	// Health / armor panel.
	const float LeftX = 28.0f;
	const float BottomY = H - 126.0f;
	PG65DrawPanel(this, LeftX, BottomY, 315.0f, 96.0f, 0.50f);
	PG65DrawText(this, Font, TEXT("OPERATOR"), LeftX + 18.0f, BottomY + 10.0f, 0.74f, FLinearColor(0.66f, 0.72f, 0.78f, 1.0f));
	PG65DrawText(this, Font, FString::Printf(TEXT("HP %.0f / %.0f"), Snapshot.Health, Snapshot.MaxHealth), LeftX + 18.0f, BottomY + 28.0f, 0.86f, FLinearColor::White);
	PG65DrawBar(this, LeftX + 18.0f, BottomY + 52.0f, 178.0f, 12.0f, Snapshot.Health / Snapshot.MaxHealth, FLinearColor(0.28f, 0.86f, 0.42f, 0.95f));

	if (Snapshot.Armor > 0.0f)
	{
		PG65DrawText(this, Font, FString::Printf(TEXT("AR %.0f"), Snapshot.Armor), LeftX + 210.0f, BottomY + 28.0f, 0.82f, FLinearColor(0.76f, 0.86f, 1.0f, 1.0f));
		PG65DrawBar(this, LeftX + 210.0f, BottomY + 52.0f, 82.0f, 12.0f, Snapshot.Armor / Snapshot.MaxArmor, FLinearColor(0.30f, 0.56f, 1.0f, 0.90f));
	}

	PG65DrawText(this, Font, FString::Printf(TEXT("K %d   D %d   SCORE %d"), Snapshot.Kills, Snapshot.Deaths, Snapshot.Score), LeftX + 18.0f, BottomY + 72.0f, 0.86f, FLinearColor(0.92f, 0.95f, 0.98f, 1.0f));

	// Weapon / ammo panel.
	const float RightW = 380.0f;
	const float RightX = W - RightW - 28.0f;
	const float RightY = H - 118.0f;
	PG65DrawPanel(this, RightX, RightY, RightW, 88.0f, 0.50f);

	PG65DrawText(this, Font, FString::Printf(TEXT("SLOT %d  //  %s"), Snapshot.WeaponSlot, *Snapshot.FireMode), RightX + 18.0f, RightY + 10.0f, 0.74f, FLinearColor(0.66f, 0.72f, 0.78f, 1.0f));
	PG65DrawText(this, Font, Snapshot.WeaponName.ToUpper(), RightX + 18.0f, RightY + 31.0f, 1.02f, FLinearColor::White);
	PG65DrawText(this, Font, FString::Printf(TEXT("%d / %d"), Snapshot.Ammo, Snapshot.ReserveAmmo), RightX + RightW - 18.0f, RightY + 34.0f, 1.78f, FLinearColor::White, false, true);

	if (Snapshot.Ammo <= 5 && Snapshot.ReserveAmmo > 0)
	{
		PG65DrawText(this, Font, TEXT("LOW AMMO"), RightX + RightW - 18.0f, RightY + 67.0f, 0.74f, FLinearColor(1.0f, 0.38f, 0.28f, 1.0f), false, true);
	}

	// Match point / end state.
	if (Team0 >= ScoreLimit || Team1 >= ScoreLimit)
	{
		const bool bMyTeamWon = Snapshot.TeamId == 0 ? Team0 > Team1 : Team1 > Team0;
		const FString ResultText = Team0 == Team1 ? TEXT("DRAW") : (bMyTeamWon ? TEXT("VICTORY") : TEXT("DEFEAT"));
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.68f), 0.0f, CY - 92.0f, W, 184.0f);
		PG65DrawText(this, Font, ResultText, CX, CY - 54.0f, 2.25f, FLinearColor::White, true);
		PG65DrawText(this, Font, FString::Printf(TEXT("FINAL SCORE   %02d - %02d"), Team0, Team1), CX, CY + 20.0f, 1.05f, FLinearColor(0.82f, 0.88f, 0.94f, 1.0f), true);
	}
	else if (FMath::Max(Team0, Team1) >= ScoreLimit - 5)
	{
		PG65DrawText(this, Font, TEXT("MATCH POINT"), CX, 67.0f, 1.02f, FLinearColor(1.0f, 0.82f, 0.38f, 1.0f), true);
	}

	PG65DrawScoreboard(this, Font, PC, World, Team0, Team1, W, H);
}
