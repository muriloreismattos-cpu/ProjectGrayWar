#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

#include "PGMineTrap.generated.h"

class USphereComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGMineTrap : public AActor
{
	GENERATED_BODY()

public:

	APGMineTrap();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USphereComponent* TriggerSphere;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* MineMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* StatusLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* MineText;

	UPROPERTY(EditAnywhere, Category = "Mine")
	float ArmDelay;

	UPROPERTY(EditAnywhere, Category = "Mine")
	float ExplosionDamage;

	UPROPERTY(EditAnywhere, Category = "Mine")
	float MinimumExplosionDamage;

	UPROPERTY(EditAnywhere, Category = "Mine")
	float ExplosionRadius;

	UPROPERTY(EditAnywhere, Category = "Mine")
	float RespawnDelay;

	UPROPERTY(EditAnywhere, Category = "Mine")
	bool bRespawnAfterExplosion;

	UPROPERTY(EditAnywhere, Category = "Mine")
	bool bShowDebugExplosion;

	bool bArmed;
	bool bExploded;
	float ArmTime;

	FTimerHandle RespawnTimerHandle;

	void ArmMine();
	void Explode(AActor* TriggerActor);
	void ResetMine();
	void ApplyExplosionDamage(AActor* DamageCauser);
	void SetMineVisual(bool bVisible);
	void UpdateMineText();
	void UpdateStatusLight();
};
