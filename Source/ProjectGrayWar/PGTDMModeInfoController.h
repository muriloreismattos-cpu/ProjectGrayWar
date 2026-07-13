#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGTDMModeInfoController.generated.h"

class UPointLightComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGTDMModeInfoController : public AActor
{
	GENERATED_BODY()

public:

	APGTDMModeInfoController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* InfoLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* InfoText;

	UPROPERTY(EditAnywhere, Category = "TDM Info")
	bool bShowInfo;

	UPROPERTY(EditAnywhere, Category = "TDM Info")
	float RefreshInterval;

	float NextRefreshTime;

	void UpdateInfoText();
	FString BuildPhaseLine() const;
	FString BuildWinnerLine() const;
};
