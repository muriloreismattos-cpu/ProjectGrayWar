#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

#include "PGEnemyBot.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class APGCharacter;
class APGEnemyLootPickup;

UCLASS()
class PROJECTGRAYWAR_API APGEnemyBot : public AActor
{
	GENERATED_BODY()

public:

	APGEnemyBot();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	float ApplyBulletDamage(float DamageAmount, bool bHeadshot, AController* EventInstigator, AActor* DamageCauser);
	bool WasKilledByLastDamage() const;
	bool IsAlive() const;
	void SetRespawnAfterDeath(bool bShouldRespawn);

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* BodyComponent;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* HeadComponent;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* HealthTextComponent;

	UPROPERTY(EditAnywhere, Category = "Enemy|Health")
	float MaxHealth;

	UPROPERTY(EditAnywhere, Category = "Enemy|Movement")
	float MoveSpeed;

	UPROPERTY(EditAnywhere, Category = "Enemy|Movement")
	float StrafeSpeed;

	UPROPERTY(EditAnywhere, Category = "Enemy|Movement")
	float DetectionRange;

	UPROPERTY(EditAnywhere, Category = "Enemy|Combat")
	float AttackRange;

	UPROPERTY(EditAnywhere, Category = "Enemy|Combat")
	float PreferredCombatDistance;

	UPROPERTY(EditAnywhere, Category = "Enemy|Combat")
	float AttackDamage;

	UPROPERTY(EditAnywhere, Category = "Enemy|Combat")
	float AttackIntervalMin;

	UPROPERTY(EditAnywhere, Category = "Enemy|Combat")
	float AttackIntervalMax;

	UPROPERTY(EditAnywhere, Category = "Enemy|Combat")
	float AimHeightOffset;

	UPROPERTY(EditAnywhere, Category = "Enemy|Combat")
	float EnemyAimSpreadDegrees;

	UPROPERTY(EditAnywhere, Category = "Enemy|Combat")
	float EnemyMinimumAimSpreadDegrees;

	UPROPERTY(EditAnywhere, Category = "Enemy|Combat")
	float ShotHitTolerance;

	UPROPERTY(EditAnywhere, Category = "Enemy|Debug")
	bool bShowDebugShot;

	UPROPERTY(EditAnywhere, Category = "Enemy|Respawn")
	float RespawnDelay;

	UPROPERTY(EditAnywhere, Category = "Enemy|Respawn")
	bool bRespawnAfterDeath;

	UPROPERTY(EditAnywhere, Category = "Enemy|Drops")
	bool bDropPickupOnDeath;

	UPROPERTY(EditAnywhere, Category = "Enemy|Drops")
	float DeathPickupDropChance;

	UPROPERTY(EditAnywhere, Category = "Enemy|Drops")
	FVector DeathPickupSpawnOffset;

	UPROPERTY(EditAnywhere, Category = "Enemy|Drops")
	TSubclassOf<APGEnemyLootPickup> DeathPickupClass;

	float CurrentHealth;
	bool bIsAlive;
	bool bWasKilledByLastDamage;
	float LastDamageTaken;
	float LastAttackTime;
	float CurrentAttackInterval;
	float StrafeDirection;
	float NextStrafeChangeTime;

	FVector SpawnLocation;
	FRotator SpawnRotation;

	FTimerHandle RespawnTimerHandle;

	void UpdateEnemy(float DeltaTime);
	void AttackPlayer(APGCharacter* PlayerCharacter);
	bool HasLineOfSightToPlayer(APGCharacter* PlayerCharacter) const;
	bool DoesShotHitPlayer(const FVector& FireStart, const FVector& FireEnd, const FHitResult& HitResult, bool bTraceHit, APGCharacter* PlayerCharacter) const;
	FVector GetFireStartLocation() const;
	void Die();
	void TrySpawnDeathPickup();
	void Respawn();
	void UpdateHealthText();
	void ConfigureHitbox(UStaticMeshComponent* Component);
	void SetEnemyAliveVisual(bool bAlive);
	void UpdateStrafeDirection();
};
