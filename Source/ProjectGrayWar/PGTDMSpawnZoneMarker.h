#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGTDMSpawnZoneMarker.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGTDMSpawnZoneMarker : public AActor
{
	GENERATED_BODY()

public:
	APGTDMSpawnZoneMarker();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|TDM|Spawn Zone")
	void ConfigureSpawnZoneMarker(const FString& NewHeader, const FString& NewBody, const FColor& NewColor);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* BaseRingMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* PillarMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* HeaderText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* BodyText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* ZoneLight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Spawn Zone")
	FString ZoneHeader;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Spawn Zone")
	FString ZoneBody;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Spawn Zone")
	FColor ZoneColor;

	void UpdateMarkerVisuals();
};
