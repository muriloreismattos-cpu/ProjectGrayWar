#include "PGCheckpointZone.h"

#include "PGCharacter.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGCheckpointZone::APGCheckpointZone()
{
	PrimaryActorTick.bCanEverTick = false;

	CheckpointName = TEXT("CHECKPOINT");
	RespawnOffset = FVector(0.0f, 0.0f, 90.0f);
	ScoreReward = 150;
	HealthReward = 25.0f;
	bCanActivateOnlyOnce = true;
	bActivated = false;

	CheckpointBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CheckpointBox"));
	RootComponent = CheckpointBox;

	CheckpointBox->SetBoxExtent(FVector(170.0f, 170.0f, 90.0f));
	CheckpointBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CheckpointBox->SetCollisionObjectType(ECC_WorldDynamic);
	CheckpointBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	CheckpointBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	CheckpointBox->SetGenerateOverlapEvents(true);

	CheckpointMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CheckpointMesh"));
	CheckpointMesh->SetupAttachment(CheckpointBox);
	CheckpointMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CheckpointMesh->SetRelativeScale3D(FVector(3.4f, 3.4f, 0.06f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMeshObj.Succeeded())
	{
		CheckpointMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	CheckpointText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("CheckpointText"));
	CheckpointText->SetupAttachment(CheckpointBox);
	CheckpointText->SetRelativeLocation(FVector(0.0f, 0.0f, 125.0f));
	CheckpointText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	CheckpointText->SetHorizontalAlignment(EHTA_Center);
	CheckpointText->SetVerticalAlignment(EVRTA_TextCenter);
	CheckpointText->SetWorldSize(25.0f);
}

void APGCheckpointZone::BeginPlay()
{
	Super::BeginPlay();

	UpdateCheckpointText();
}

void APGCheckpointZone::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (bActivated && bCanActivateOnlyOnce)
	{
		return;
	}

	APGCharacter* PlayerCharacter = Cast<APGCharacter>(OtherActor);

	if (!PlayerCharacter)
	{
		return;
	}

	ActivateCheckpoint(PlayerCharacter);
}

void APGCheckpointZone::ActivateCheckpoint(APGCharacter* PlayerCharacter)
{
	if (!PlayerCharacter)
	{
		return;
	}

	bActivated = true;

	PlayerCharacter->SetRespawnPoint(GetActorLocation() + RespawnOffset, GetActorRotation());
	PlayerCharacter->AddScore(ScoreReward, FString::Printf(TEXT("%s saved"), *CheckpointName));
	PlayerCharacter->AddHealth(HealthReward);

	if (bCanActivateOnlyOnce && CheckpointBox)
	{
		CheckpointBox->SetGenerateOverlapEvents(false);
	}

	UpdateCheckpointText();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Checkpoint activated: %s"),
		*CheckpointName
	);
}

void APGCheckpointZone::UpdateCheckpointText()
{
	if (!CheckpointText)
	{
		return;
	}

	const FString Label = bActivated
		? FString::Printf(TEXT("%s\nSAVED"), *CheckpointName)
		: FString::Printf(TEXT("%s\nENTER TO SAVE"), *CheckpointName);

	CheckpointText->SetText(FText::FromString(Label));
}
