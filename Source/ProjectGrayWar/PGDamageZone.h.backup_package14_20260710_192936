#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

#include "PGDamageZone.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class APGCharacter;

UCLASS()
class PROJECTGRAYWAR_API APGDamageZone : public AActor
{
	GENERATED_BODY()

public:

	APGDamageZone();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	virtual void NotifyActorEndOverlap(AActor* OtherActor) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UBoxComponent* DamageBox;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* ZoneMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* ZoneText;

	UPROPERTY(EditAnywhere, Category = "Damage")
	float DamagePerTick;

	UPROPERTY(EditAnywhere, Category = "Damage")
	float DamageInterval;

	UPROPERTY(EditAnywhere, Category = "Damage")
	bool bDamageEnabled;

	TSet<APGCharacter*> OverlappingCharacters;

	float LastDamageTime;

	void ApplyDamageTick();
	void UpdateZoneText();
};
