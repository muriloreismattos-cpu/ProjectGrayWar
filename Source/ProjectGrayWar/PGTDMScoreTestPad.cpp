#include "PGTDMScoreTestPad.h"

#include "PGMultiplayerGameMode.h"
#include "PGMultiplayerGameState.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

APGTDMScoreTestPad::APGTDMScoreTestPad()
{
	PrimaryActorTick.bCanEverTick = false;

	AwardingTeam = EPGTeam::TeamOne;
	bOnlyTriggerDuringMatch = true;
	bShowDebugText = true;
	TriggerCooldown = 1.0f;
	LastTriggerTime = -9999.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(SceneRoot);
	TriggerBox->SetBoxExtent(FVector(140.0f, 140.0f, 90.0f));
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerBox->SetGenerateOverlapEvents(true);

	PadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadMesh"));
	PadMesh->SetupAttachment(SceneRoot);
	PadMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 8.0f));
	PadMesh->SetRelativeScale3D(FVector(1.6f, 1.6f, 0.08f));
	PadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(TEXT("/Engine/BasicShapes/Cube.Cube"));

	if (CubeMeshObj.Succeeded())
	{
		PadMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	PadLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PadLight"));
	PadLight->SetupAttachment(SceneRoot);
	PadLight->SetRelativeLocation(FVector(0.0f, 0.0f, 110.0f));
	PadLight->SetIntensity(1800.0f);
	PadLight->SetAttenuationRadius(420.0f);

	PadText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("PadText"));
	PadText->SetupAttachment(SceneRoot);
	PadText->SetRelativeLocation(FVector(0.0f, 0.0f, 205.0f));
	PadText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	PadText->SetHorizontalAlignment(EHTA_Center);
	PadText->SetVerticalAlignment(EVRTA_TextCenter);
	PadText->SetWorldSize(22.0f);
}

void APGTDMScoreTestPad::BeginPlay()
{
	Super::BeginPlay();

	UpdatePadVisual();

	UE_LOG(LogTemp, Warning, TEXT("TDM score test pad online | AwardingTeam: %d"), static_cast<int32>(AwardingTeam));
}

void APGTDMScoreTestPad::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	TryAwardDebugKill(OtherActor);
}

void APGTDMScoreTestPad::SetAwardingTeam(EPGTeam NewAwardingTeam)
{
	AwardingTeam = NewAwardingTeam;
	UpdatePadVisual();
}

EPGTeam APGTDMScoreTestPad::GetAwardingTeam() const
{
	return AwardingTeam;
}

void APGTDMScoreTestPad::TryAwardDebugKill(AActor* OtherActor)
{
	if (!HasAuthority() || !GetWorld())
	{
		return;
	}

	APawn* VictimPawn = Cast<APawn>(OtherActor);

	if (!VictimPawn)
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now - LastTriggerTime < TriggerCooldown)
	{
		return;
	}

	APGMultiplayerGameState* PGGameState = GetWorld()->GetGameState<APGMultiplayerGameState>();

	if (bOnlyTriggerDuringMatch)
	{
		if (!PGGameState || PGGameState->GetMatchPhase() != EPGMultiplayerMatchPhase::InProgress)
		{
			return;
		}
	}

	APGMultiplayerGameMode* PGGameMode = Cast<APGMultiplayerGameMode>(UGameplayStatics::GetGameMode(this));

	if (!PGGameMode)
	{
		return;
	}

	LastTriggerTime = Now;

	PGGameMode->DebugAwardTeamKill(AwardingTeam, VictimPawn->GetController());

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("TDM score test pad triggered | AwardingTeam: %d | Victim: %s"),
		static_cast<int32>(AwardingTeam),
		*GetNameSafe(VictimPawn)
	);
}

void APGTDMScoreTestPad::UpdatePadVisual()
{
	FLinearColor PadColor = FLinearColor(0.75f, 0.75f, 0.75f, 1.0f);

	if (AwardingTeam == EPGTeam::TeamOne)
	{
		PadColor = FLinearColor(0.05f, 0.35f, 1.0f, 1.0f);
	}
	else if (AwardingTeam == EPGTeam::TeamTwo)
	{
		PadColor = FLinearColor(1.0f, 0.12f, 0.04f, 1.0f);
	}

	if (PadLight)
	{
		PadLight->SetLightColor(PadColor);
	}

	if (PadText)
	{
		PadText->SetVisibility(bShowDebugText, true);
		PadText->SetText(FText::FromString(GetTeamLabel()));
	}
}

FString APGTDMScoreTestPad::GetTeamLabel() const
{
	if (AwardingTeam == EPGTeam::TeamOne)
	{
		return TEXT("DEBUG KILL PAD\nTEAM ONE SCORES");
	}

	if (AwardingTeam == EPGTeam::TeamTwo)
	{
		return TEXT("DEBUG KILL PAD\nTEAM TWO SCORES");
	}

	return TEXT("DEBUG KILL PAD\nNO TEAM");
}
