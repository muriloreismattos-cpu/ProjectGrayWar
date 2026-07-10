#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGFragGrenade.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;
class UPointLightComponent;

UCLASS()
class PROJECTGRAYWAR_API APGFragGrenade : public AActor
{
	GENERATED_BODY()

public:

	APGFragGrenade();

	virtual void BeginPlay() override;

	void Launch(const FVector& InitialVelocity);

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USphereComponent* CollisionComponent;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* GrenadeMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UProjectileMovementComponent* ProjectileMovement;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* ExplosionLight;

	UPROPERTY(EditAnywhere, Category = "Grenade")
	float FuseTime;

	UPROPERTY(EditAnywhere, Category = "Grenade")
	float ExplosionRadius;

	UPROPERTY(EditAnywhere, Category = "Grenade")
	float ExplosionDamage;

	UPROPERTY(EditAnywhere, Category = "Grenade")
	float MinimumExplosionDamage;

	UPROPERTY(EditAnywhere, Category = "Grenade")
	float ExplosionDebugTime;

	FTimerHandle FuseTimerHandle;
	FTimerHandle DestroyAfterExplosionTimerHandle;

	bool bHasExploded;

	void Explode();
	void FinishExplosion();
	float CalculateExplosionDamage(float Distance) const;
};
