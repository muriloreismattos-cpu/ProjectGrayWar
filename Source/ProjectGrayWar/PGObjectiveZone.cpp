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
	ProgressDecayMultiplier = 0.65f;
	CaptureScoreReward = 500;
	CaptureHealthReward = 35.0f;
	CaptureArmorReward = 25.0f;
	bCanCaptureOnlyOnce = true;
	bResetWhenPlayerLeaves = false;
	bCountsForMissionFlow = true;

	CaptureProgress = 0.0f;
	bPlayerInside = false;
	bCaptured = false;

	ObjectiveBox = CreateDefaultSubobject<UBoxComponent>(TEXT("ObjectiveBox"));
	RootComponent = ObjectiveBox;

	ObjectiveBox->SetBoxExtent(FVector(220.0f, 220.0f, 100.0f));
	ObjectiveBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ObjectiveBox->SetCollisionObjectType(ECC_WorldDynamic);
	ObjectiveBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	ObjectiveBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	ObjectiveBox->SetGenerateOverlapEvents(true);

	ObjectiveMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ObjectiveMesh"));
	ObjectiveMesh->SetupAttachment(ObjectiveBox);
	ObjectiveMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ObjectiveMesh->SetRelativeScale3D(FVector(4.4f, 4.4f, 0.06f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMeshObj.Succeeded())
	{
		ObjectiveMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	ObjectiveText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ObjectiveText"));
	ObjectiveText->SetupAttachment(ObjectiveBox);
	ObjectiveText->SetRelativeLocation(FVector(0.0f, 0.0f, 145.0f));
	ObjectiveText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	ObjectiveText->SetHorizontalAlignment(EHTA_Center);
	ObjectiveText->SetVerticalAlignment(EVRTA_TextCenter);
	ObjectiveText->SetWorldSize(30.0f);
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

	UE_LOG(LogTemp, Warning, TEXT("Player entered objective: %s"), *ObjectiveName);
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

		UE_LOG(LogTemp, Warning, TEXT("Player left objective: %s"), *ObjectiveName);
	}
}

bool APGObjectiveZone::IsCaptured() const
{
	return bCaptured;
}

float APGObjectiveZone::GetCaptureProgress01() const
{
	return CaptureProgress;
}

FString APGObjectiveZone::GetObjectiveName() const
{
	return ObjectiveName;
}

void APGObjectiveZone::UpdateCapture(float DeltaTime)
{
	if (bCaptured && bCanCaptureOnlyOnce)
	{
		return;
	}

	if (bPlayerInside && CapturingPlayer.IsValid())
	{
		const float SafeCaptureTime = FMath::Max(0.1f, CaptureTime);
		CaptureProgress = FMath::Clamp(CaptureProgress + DeltaTime / SafeCaptureTime, 0.0f, 1.0f);

		if (CaptureProgress >= 1.0f)
		{
			CompleteCapture();
		}

		return;
	}

	if (!bResetWhenPlayerLeaves && !bCaptured)
	{
		CaptureProgress = FMath::Clamp(CaptureProgress - DeltaTime * ProgressDecayMultiplier / FMath::Max(0.1f, CaptureTime), 0.0f, 1.0f);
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
		PlayerCharacter->AddScore(CaptureScoreReward, FString::Printf(TEXT("%s captured"), *ObjectiveName));
		PlayerCharacter->AddHealth(CaptureHealthReward);
		PlayerCharacter->AddArmor(CaptureArmorReward);
	}

	if (bCanCaptureOnlyOnce && ObjectiveBox)
	{
		ObjectiveBox->SetGenerateOverlapEvents(false);
	}

	UpdateObjectiveText();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Objective captured: %s | Score: %d"),
		*ObjectiveName,
		CaptureScoreReward
	);
}

void APGObjectiveZone::UpdateObjectiveText()
{
	if (!ObjectiveText)
	{
		return;
	}

	FString Label;

	if (bCaptured)
	{
		Label = FString::Printf(
			TEXT("%s\nCAPTURED\nEXTRACTION UNLOCKED"),
			*ObjectiveName
		);
	}
	else if (bPlayerInside)
	{
		Label = FString::Printf(
			TEXT("%s\nSECURING %.0f%%"),
			*ObjectiveName,
			CaptureProgress * 100.0f
		);
	}
	else
	{
		Label = FString::Printf(
			TEXT("%s\nSECURE OBJECTIVE\n%.0f%%"),
			*ObjectiveName,
			CaptureProgress * 100.0f
		);
	}

	ObjectiveText->SetText(FText::FromString(Label));
}
