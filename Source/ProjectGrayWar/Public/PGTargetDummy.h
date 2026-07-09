#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PGTargetDummy.generated.h"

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

protected:

	virtual void BeginPlay() override;

private:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* MeshComponent;

	UPROPERTY(EditAnywhere, Category = "Health")
	float MaxHealth;

	float CurrentHealth;
};