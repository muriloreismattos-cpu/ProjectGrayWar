#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGMultiplayerTypes.h"

#include "PGTDMLoadoutSelectPad.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UPointLightComponent;

UCLASS()
class PROJECTGRAYWAR_API APGTDMLoadoutSelectPad : public AActor
{
	GENERATED_BODY()

public:
	APGTDMLoadoutSelectPad();

	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|Multiplayer|Loadout")
	void SetPadLoadout(EPGTDMLoadout NewLoadout);

	UFUNCTION(BlueprintPure, Category = "ProjectGrayWar|Multiplayer|Loadout")
	EPGTDMLoadout GetPadLoadout() const;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* PadMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UBoxComponent* TriggerBox;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* LabelText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* PadLight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer|Loadout")
	EPGTDMLoadout PadLoadout;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer|Loadout")
	bool bOnlyChangeLoadoutDuringWarmup;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer|Loadout")
	float RepeatSelectionCooldownSeconds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|Multiplayer|Loadout")
	FVector PadScale;

	TMap<TWeakObjectPtr<AController>, float> LastSelectionTimeByController;

	UFUNCTION()
	void HandleTriggerBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	void ApplyLoadoutToActor(AActor* OtherActor);
	void UpdateVisuals();

	FString GetLoadoutLabel() const;
	FColor GetLoadoutColor() const;
};
