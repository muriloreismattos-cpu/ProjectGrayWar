#pragma once

#include "PGTDMArenaSign.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGTDMArenaSign::APGTDMArenaSign()
{
	PrimaryActorTick.bCanEverTick = false;

	SignHeader = TEXT("TDM");
	SignBody = TEXT("Arena");
	SignColor = FColor(180, 210, 255);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	SignMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SignMesh"));
	SignMesh->SetupAttachment(SceneRoot);
	SignMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 70.0f));
	SignMesh->SetRelativeScale3D(FVector(2.65f, 0.075f, 0.82f));
	SignMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(TEXT("/Engine/BasicShapes/Cube.Cube"));

	if (CubeMeshObj.Succeeded())
	{
		SignMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	HeaderText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HeaderText"));
	HeaderText->SetupAttachment(SceneRoot);
	HeaderText->SetRelativeLocation(FVector(0.0f, -18.0f, 104.0f));
	HeaderText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	HeaderText->SetHorizontalAlignment(EHTA_Center);
	HeaderText->SetVerticalAlignment(EVRTA_TextCenter);
	HeaderText->SetWorldSize(27.0f);

	BodyText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("BodyText"));
	BodyText->SetupAttachment(SceneRoot);
	BodyText->SetRelativeLocation(FVector(0.0f, -20.0f, 56.0f));
	BodyText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	BodyText->SetHorizontalAlignment(EHTA_Center);
	BodyText->SetVerticalAlignment(EVRTA_TextCenter);
	BodyText->SetWorldSize(18.0f);

	SignLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("SignLight"));
	SignLight->SetupAttachment(SceneRoot);
	SignLight->SetRelativeLocation(FVector(0.0f, -80.0f, 80.0f));
	SignLight->SetIntensity(650.0f);
	SignLight->SetAttenuationRadius(360.0f);
}

void APGTDMArenaSign::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateSignVisuals();
}

void APGTDMArenaSign::BeginPlay()
{
	Super::BeginPlay();
	UpdateSignVisuals();
}

void APGTDMArenaSign::ConfigureSign(const FString& NewHeader, const FString& NewBody, const FColor& NewColor)
{
	SignHeader = NewHeader;
	SignBody = NewBody;
	SignColor = NewColor;

	UpdateSignVisuals();
}

void APGTDMArenaSign::UpdateSignVisuals()
{
	if (HeaderText)
	{
		HeaderText->SetText(FText::FromString(SignHeader));
		HeaderText->SetTextRenderColor(SignColor);
	}

	if (BodyText)
	{
		BodyText->SetText(FText::FromString(SignBody));
		BodyText->SetTextRenderColor(FColor(215, 225, 230));
	}

	if (SignLight)
	{
		SignLight->SetLightColor(SignColor);
	}

	// PG TDM arena sign visuals
}
