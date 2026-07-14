#pragma once

#include "PGTDMSpawnZoneMarker.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGTDMSpawnZoneMarker::APGTDMSpawnZoneMarker()
{
	PrimaryActorTick.bCanEverTick = false;

	ZoneHeader = TEXT("SPAWN");
	ZoneBody = TEXT("Protected regroup area");
	ZoneColor = FColor(180, 220, 255);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMeshObj(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	BaseRingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseRingMesh"));
	BaseRingMesh->SetupAttachment(SceneRoot);
	BaseRingMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 7.0f));
	BaseRingMesh->SetRelativeScale3D(FVector(4.35f, 4.35f, 0.035f));
	BaseRingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PillarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PillarMesh"));
	PillarMesh->SetupAttachment(SceneRoot);
	PillarMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 98.0f));
	PillarMesh->SetRelativeScale3D(FVector(0.18f, 0.18f, 1.55f));
	PillarMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (CylinderMeshObj.Succeeded())
	{
		BaseRingMesh->SetStaticMesh(CylinderMeshObj.Object);
		PillarMesh->SetStaticMesh(CylinderMeshObj.Object);
	}

	HeaderText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HeaderText"));
	HeaderText->SetupAttachment(SceneRoot);
	HeaderText->SetRelativeLocation(FVector(0.0f, -28.0f, 205.0f));
	HeaderText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	HeaderText->SetHorizontalAlignment(EHTA_Center);
	HeaderText->SetVerticalAlignment(EVRTA_TextCenter);
	HeaderText->SetWorldSize(32.0f);

	BodyText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("BodyText"));
	BodyText->SetupAttachment(SceneRoot);
	BodyText->SetRelativeLocation(FVector(0.0f, -30.0f, 165.0f));
	BodyText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	BodyText->SetHorizontalAlignment(EHTA_Center);
	BodyText->SetVerticalAlignment(EVRTA_TextCenter);
	BodyText->SetWorldSize(19.0f);

	ZoneLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ZoneLight"));
	ZoneLight->SetupAttachment(SceneRoot);
	ZoneLight->SetRelativeLocation(FVector(0.0f, 0.0f, 125.0f));
	ZoneLight->SetIntensity(1050.0f);
	ZoneLight->SetAttenuationRadius(540.0f);
}

void APGTDMSpawnZoneMarker::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateMarkerVisuals();
}

void APGTDMSpawnZoneMarker::BeginPlay()
{
	Super::BeginPlay();
	UpdateMarkerVisuals();
}

void APGTDMSpawnZoneMarker::ConfigureSpawnZoneMarker(const FString& NewHeader, const FString& NewBody, const FColor& NewColor)
{
	ZoneHeader = NewHeader;
	ZoneBody = NewBody;
	ZoneColor = NewColor;

	UpdateMarkerVisuals();
}

void APGTDMSpawnZoneMarker::UpdateMarkerVisuals()
{
	if (HeaderText)
	{
		HeaderText->SetText(FText::FromString(ZoneHeader));
		HeaderText->SetTextRenderColor(ZoneColor);
	}

	if (BodyText)
	{
		BodyText->SetText(FText::FromString(ZoneBody));
		BodyText->SetTextRenderColor(FColor(220, 230, 235));
	}

	if (ZoneLight)
	{
		ZoneLight->SetLightColor(ZoneColor);
	}

	// PG TDM spawn zone marker visuals
}
