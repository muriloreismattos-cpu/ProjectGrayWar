#include "PGEliteEnemyBot.h"

APGEliteEnemyBot::APGEliteEnemyBot()
{
	MaxHealth = 320.0f;
	CurrentHealth = MaxHealth;

	MoveSpeed = 220.0f;
	StrafeSpeed = 120.0f;

	DetectionRange = 5200.0f;
	AttackRange = 2300.0f;
	PreferredCombatDistance = 1200.0f;

	// Mini-boss de wave:
	// mais vida, bom alcance e precisao media.
	AttackDamage = 14.0f;
	AttackIntervalMin = 0.95f;
	AttackIntervalMax = 1.25f;

	EnemyAimSpreadDegrees = 4.5f;
	EnemyMinimumAimSpreadDegrees = 1.25f;
	ShotHitTolerance = 82.0f;

	RespawnDelay = 5.0f;
}
