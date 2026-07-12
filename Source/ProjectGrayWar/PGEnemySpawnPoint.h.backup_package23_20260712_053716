#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGEnemySpawnPoint.generated.h"

class UBillboardComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGEnemySpawnPoint : public AActor
{
	GENERATED_BODY()

public:

	APGEnemySpawnPoint();

	virtual void BeginPlay() override;

	FVector GetSpawnLocation() const;
	bool IsSpawnPointEnabled() const;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* SpawnText;

	UPROPERTY(EditAnywhere, Category = "Spawn Point")
	FString SpawnPointName;

	UPROPERTY(EditAnywhere, Category = "Spawn Point")
	bool bEnabled;

	UPROPERTY(EditAnywhere, Category = "Spawn Point")
	float RandomSpawnRadius;

	UPROPERTY(EditAnywhere, Category = "Spawn Point")
	bool bShowText;

	void UpdateSpawnText();
};
