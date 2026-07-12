#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

#include "PGDestructibleCover.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class APGCharacter;

UCLASS()
class PROJECTGRAYWAR_API APGDestructibleCover : public AActor
{
	GENERATED_BODY()

public:

	APGDestructibleCover();

	virtual void BeginPlay() override;

	virtual float TakeDamage(
		float DamageAmount,
		struct FDamageEvent const& DamageEvent,
		class AController* EventInstigator,
		AActor* DamageCauser
	) override;

	bool ApplyBulletDamage(
		float DamageAmount,
		const FVector& HitLocation,
		const FVector& HitNormal,
		AActor* DamageCauser
	);

	bool IsDestroyed() const;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* CoverMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* DamageLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* CoverText;

	UPROPERTY(EditAnywhere, Category = "Destructible Cover")
	FString CoverName;

	UPROPERTY(EditAnywhere, Category = "Destructible Cover")
	float MaxHealth;

	UPROPERTY(EditAnywhere, Category = "Destructible Cover")
	float CurrentHealth;

	UPROPERTY(EditAnywhere, Category = "Destructible Cover")
	FVector CoverScale;

	UPROPERTY(EditAnywhere, Category = "Destructible Cover")
	bool bRespawnAfterDestroyed;

	UPROPERTY(EditAnywhere, Category = "Destructible Cover")
	float RespawnTime;

	UPROPERTY(EditAnywhere, Category = "Destructible Cover")
	int32 BreakScoreReward;

	UPROPERTY(EditAnywhere, Category = "Destructible Cover")
	bool bShowText;

	UPROPERTY(EditAnywhere, Category = "Destructible Cover")
	bool bDebugLogs;

	bool bDestroyed;

	FTimerHandle RespawnTimerHandle;

	void BreakCover(AActor* DamageCauser);
	void RespawnCover();
	void SetCoverAliveVisual(bool bAlive);
	void FlashDamageLight();
	void UpdateCoverText();
};
