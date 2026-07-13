#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGMultiplayerScoreboardDebugController.generated.h"

class UPointLightComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGMultiplayerScoreboardDebugController : public AActor
{
	GENERATED_BODY()

public:

	APGMultiplayerScoreboardDebugController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* ScoreboardLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* ScoreboardText;

	UPROPERTY(EditAnywhere, Category = "Scoreboard Debug")
	bool bShowScoreboard;

	UPROPERTY(EditAnywhere, Category = "Scoreboard Debug")
	float RefreshInterval;

	float NextRefreshTime;

	void UpdateScoreboardText();
	FString BuildPhaseString() const;
};
