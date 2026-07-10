#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGTargetDummy.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGTargetDummy : public AActor
{
	GENERATED_BODY()

public:

	APGTargetDummy();

	virtual float TakeDamage(
		float DamageAmount,
		struct FDamageEvent const& DamageEvent,
		class AController* EventInstigator,
		AActor* DamageCauser
	) override;

	float ApplyBulletDamage(
		float DamageAmount,
		bool bHeadshot,
		AController* EventInstigator,
		AActor* DamageCauser
	);

	UFUNCTION(BlueprintCallable, Category = "Target Dummy")
	float GetCurrentHealth() const;

	UFUNCTION(BlueprintCallable, Category = "Target Dummy")
	float GetMaxHealth() const;

	UFUNCTION(BlueprintCallable, Category = "Target Dummy")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintCallable, Category = "Target Dummy")
	bool IsAlive() const;

	UFUNCTION(BlueprintCallable, Category = "Target Dummy")
	bool WasKilledByLastDamage() const;

	UFUNCTION(BlueprintCallable, Category = "Target Dummy")
	float GetLastDamageTaken() const;

	UFUNCTION(BlueprintCallable, Category = "Target Dummy")
	void Respawn();

protected:

	virtual void BeginPlay() override;

private:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* BodyComponent;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* HeadComponent;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* HealthTextComponent;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* DamageTextComponent;

	UPROPERTY(EditAnywhere, Category = "Health")
	float MaxHealth;

	UPROPERTY(VisibleAnywhere, Category = "Health")
	float CurrentHealth;

	UPROPERTY(VisibleAnywhere, Category = "Health")
	bool bIsAlive;

	UPROPERTY(VisibleAnywhere, Category = "Health")
	bool bWasKilledByLastDamage;

	UPROPERTY(VisibleAnywhere, Category = "Health")
	float LastDamageTaken;

	UPROPERTY(EditAnywhere, Category = "Respawn")
	bool bRespawnAfterDeath;

	UPROPERTY(EditAnywhere, Category = "Respawn", meta = (EditCondition = "bRespawnAfterDeath", ClampMin = "0.10"))
	float RespawnDelay;

	UPROPERTY(EditAnywhere, Category = "Feedback")
	float DamageTextDisplayTime;

	UPROPERTY(EditAnywhere, Category = "Feedback")
	float HitPulseScale;

	FTimerHandle RespawnTimerHandle;
	FTimerHandle DamageTextTimerHandle;
	FTimerHandle HitPulseTimerHandle;

	FVector BodyDefaultScale;
	FVector HeadDefaultScale;

	void ConfigureHitbox(UStaticMeshComponent* HitboxComponent);

	float HandleDamage(
		float DamageAmount,
		bool bHeadshot,
		AController* EventInstigator,
		AActor* DamageCauser
	);

	void UpdateHealthText();
	void ShowDamageText(float DamageApplied, bool bHeadshot, bool bKilled);
	void HideDamageText();

	void PlayHitPulse();
	void ResetHitPulse();

	void SetDummyAliveVisual(bool bAlive);
	void Die();
};