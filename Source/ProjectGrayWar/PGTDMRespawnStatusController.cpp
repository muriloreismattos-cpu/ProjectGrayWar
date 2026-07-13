#include "PGTDMRespawnStatusController.h"

#include "PGMultiplayerGameState.h"
#include "PGMultiplayerPlayerState.h"
#include "PGMultiplayerTypes.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/PlayerState.h"

APGTDMRespawnStatusController::APGTDMRespawnStatusController()
{
	PrimaryActorTick.bCanEverTick = true;

	bShowRespawnStatus = true;
	RefreshInterval = 0.10f;
	TimeSinceLastRefresh = 999.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	RespawnText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("RespawnText"));
	RespawnText->SetupAttachment(SceneRoot);
	RespawnText->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
	RespawnText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	RespawnText->SetHorizontalAlignment(EHTA_Center);
	RespawnText->SetVerticalAlignment(EVRTA_TextCenter);
	RespawnText->SetWorldSize(30.0f);
	RespawnText->SetTextRenderColor(FColor(230, 230, 230));
	RespawnText->SetText(FText::FromString(TEXT("RESPAWN STATUS")));

	RespawnLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RespawnLight"));
	RespawnLight->SetupAttachment(SceneRoot);
	RespawnLight->SetRelativeLocation(FVector(0.0f, 0.0f, 70.0f));
	RespawnLight->Intensity = 1600.0f;
	RespawnLight->AttenuationRadius = 500.0f;
	RespawnLight->SetLightColor(FLinearColor(1.0f, 0.72f, 0.42f));
}

void APGTDMRespawnStatusController::BeginPlay()
{
	Super::BeginPlay();
	RefreshStatus();
}

void APGTDMRespawnStatusController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	TimeSinceLastRefresh += DeltaTime;

	if (TimeSinceLastRefresh >= RefreshInterval)
	{
		RefreshStatus();
		TimeSinceLastRefresh = 0.0f;
	}
}

void APGTDMRespawnStatusController::RefreshStatus()
{
	if (!RespawnText)
	{
		return;
	}

	RespawnText->SetVisibility(bShowRespawnStatus);
	RespawnText->SetText(FText::FromString(BuildRespawnText()));

	if (RespawnLight)
	{
		RespawnLight->SetVisibility(bShowRespawnStatus);
	}
}

FString APGTDMRespawnStatusController::BuildRespawnText() const
{
	const APGMultiplayerGameState* PGGameState = GetWorld()
		? GetWorld()->GetGameState<APGMultiplayerGameState>()
		: nullptr;

	if (!PGGameState)
	{
		return TEXT("RESPAWN STATUS\n\nNo multiplayer GameState");
	}

	FString Lines = TEXT("RESPAWN STATUS\n");

	int32 DeadCount = 0;

	for (APlayerState* BasePlayerState : PGGameState->PlayerArray)
	{
		const APGMultiplayerPlayerState* PGPlayerState = Cast<APGMultiplayerPlayerState>(BasePlayerState);

		if (!PGPlayerState)
		{
			continue;
		}

		if (PGPlayerState->IsPlayerAlive())
		{
			continue;
		}

		const FString TeamLabel = PGPlayerState->GetPlayerTeam() == EPGTeam::TeamOne
			? TEXT("T1")
			: PGPlayerState->GetPlayerTeam() == EPGTeam::TeamTwo
				? TEXT("T2")
				: TEXT("N");

		Lines += FString::Printf(
			TEXT("\n[%s] %s  %.1fs"),
			*TeamLabel,
			*PGPlayerState->GetPlayerName(),
			PGPlayerState->GetReplicatedRespawnTimeRemaining()
		);

		DeadCount++;
	}

	if (DeadCount <= 0)
	{
		Lines += TEXT("\nAll players alive");
	}

	return Lines;
}
