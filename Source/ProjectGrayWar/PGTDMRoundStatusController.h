#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGTDMRoundStatusController.generated.h"

class UPointLightComponent;
class USceneComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGTDMRoundStatusController : public AActor
{
	GENERATED_BODY()

public:
	APGTDMRoundStatusController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* StatusText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* StatusLight;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|TDM Status")
	bool bShowRoundStatus;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|TDM Status")
	float RefreshInterval;

	float TimeSinceLastRefresh;

	void RefreshStatus();
	FString BuildStatusText() const;
	FString GetPhaseText() const;
	FString GetWinnerText() const;
};
