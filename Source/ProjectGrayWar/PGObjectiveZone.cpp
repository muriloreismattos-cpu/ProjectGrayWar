#include "PGObjectiveZone.h"

#include "PGCharacter.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGObjectiveZone::APGObjectiveZone()
{
	PrimaryActorTick.bCanEverTick = true;

	ObjectiveName = TEXT("SECURE POINT");
	CaptureTime = 5.0f;
	DecaySpeedMultiplier = 0.65f;
	CaptureScoreReward = 500;
	CaptureHealthReward = 35.0f;
	CaptureArmorReward = 25.0f;
	bCanCaptureOnlyOnce = true;
	bResetWhenPlayerLeaves = false;

	CaptureProgress = 0.0f;
	bPlayerInside = false;
	bCaptured = false;

	CaptureBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CaptureBox"));
	RootComponent = CaptureBox;

	CaptureBox->SetBoxExtent(FVector(220.0f, 220.0f, 80.0f));
	CaptureBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CaptureBox->SetCollisionObjectType(ECC_WorldDynamic);
	CaptureBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	CaptureBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	CaptureBox->SetGenerateOverlapEvents(true);

	ZoneMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ZoneMesh"));
	ZoneMesh->SetupAttachment(CaptureBox);
	ZoneMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ZoneMesh->SetRelativeScale3D(FVector(4.4f, 4.4f, 0.05f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMeshObj.Succeeded())
	{
		ZoneMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	ZoneText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ZoneText"));
	ZoneText->SetupAttachment(CaptureBox);
	ZoneText->SetRelativeLocation(FVector(0.0f, 0.0f, 130.0f));
	ZoneText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	ZoneText->SetHorizontalAlignment(EHTA_Center);
	ZoneText->SetVerticalAlignment(EVRTA_TextCenter);
	ZoneText->SetWorldSize(28.0f);
}

void APGObjectiveZone::BeginPlay()
{
	Super::BeginPlay();

	UpdateObjectiveText();
}

void APGObjectiveZone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateCapture(DeltaTime);
	UpdateObjectiveText();
}

void APGObjectiveZone::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (bCaptured && bCanCaptureOnlyOnce)
	{
		return;
	}

	APGCharacter* PlayerCharacter = Cast<APGCharacter>(OtherActor);

	if (!PlayerCharacter)
	{
		return;
	}

	bPlayerInside = true;
	CapturingPlayer = PlayerCharacter;

	UE_LOG(LogTemp, Warning, TEXT("Player entered objective zone: %s"), *ObjectiveName);
}

void APGObjectiveZone::NotifyActorEndOverlap(AActor* OtherActor)
{
	Super::NotifyActorEndOverlap(OtherActor);

	APGCharacter* PlayerCharacter = Cast<APGCharacter>(OtherActor);

	if (!PlayerCharacter)
	{
		return;
	}

	if (CapturingPlayer.Get() == PlayerCharacter)
	{
		bPlayerInside = false;
		CapturingPlayer = nullptr;

		if (bResetWhenPlayerLeaves && !bCaptured)
		{
			CaptureProgress = 0.0f;
		}

		UE_LOG(LogTemp, Warning, TEXT("Player left objective zone: %s"), *ObjectiveName);
	}
}

void APGObjectiveZone::UpdateCapture(float DeltaTime)
{
	if (bCaptured && bCanCaptureOnlyOnce)
	{
		return;
	}

	if (CaptureTime <= 0.0f)
	{
		CaptureTime = 1.0f;
	}

	if (bPlayerInside && CapturingPlayer.IsValid())
	{
		CaptureProgress = FMath::Clamp(CaptureProgress + DeltaTime / CaptureTime, 0.0f, 1.0f);

		if (CaptureProgress >= 1.0f)
		{
			CompleteCapture();
		}

		return;
	}

	if (!bResetWhenPlayerLeaves && CaptureProgress > 0.0f && !bCaptured)
	{
		CaptureProgress = FMath::Clamp(
			CaptureProgress - (DeltaTime / CaptureTime) * DecaySpeedMultiplier,
			0.0f,
			1.0f
		);
	}
}

void APGObjectiveZone::CompleteCapture()
{
	if (bCaptured && bCanCaptureOnlyOnce)
	{
		return;
	}

	bCaptured = true;
	CaptureProgress = 1.0f;

	APGCharacter* PlayerCharacter = CapturingPlayer.Get();

	if (PlayerCharacter)
	{
		PlayerCharacter->AddScore(
			CaptureScoreReward,
			FString::Printf(TEXT("Objective captured: %s"), *ObjectiveName)
		);

		PlayerCharacter->AddHealth(CaptureHealthReward);
		PlayerCharacter->AddArmor(CaptureArmorReward);
	}

	SetCapturedVisual();
	UpdateObjectiveText();

	UE_LOG(
		LogTemp,
		Error,
		TEXT("Objective captured: %s | Score: %d"),
		*ObjectiveName,
		CaptureScoreReward
	);
}

void APGObjectiveZone::UpdateObjectiveText()
{
	if (!ZoneText)
	{
		return;
	}

	FString StateText;

	if (bCaptured)
	{
		StateText = FString::Printf(
			TEXT("%s\nCAPTURED\nReward: +%d score"),
			*ObjectiveName,
			CaptureScoreReward
		);
	}
	else if (bPlayerInside)
	{
		StateText = FString::Printf(
			TEXT("%s\nCAPTURING %.0f%%"),
			*ObjectiveName,
			CaptureProgress * 100.0f
		);
	}
	else
	{
		StateText = FString::Printf(
			TEXT("%s\n%.0f%%"),
			*ObjectiveName,
			CaptureProgress * 100.0f
		);
	}

	ZoneText->SetText(FText::FromString(StateText));
}

void APGObjectiveZone::SetCapturedVisual()
{
	if (ZoneMesh)
	{
		ZoneMesh->SetRelativeScale3D(FVector(4.8f, 4.8f, 0.07f));
	}

	if (bCanCaptureOnlyOnce && CaptureBox)
	{
		CaptureBox->SetGenerateOverlapEvents(false);
	}
}
