#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGFireDamageZone.generated.h"

class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class APGCharacter;

UCLASS()
class PROJECTGRAYWAR_API APGFireDamageZone : public AActor
{
	GENERATED_BODY()

public:

	APGFireDamageZone();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	virtual void NotifyActorEndOverlap(AActor* OtherActor) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UBoxComponent* FireBox;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* FireMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* FireLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* FireText;

	UPROPERTY(EditAnywhere, Category = "Fire Damage")
	float DamagePerSecond;

	UPROPERTY(EditAnywhere, Category = "Fire Damage")
	float DamageTickInterval;

	UPROPERTY(EditAnywhere, Category = "Fire Damage")
	float LightMinIntensity;

	UPROPERTY(EditAnywhere, Category = "Fire Damage")
	float LightMaxIntensity;

	UPROPERTY(EditAnywhere, Category = "Fire Damage")
	bool bShowText;

	TWeakObjectPtr<APGCharacter> BurningPlayer;
	float NextDamageTime;
	float FlickerSeed;

	void ApplyFireDamage();
	void UpdateFireVisual();
};
