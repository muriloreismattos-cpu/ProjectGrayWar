#include "PGShotgunEnemyBot.h"

APGShotgunEnemyBot::APGShotgunEnemyBot()
{
	MaxHealth = 105.0f;
	CurrentHealth = MaxHealth;

	MoveSpeed = 310.0f;
	StrafeSpeed = 135.0f;

	DetectionRange = 3600.0f;
	AttackRange = 980.0f;
	PreferredCombatDistance = 520.0f;

	// Shotgun placeholder:
	// ainda usa um unico trace herdado do EnemyBot,
	// mas com dano alto e spread bem aberto para parecer close-range.
	AttackDamage = 18.0f;
	AttackIntervalMin = 1.10f;
	AttackIntervalMax = 1.65f;

	EnemyAimSpreadDegrees = 13.5f;
	EnemyMinimumAimSpreadDegrees = 5.0f;
	ShotHitTolerance = 110.0f;

	RespawnDelay = 4.0f;
}
