#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

#include "PGEnemyBot.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class APGCharacter;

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

	UPROPERTY(EditAnywhere, Category = "Enemy")
	float MaxHealth;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	float MoveSpeed;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	float DetectionRange;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	float AttackRange;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	float PreferredCombatDistance;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	float AttackDamage;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	float AttackInterval;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	float AimHeightOffset;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	bool bShowDebugShot;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	float RespawnDelay;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	bool bRespawnAfterDeath;

	float CurrentHealth;
	bool bIsAlive;
	bool bWasKilledByLastDamage;
	float LastDamageTaken;
	float LastAttackTime;

	FVector SpawnLocation;
	FRotator SpawnRotation;

	FTimerHandle RespawnTimerHandle;

	void UpdateEnemy(float DeltaTime);
	void AttackPlayer(APGCharacter* PlayerCharacter);
	bool HasLineOfSightToPlayer(APGCharacter* PlayerCharacter) const;
	FVector GetFireStartLocation() const;
	void Die();
	void Respawn();
	void UpdateHealthText();
	void ConfigureHitbox(UStaticMeshComponent* Component);
	void SetEnemyAliveVisual(bool bAlive);
};
