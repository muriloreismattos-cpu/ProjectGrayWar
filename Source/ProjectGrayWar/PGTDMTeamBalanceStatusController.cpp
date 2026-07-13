#include "PGTDMTeamBalanceStatusController.h"

#include "PGMultiplayerGameState.h"
#include "PGMultiplayerPlayerState.h"
#include "PGMultiplayerTypes.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/PlayerState.h"

APGTDMTeamBalanceStatusController::APGTDMTeamBalanceStatusController()
{
	PrimaryActorTick.bCanEverTick = true;

	bShowTeamBalanceStatus = true;
	RefreshInterval = 0.25f;
	TimeSinceLastRefresh = 999.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	TeamText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("TeamText"));
	TeamText->SetupAttachment(SceneRoot);
	TeamText->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
	TeamText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	TeamText->SetHorizontalAlignment(EHTA_Center);
	TeamText->SetVerticalAlignment(EVRTA_TextCenter);
	TeamText->SetWorldSize(27.0f);
	TeamText->SetTextRenderColor(FColor(230, 230, 230));
	TeamText->SetText(FText::FromString(TEXT("TEAM BALANCE")));

	TeamLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TeamLight"));
	TeamLight->SetupAttachment(SceneRoot);
	TeamLight->SetRelativeLocation(FVector(0.0f, 0.0f, 70.0f));
	TeamLight->Intensity = 1700.0f;
	TeamLight->AttenuationRadius = 520.0f;
	TeamLight->SetLightColor(FLinearColor(0.55f, 0.72f, 1.0f));
}

void APGTDMTeamBalanceStatusController::BeginPlay()
{
	Super::BeginPlay();
	RefreshStatus();
}

void APGTDMTeamBalanceStatusController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	TimeSinceLastRefresh += DeltaTime;

	if (TimeSinceLastRefresh >= RefreshInterval)
	{
		RefreshStatus();
		TimeSinceLastRefresh = 0.0f;
	}
}

void APGTDMTeamBalanceStatusController::RefreshStatus()
{
	if (!TeamText)
	{
		return;
	}

	TeamText->SetVisibility(bShowTeamBalanceStatus);
	TeamText->SetText(FText::FromString(BuildTeamText()));

	if (TeamLight)
	{
		TeamLight->SetVisibility(bShowTeamBalanceStatus);
	}
}

FString APGTDMTeamBalanceStatusController::BuildTeamText() const
{
	const APGMultiplayerGameState* PGGameState = GetWorld()
		? GetWorld()->GetGameState<APGMultiplayerGameState>()
		: nullptr;

	if (!PGGameState)
	{
		return TEXT("TEAM BALANCE\n\nNo multiplayer GameState");
	}

	TArray<FString> TeamOneNames;
	TArray<FString> TeamTwoNames;
	TArray<FString> NeutralNames;

	for (APlayerState* BasePlayerState : PGGameState->PlayerArray)
	{
		const APGMultiplayerPlayerState* PGPlayerState = Cast<APGMultiplayerPlayerState>(BasePlayerState);

		if (!PGPlayerState)
		{
			continue;
		}

		const FString PlayerName = PGPlayerState->GetPlayerName().IsEmpty()
			? TEXT("Player")
			: PGPlayerState->GetPlayerName();

		switch (PGPlayerState->GetPlayerTeam())
		{
		case EPGTeam::TeamOne:
			TeamOneNames.Add(PlayerName);
			break;
		case EPGTeam::TeamTwo:
			TeamTwoNames.Add(PlayerName);
			break;
		default:
			NeutralNames.Add(PlayerName);
			break;
		}
	}

	FString Text = FString::Printf(
		TEXT("TEAM BALANCE\n\nTEAM ONE (%d)\n"),
		TeamOneNames.Num()
	);

	for (const FString& Name : TeamOneNames)
	{
		Text += FString::Printf(TEXT("- %s\n"), *Name);
	}

	Text += FString::Printf(TEXT("\nTEAM TWO (%d)\n"), TeamTwoNames.Num());

	for (const FString& Name : TeamTwoNames)
	{
		Text += FString::Printf(TEXT("- %s\n"), *Name);
	}

	if (NeutralNames.Num() > 0)
	{
		Text += FString::Printf(TEXT("\nNEUTRAL (%d)\n"), NeutralNames.Num());

		for (const FString& Name : NeutralNames)
		{
			Text += FString::Printf(TEXT("- %s\n"), *Name);
		}
	}

	return Text;
}
