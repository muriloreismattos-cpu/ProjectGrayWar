#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGTDMLaneRouteMarker.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGTDMLaneRouteMarker : public AActor
{
	GENERATED_BODY()

public:
	APGTDMLaneRouteMarker();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "ProjectGrayWar|TDM|Lane Marker")
	void ConfigureLaneMarker(const FString& NewHeader, const FString& NewBody, const FColor& NewColor);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* MarkerBaseMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UStaticMeshComponent* ArrowMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* HeaderText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* BodyText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* MarkerLight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Lane Marker")
	FString LaneHeader;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Lane Marker")
	FString LaneBody;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Lane Marker")
	FColor LaneColor;

	void UpdateMarkerVisuals();
};
