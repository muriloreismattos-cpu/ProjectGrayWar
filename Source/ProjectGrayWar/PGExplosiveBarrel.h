#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

#include "PGExplosiveBarrel.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGExplosiveBarrel : public AActor
{
	GENERATED_BODY()

public:

	APGExplosiveBarrel();

	virtual void BeginPlay() override;

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* BarrelMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* ExplosionLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* BarrelText;

	UPROPERTY(EditAnywhere, Category = "Explosive Barrel")
	float MaxHealth;

	UPROPERTY(EditAnywhere, Category = "Explosive Barrel")
	float ExplosionDamage;

	UPROPERTY(EditAnywhere, Category = "Explosive Barrel")
	float MinimumExplosionDamage;

	UPROPERTY(EditAnywhere, Category = "Explosive Barrel")
	float ExplosionRadius;

	UPROPERTY(EditAnywhere, Category = "Explosive Barrel")
	float ExplosionDebugTime;

	UPROPERTY(EditAnywhere, Category = "Explosive Barrel")
	bool bRespawnAfterExplosion;

	UPROPERTY(EditAnywhere, Category = "Explosive Barrel")
	float RespawnDelay;

	float CurrentHealth;
	bool bHasExploded;

	FVector SpawnLocation;
	FRotator SpawnRotation;

	FTimerHandle RespawnTimerHandle;
	FTimerHandle HideExplosionLightTimerHandle;

	void Explode(AController* EventInstigator, AActor* DamageCauser);
	void RespawnBarrel();
	void HideExplosionLight();
	void SetBarrelActive(bool bActive);
	void UpdateBarrelText();
};
