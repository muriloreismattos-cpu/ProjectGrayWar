#pragma once

#include "PGTDMMatchRulesBoard.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGTDMMatchRulesBoard::APGTDMMatchRulesBoard()
{
	PrimaryActorTick.bCanEverTick = false;

	BoardHeader = TEXT("TEAM DEATHMATCH RULES");
	BoardFooter = TEXT("Move with your team. Hold lanes. Rotate after contact.");

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	BoardMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoardMesh"));
	BoardMesh->SetupAttachment(SceneRoot);
	BoardMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 112.0f));
	BoardMesh->SetRelativeScale3D(FVector(5.35f, 0.12f, 1.72f));
	BoardMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(TEXT("/Engine/BasicShapes/Cube.Cube"));

	if (CubeMeshObj.Succeeded())
	{
		BoardMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	HeaderText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HeaderText"));
	HeaderText->SetupAttachment(SceneRoot);
	HeaderText->SetRelativeLocation(FVector(0.0f, -24.0f, 225.0f));
	HeaderText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	HeaderText->SetHorizontalAlignment(EHTA_Center);
	HeaderText->SetVerticalAlignment(EVRTA_TextCenter);
	HeaderText->SetWorldSize(34.0f);
	HeaderText->SetTextRenderColor(FColor(255, 225, 120));

	RulesText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("RulesText"));
	RulesText->SetupAttachment(SceneRoot);
	RulesText->SetRelativeLocation(FVector(0.0f, -26.0f, 128.0f));
	RulesText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	RulesText->SetHorizontalAlignment(EHTA_Center);
	RulesText->SetVerticalAlignment(EVRTA_TextCenter);
	RulesText->SetWorldSize(21.0f);
	RulesText->SetTextRenderColor(FColor(220, 230, 235));

	FooterText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("FooterText"));
	FooterText->SetupAttachment(SceneRoot);
	FooterText->SetRelativeLocation(FVector(0.0f, -28.0f, 36.0f));
	FooterText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	FooterText->SetHorizontalAlignment(EHTA_Center);
	FooterText->SetVerticalAlignment(EVRTA_TextCenter);
	FooterText->SetWorldSize(17.0f);
	FooterText->SetTextRenderColor(FColor(165, 180, 190));

	BoardLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BoardLight"));
	BoardLight->SetupAttachment(SceneRoot);
	BoardLight->SetRelativeLocation(FVector(0.0f, -90.0f, 148.0f));
	BoardLight->SetIntensity(820.0f);
	BoardLight->SetAttenuationRadius(470.0f);
	BoardLight->SetLightColor(FColor(255, 205, 120));
}

void APGTDMMatchRulesBoard::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateBoardVisuals();
}

void APGTDMMatchRulesBoard::BeginPlay()
{
	Super::BeginPlay();
	UpdateBoardVisuals();
}

void APGTDMMatchRulesBoard::UpdateBoardVisuals()
{
	if (HeaderText)
	{
		HeaderText->SetText(FText::FromString(BoardHeader));
	}

	if (RulesText)
	{
		const FString Rules = FString::Printf(
			TEXT("WIN CONDITION    First team to the score target wins\n")
			TEXT("SCORING          Enemy elimination = +1 team score\n")
			TEXT("ROUND FLOW       Warmup -> Match Live -> Post Match\n")
			TEXT("LOADOUTS         Choose class in Warmup; locked during Match Live\n")
			TEXT("FRIENDLY FIRE    Disabled for clean arcade testing\n")
			TEXT("SPAWN SAFETY     Brief protection after respawn")
		);

		// PG TDM match rules board body text
		RulesText->SetText(FText::FromString(Rules));
	}

	if (FooterText)
	{
		FooterText->SetText(FText::FromString(BoardFooter));
	}
}
