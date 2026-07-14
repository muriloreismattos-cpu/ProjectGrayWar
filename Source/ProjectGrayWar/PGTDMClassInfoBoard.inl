#pragma once

#include "PGTDMClassInfoBoard.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGTDMClassInfoBoard::APGTDMClassInfoBoard()
{
	PrimaryActorTick.bCanEverTick = false;

	BoardHeader = TEXT("TDM LOADOUTS");
	BoardFooter = TEXT("Choose during WARMUP. Locked during MATCH LIVE.");

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	BoardMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoardMesh"));
	BoardMesh->SetupAttachment(SceneRoot);
	BoardMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 105.0f));
	BoardMesh->SetRelativeScale3D(FVector(4.7f, 0.12f, 1.55f));
	BoardMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(TEXT("/Engine/BasicShapes/Cube.Cube"));

	if (CubeMeshObj.Succeeded())
	{
		BoardMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	HeaderText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HeaderText"));
	HeaderText->SetupAttachment(SceneRoot);
	HeaderText->SetRelativeLocation(FVector(0.0f, -22.0f, 205.0f));
	HeaderText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	HeaderText->SetHorizontalAlignment(EHTA_Center);
	HeaderText->SetVerticalAlignment(EVRTA_TextCenter);
	HeaderText->SetWorldSize(34.0f);
	HeaderText->SetTextRenderColor(FColor(255, 230, 140));

	BodyText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("BodyText"));
	BodyText->SetupAttachment(SceneRoot);
	BodyText->SetRelativeLocation(FVector(0.0f, -24.0f, 120.0f));
	BodyText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	BodyText->SetHorizontalAlignment(EHTA_Center);
	BodyText->SetVerticalAlignment(EVRTA_TextCenter);
	BodyText->SetWorldSize(22.0f);
	BodyText->SetTextRenderColor(FColor(220, 230, 235));

	FooterText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("FooterText"));
	FooterText->SetupAttachment(SceneRoot);
	FooterText->SetRelativeLocation(FVector(0.0f, -25.0f, 32.0f));
	FooterText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	FooterText->SetHorizontalAlignment(EHTA_Center);
	FooterText->SetVerticalAlignment(EVRTA_TextCenter);
	FooterText->SetWorldSize(17.0f);
	FooterText->SetTextRenderColor(FColor(160, 180, 190));

	BoardLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BoardLight"));
	BoardLight->SetupAttachment(SceneRoot);
	BoardLight->SetRelativeLocation(FVector(0.0f, -85.0f, 150.0f));
	BoardLight->SetIntensity(850.0f);
	BoardLight->SetAttenuationRadius(430.0f);
	BoardLight->SetLightColor(FColor(120, 170, 255));
}

void APGTDMClassInfoBoard::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateBoardVisuals();
}

void APGTDMClassInfoBoard::BeginPlay()
{
	Super::BeginPlay();
	UpdateBoardVisuals();
}

void APGTDMClassInfoBoard::UpdateBoardVisuals()
{
	if (HeaderText)
	{
		HeaderText->SetText(FText::FromString(BoardHeader));
	}

	if (BodyText)
	{
		const FString Body = FString::Printf(
			TEXT("ASSAULT    HP 100  ARMOR 25  SPEED 600   | Balanced rifleman\n")
			TEXT("SMG        HP  90  ARMOR 10  SPEED 665   | Fast CQB pressure\n")
			TEXT("MARKSMAN   HP 100  ARMOR  5  SPEED 565   | Precision lane holder\n")
			TEXT("SUPPORT    HP 115  ARMOR 35  SPEED 535   | Armored anchor")
		);

		// PG TDM class board body text
		BodyText->SetText(FText::FromString(Body));
	}

	if (FooterText)
	{
		FooterText->SetText(FText::FromString(BoardFooter));
	}
}
