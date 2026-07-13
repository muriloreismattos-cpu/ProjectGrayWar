#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGMultiplayerTypes.h"

#include "PGTeamSpawnPoint.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGTeamSpawnPoint : public AActor
{
	GENERATED_BODY()

public:

	APGTeamSpawnPoint();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer")
	void SetSpawnTeam(EPGTeam NewSpawnTeam);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	EPGTeam GetSpawnTeam() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	FVector GetSpawnLocation() const;

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer")
	FRotator GetSpawnRotation() const;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* SpawnMarkerMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* SpawnLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* SpawnText;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	EPGTeam SpawnTeam;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|Multiplayer")
	bool bShowDebugText;

	void UpdateSpawnVisual();
};
