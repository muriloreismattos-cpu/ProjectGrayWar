#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGBattlefieldPropsSpawner.generated.h"

class UStaticMesh;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGBattlefieldPropsSpawner : public AActor
{
	GENERATED_BODY()

public:

	APGBattlefieldPropsSpawner();

	virtual void BeginPlay() override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* PropsText;

	UPROPERTY(EditAnywhere, Category = "Props")
	bool bSpawnOnBeginPlay;

	UPROPERTY(EditAnywhere, Category = "Props")
	bool bSpawnExtraCover;

	UPROPERTY(EditAnywhere, Category = "Props")
	bool bSpawnBarbedWire;

	UPROPERTY(EditAnywhere, Category = "Props")
	bool bSpawnRubble;

	UPROPERTY(EditAnywhere, Category = "Props")
	float PropsScale;

	UPROPERTY()
	UStaticMesh* CubeMesh;

	void SpawnBattlefieldProps();
	void SpawnExtraCover();
	void SpawnBarbedWire();
	void SpawnRubble();

	AActor* SpawnStaticBlock(const FString& Label, const FVector& LocalLocation, const FRotator& LocalRotation, const FVector& Scale);
	FVector ToWorld(const FVector& LocalLocation) const;
	FRotator ToWorldRotation(const FRotator& LocalRotation) const;
};
