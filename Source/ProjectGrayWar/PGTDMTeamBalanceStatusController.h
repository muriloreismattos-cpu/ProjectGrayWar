#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGTDMTeamBalanceStatusController.generated.h"

class UPointLightComponent;
class USceneComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGTDMTeamBalanceStatusController : public AActor
{
	GENERATED_BODY()

public:
	APGTDMTeamBalanceStatusController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* TeamText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* TeamLight;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|TDM Teams")
	bool bShowTeamBalanceStatus;

	UPROPERTY(EditAnywhere, Category = "ProjectGrayWar|TDM Teams")
	float RefreshInterval;

	float TimeSinceLastRefresh;

	void RefreshStatus();
	FString BuildTeamText() const;
};
