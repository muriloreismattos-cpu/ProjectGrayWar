#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGTargetDummy.generated.h"

class USceneComponent;
class UStaticMeshComponent;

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

	UFUNCTION(BlueprintCallable, Category = "Target Dummy")
	float GetCurrentHealth() const;

	UFUNCTION(BlueprintCallable, Category = "Target Dummy")
	float GetMaxHealth() const;

	UFUNCTION(BlueprintCallable, Category = "Target Dummy")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintCallable, Category = "Target Dummy")
	bool IsAlive() const;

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

	UPROPERTY(EditAnywhere, Category = "Health")
	float MaxHealth;

	UPROPERTY(VisibleAnywhere, Category = "Health")
	float CurrentHealth;

	UPROPERTY(VisibleAnywhere, Category = "Health")
	bool bIsAlive;

	UPROPERTY(EditAnywhere, Category = "Respawn")
	bool bRespawnAfterDeath;

	UPROPERTY(EditAnywhere, Category = "Respawn", meta = (EditCondition = "bRespawnAfterDeath", ClampMin = "0.10"))
	float RespawnDelay;

	FTimerHandle RespawnTimerHandle;

	void ConfigureHitbox(UStaticMeshComponent* HitboxComponent);
	void SetDummyAliveVisual(bool bAlive);
	void Die();
};