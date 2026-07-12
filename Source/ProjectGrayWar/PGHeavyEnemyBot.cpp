#include "PGHeavyEnemyBot.h"

APGHeavyEnemyBot::APGHeavyEnemyBot()
{
	MaxHealth = 220.0f;
	CurrentHealth = MaxHealth;

	MoveSpeed = 150.0f;
	StrafeSpeed = 35.0f;
	DetectionRange = 4300.0f;
	AttackRange = 1450.0f;
	PreferredCombatDistance = 780.0f;

	AttackDamage = 12.0f;
	AttackIntervalMin = 1.75f;
	AttackIntervalMax = 2.35f;

	EnemyAimSpreadDegrees = 8.0f;
	EnemyMinimumAimSpreadDegrees = 3.0f;
	ShotHitTolerance = 85.0f;

	RespawnDelay = 4.0f;
}
