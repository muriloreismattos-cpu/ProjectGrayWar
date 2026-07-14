#pragma once

#include "PGCharacter.h"

#include "PGMultiplayerPlayerState.h"

#include "GameFramework/CharacterMovementComponent.h"

void APGCharacter::ApplyTDMLoadoutGameplayModifiers()
{
	if (!HasAuthority())
	{
		return;
	}

	APGMultiplayerPlayerState* PGPlayerState = GetPlayerState<APGMultiplayerPlayerState>();

	if (!PGPlayerState)
	{
		return;
	}

	float NewMaxHealth = 100.0f;
	float NewMaxArmor = 15.0f;
	float NewWalkSpeed = 600.0f;
	float NewCrouchedWalkSpeed = 300.0f;

	switch (PGPlayerState->GetSelectedLoadout())
	{
	case EPGTDMLoadout::Assault:
		NewMaxHealth = 100.0f;
		NewMaxArmor = 25.0f;
		NewWalkSpeed = 600.0f;
		NewCrouchedWalkSpeed = 300.0f;
		break;

	case EPGTDMLoadout::SMG:
		NewMaxHealth = 90.0f;
		NewMaxArmor = 10.0f;
		NewWalkSpeed = 665.0f;
		NewCrouchedWalkSpeed = 335.0f;
		break;

	case EPGTDMLoadout::Marksman:
		NewMaxHealth = 100.0f;
		NewMaxArmor = 5.0f;
		NewWalkSpeed = 565.0f;
		NewCrouchedWalkSpeed = 280.0f;
		break;

	case EPGTDMLoadout::Support:
		NewMaxHealth = 115.0f;
		NewMaxArmor = 35.0f;
		NewWalkSpeed = 535.0f;
		NewCrouchedWalkSpeed = 265.0f;
		break;

	default:
		break;
	}

	// PG included loadout modifiers implementation
	MaxHealth = NewMaxHealth;
	MaxArmor = NewMaxArmor;
	CurrentHealth = MaxHealth;
	CurrentArmor = MaxArmor;

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = NewWalkSpeed;
		Movement->MaxWalkSpeedCrouched = NewCrouchedWalkSpeed;
	}

	PushCombatStateToPlayerState();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("TDM loadout modifiers applied | Player: %s | Loadout: %s | HP: %.0f | Armor: %.0f | Walk: %.0f"),
		*GetName(),
		*PGPlayerState->GetLoadoutDisplayName(),
		MaxHealth,
		MaxArmor,
		NewWalkSpeed
	);
}
