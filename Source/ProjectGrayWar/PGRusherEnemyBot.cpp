#include "PGRusherEnemyBot.h"

APGRusherEnemyBot::APGRusherEnemyBot()
{
	MaxHealth = 70.0f;
	CurrentHealth = MaxHealth;

	MoveSpeed = 430.0f;
	StrafeSpeed = 150.0f;
	DetectionRange = 3800.0f;
	AttackRange = 850.0f;
	PreferredCombatDistance = 420.0f;

	AttackDamage = 5.0f;
	AttackIntervalMin = 0.65f;
	AttackIntervalMax = 1.05f;

	EnemyAimSpreadDegrees = 10.5f;
	EnemyMinimumAimSpreadDegrees = 4.0f;
	ShotHitTolerance = 80.0f;

	RespawnDelay = 2.0f;
}
