#include "PGTurretEnemyBot.h"

APGTurretEnemyBot::APGTurretEnemyBot()
{
	MaxHealth = 140.0f;
	CurrentHealth = MaxHealth;

	// Bot parado: funciona como uma metralhadora/turret de defesa.
	MoveSpeed = 0.0f;
	StrafeSpeed = 0.0f;

	DetectionRange = 5200.0f;
	AttackRange = 2400.0f;
	PreferredCombatDistance = 1800.0f;

	AttackDamage = 7.0f;
	AttackIntervalMin = 0.55f;
	AttackIntervalMax = 0.85f;

	EnemyAimSpreadDegrees = 7.5f;
	EnemyMinimumAimSpreadDegrees = 2.25f;
	ShotHitTolerance = 72.0f;

	RespawnDelay = 4.0f;
}
