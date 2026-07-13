#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGTDMRespawnStatusController.generated.h"

class UPointLightComponent;
class USceneComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGTDMRespawnStatusController : public AActor
{
	GENERATED_BODY()

public:
	APGTDMRespawnStatusController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* RespawnText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* RespawnLight;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|TDM Respawn")
	bool bShowRespawnStatus;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|TDM Respawn")
	float RefreshInterval;

	float TimeSinceLastRefresh;

	void RefreshStatus();
	FString BuildRespawnText() const;
};
