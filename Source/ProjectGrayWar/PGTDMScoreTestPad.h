#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGMultiplayerTypes.h"

#include "PGTDMScoreTestPad.generated.h"

class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGTDMScoreTestPad : public AActor
{
	GENERATED_BODY()

public:

	APGTDMScoreTestPad();

	virtual void BeginPlay() override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|TDM Debug")
	void SetAwardingTeam(EPGTeam NewAwardingTeam);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|TDM Debug")
	EPGTeam GetAwardingTeam() const;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UBoxComponent* TriggerBox;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* PadMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* PadLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* PadText;

	UPROPERTY(EditAnywhere, Category = "TDM Score Test")
	EPGTeam AwardingTeam;

	UPROPERTY(EditAnywhere, Category = "TDM Score Test")
	bool bOnlyTriggerDuringMatch;

	UPROPERTY(EditAnywhere, Category = "TDM Score Test")
	bool bShowDebugText;

	UPROPERTY(EditAnywhere, Category = "TDM Score Test")
	float TriggerCooldown;

	float LastTriggerTime;

	void TryAwardDebugKill(AActor* OtherActor);
	void UpdatePadVisual();

	FString GetTeamLabel() const;
};
