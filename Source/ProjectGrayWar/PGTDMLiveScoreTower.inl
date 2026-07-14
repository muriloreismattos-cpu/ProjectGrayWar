#pragma once

#include "PGTDMLiveScoreTower.h"

#include "PGMultiplayerGameState.h"
#include "PGMultiplayerTypes.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

APGTDMLiveScoreTower::APGTDMLiveScoreTower()
{
	PrimaryActorTick.bCanEverTick = true;

	UpdateInterval = 0.18f;
	UpdateAccumulator = 0.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	TowerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TowerMesh"));
	TowerMesh->SetupAttachment(SceneRoot);
	TowerMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 126.0f));
	TowerMesh->SetRelativeScale3D(FVector(2.45f, 0.16f, 2.15f));
	TowerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(TEXT("/Engine/BasicShapes/Cube.Cube"));

	if (CubeMeshObj.Succeeded())
	{
		TowerMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	HeaderText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HeaderText"));
	HeaderText->SetupAttachment(SceneRoot);
	HeaderText->SetRelativeLocation(FVector(0.0f, -28.0f, 250.0f));
	HeaderText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	HeaderText->SetHorizontalAlignment(EHTA_Center);
	HeaderText->SetVerticalAlignment(EVRTA_TextCenter);
	HeaderText->SetWorldSize(30.0f);
	HeaderText->SetTextRenderColor(FColor(255, 230, 120));

	ScoreText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ScoreText"));
	ScoreText->SetupAttachment(SceneRoot);
	ScoreText->SetRelativeLocation(FVector(0.0f, -30.0f, 176.0f));
	ScoreText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	ScoreText->SetHorizontalAlignment(EHTA_Center);
	ScoreText->SetVerticalAlignment(EVRTA_TextCenter);
	ScoreText->SetWorldSize(42.0f);
	ScoreText->SetTextRenderColor(FColor(235, 240, 245));

	GoalText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("GoalText"));
	GoalText->SetupAttachment(SceneRoot);
	GoalText->SetRelativeLocation(FVector(0.0f, -31.0f, 108.0f));
	GoalText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	GoalText->SetHorizontalAlignment(EHTA_Center);
	GoalText->SetVerticalAlignment(EVRTA_TextCenter);
	GoalText->SetWorldSize(21.0f);
	GoalText->SetTextRenderColor(FColor(185, 205, 215));

	LeaderText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LeaderText"));
	LeaderText->SetupAttachment(SceneRoot);
	LeaderText->SetRelativeLocation(FVector(0.0f, -32.0f, 58.0f));
	LeaderText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	LeaderText->SetHorizontalAlignment(EHTA_Center);
	LeaderText->SetVerticalAlignment(EVRTA_TextCenter);
	LeaderText->SetWorldSize(18.0f);
	LeaderText->SetTextRenderColor(FColor(180, 220, 255));

	TowerLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TowerLight"));
	TowerLight->SetupAttachment(SceneRoot);
	TowerLight->SetRelativeLocation(FVector(0.0f, -110.0f, 145.0f));
	TowerLight->SetIntensity(970.0f);
	TowerLight->SetAttenuationRadius(520.0f);
	TowerLight->SetLightColor(FColor(255, 220, 140));
}

void APGTDMLiveScoreTower::BeginPlay()
{
	Super::BeginPlay();
	UpdateScoreTowerVisuals();
}

void APGTDMLiveScoreTower::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateAccumulator += DeltaSeconds;

	if (UpdateAccumulator < UpdateInterval)
	{
		return;
	}

	UpdateAccumulator = 0.0f;
	UpdateScoreTowerVisuals();
}

void APGTDMLiveScoreTower::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateScoreTowerVisuals();
}

void APGTDMLiveScoreTower::UpdateScoreTowerVisuals()
{
	const APGMultiplayerGameState* PGGameState = GetWorld() ? GetWorld()->GetGameState<APGMultiplayerGameState>() : nullptr;

	if (HeaderText)
	{
		HeaderText->SetText(FText::FromString(TEXT("LIVE TDM SCORE")));
	}

	if (!PGGameState)
	{
		if (ScoreText)
		{
			ScoreText->SetText(FText::FromString(TEXT("0  -  0")));
		}

		if (GoalText)
		{
			GoalText->SetText(FText::FromString(TEXT("Waiting for GameState")));
		}

		if (LeaderText)
		{
			LeaderText->SetText(FText::FromString(TEXT("Leader: Tied")));
		}

		return;
	}

	const int32 TeamOneScore = PGGameState->GetTeamScore(EPGTeam::TeamOne);
	const int32 TeamTwoScore = PGGameState->GetTeamScore(EPGTeam::TeamTwo);
	const int32 TargetScore = PGGameState->GetVictoryTargetScore();
	const int32 TeamOneRemaining = PGGameState->GetScoreRemainingForTeam(EPGTeam::TeamOne);
	const int32 TeamTwoRemaining = PGGameState->GetScoreRemainingForTeam(EPGTeam::TeamTwo);

	if (ScoreText)
	{
		ScoreText->SetText(
			FText::FromString(
				FString::Printf(TEXT("T1  %d  -  %d  T2"), TeamOneScore, TeamTwoScore)
			)
		);
	}

	if (GoalText)
	{
		GoalText->SetText(
			FText::FromString(
				FString::Printf(TEXT("Goal %d  |  T1 needs %d  |  T2 needs %d"), TargetScore, TeamOneRemaining, TeamTwoRemaining)
			)
		);
	}

	if (LeaderText)
	{
		LeaderText->SetText(
			FText::FromString(
				FString::Printf(TEXT("Leader: %s  |  Lead: %d"), *PGGameState->GetLeadingTeamDisplayName(), PGGameState->GetScoreLeadAmount())
			)
		);
	}

	// PG TDM live score tower updated
}
