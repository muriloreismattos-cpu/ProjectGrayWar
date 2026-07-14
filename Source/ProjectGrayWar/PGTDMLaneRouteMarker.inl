#pragma once

#include "PGTDMLaneRouteMarker.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGTDMLaneRouteMarker::APGTDMLaneRouteMarker()
{
	PrimaryActorTick.bCanEverTick = false;

	LaneHeader = TEXT("LANE");
	LaneBody = TEXT("Route");
	LaneColor = FColor(255, 220, 120);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(TEXT("/Engine/BasicShapes/Cube.Cube"));

	MarkerBaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MarkerBaseMesh"));
	MarkerBaseMesh->SetupAttachment(SceneRoot);
	MarkerBaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 12.0f));
	MarkerBaseMesh->SetRelativeScale3D(FVector(1.95f, 0.72f, 0.055f));
	MarkerBaseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ArrowMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ArrowMesh"));
	ArrowMesh->SetupAttachment(SceneRoot);
	ArrowMesh->SetRelativeLocation(FVector(0.0f, -18.0f, 34.0f));
	ArrowMesh->SetRelativeScale3D(FVector(0.38f, 1.15f, 0.055f));
	ArrowMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (CubeMeshObj.Succeeded())
	{
		MarkerBaseMesh->SetStaticMesh(CubeMeshObj.Object);
		ArrowMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	HeaderText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HeaderText"));
	HeaderText->SetupAttachment(SceneRoot);
	HeaderText->SetRelativeLocation(FVector(0.0f, -45.0f, 115.0f));
	HeaderText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	HeaderText->SetHorizontalAlignment(EHTA_Center);
	HeaderText->SetVerticalAlignment(EVRTA_TextCenter);
	HeaderText->SetWorldSize(25.0f);

	BodyText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("BodyText"));
	BodyText->SetupAttachment(SceneRoot);
	BodyText->SetRelativeLocation(FVector(0.0f, -47.0f, 78.0f));
	BodyText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	BodyText->SetHorizontalAlignment(EHTA_Center);
	BodyText->SetVerticalAlignment(EVRTA_TextCenter);
	BodyText->SetWorldSize(16.0f);

	MarkerLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MarkerLight"));
	MarkerLight->SetupAttachment(SceneRoot);
	MarkerLight->SetRelativeLocation(FVector(0.0f, -80.0f, 70.0f));
	MarkerLight->SetIntensity(550.0f);
	MarkerLight->SetAttenuationRadius(320.0f);
}

void APGTDMLaneRouteMarker::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateMarkerVisuals();
}

void APGTDMLaneRouteMarker::BeginPlay()
{
	Super::BeginPlay();
	UpdateMarkerVisuals();
}

void APGTDMLaneRouteMarker::ConfigureLaneMarker(const FString& NewHeader, const FString& NewBody, const FColor& NewColor)
{
	LaneHeader = NewHeader;
	LaneBody = NewBody;
	LaneColor = NewColor;

	UpdateMarkerVisuals();
}

void APGTDMLaneRouteMarker::UpdateMarkerVisuals()
{
	if (HeaderText)
	{
		HeaderText->SetText(FText::FromString(LaneHeader));
		HeaderText->SetTextRenderColor(LaneColor);
	}

	if (BodyText)
	{
		BodyText->SetText(FText::FromString(LaneBody));
		BodyText->SetTextRenderColor(FColor(215, 225, 230));
	}

	if (MarkerLight)
	{
		MarkerLight->SetLightColor(LaneColor);
	}

	// PG TDM lane route marker visuals
}
