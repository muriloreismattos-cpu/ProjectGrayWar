#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGBarbedWireDamageZone.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class APGCharacter;

UCLASS()
class PROJECTGRAYWAR_API APGBarbedWireDamageZone : public AActor
{
	GENERATED_BODY()

public:

	APGBarbedWireDamageZone();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	virtual void NotifyActorEndOverlap(AActor* OtherActor) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UBoxComponent* WireBox;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* WireMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* WireText;

	UPROPERTY(EditAnywhere, Category = "Barbed Wire")
	float DamagePerSecond;

	UPROPERTY(EditAnywhere, Category = "Barbed Wire")
	float DamageTickInterval;

	UPROPERTY(EditAnywhere, Category = "Barbed Wire")
	bool bShowText;

	TWeakObjectPtr<APGCharacter> TrappedPlayer;
	float NextDamageTime;

	void ApplyWireDamage();
	void UpdateWireText();
};
