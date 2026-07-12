#include "PGExtractionZone.h"

#include "PGCharacter.h"
#include "PGObjectiveZone.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

APGExtractionZone::APGExtractionZone()
{
	PrimaryActorTick.bCanEverTick = true;

	ExtractionName = TEXT("EXTRACTION");
	ExtractionTime = 6.0f;
	ScoreReward = 1200;
	HealthReward = 100.0f;
	ArmorReward = 100.0f;
	bCanExtractOnlyOnce = true;
	bRequireObjectiveBeforeExtraction = true;
	bRequireAllObjectives = false;
	bDecayProgressWhenLockedOrEmpty = true;

	ExtractionProgress = 0.0f;
	bPlayerInside = false;
	bExtracted = false;

	ExtractionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("ExtractionBox"));
	RootComponent = ExtractionBox;

	ExtractionBox->SetBoxExtent(FVector(260.0f, 260.0f, 100.0f));
	ExtractionBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ExtractionBox->SetCollisionObjectType(ECC_WorldDynamic);
	ExtractionBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	ExtractionBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	ExtractionBox->SetGenerateOverlapEvents(true);

	ExtractionMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ExtractionMesh"));
	ExtractionMesh->SetupAttachment(ExtractionBox);
	ExtractionMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ExtractionMesh->SetRelativeScale3D(FVector(5.2f, 5.2f, 0.06f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMeshObj.Succeeded())
	{
		ExtractionMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	ExtractionText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ExtractionText"));
	ExtractionText->SetupAttachment(ExtractionBox);
	ExtractionText->SetRelativeLocation(FVector(0.0f, 0.0f, 150.0f));
	ExtractionText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	ExtractionText->SetHorizontalAlignment(EHTA_Center);
	ExtractionText->SetVerticalAlignment(EVRTA_TextCenter);
	ExtractionText->SetWorldSize(30.0f);
}

void APGExtractionZone::BeginPlay()
{
	Super::BeginPlay();

	UpdateExtractionText();
}

void APGExtractionZone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateExtraction(DeltaTime);
	UpdateExtractionText();
}

void APGExtractionZone::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (bExtracted && bCanExtractOnlyOnce)
	{
		return;
	}

	APGCharacter* PlayerCharacter = Cast<APGCharacter>(OtherActor);

	if (!PlayerCharacter)
	{
		return;
	}

	bPlayerInside = true;
	ExtractingPlayer = PlayerCharacter;

	UE_LOG(LogTemp, Warning, TEXT("Player entered extraction zone"));
}

void APGExtractionZone::NotifyActorEndOverlap(AActor* OtherActor)
{
	Super::NotifyActorEndOverlap(OtherActor);

	APGCharacter* PlayerCharacter = Cast<APGCharacter>(OtherActor);

	if (!PlayerCharacter)
	{
		return;
	}

	if (ExtractingPlayer.Get() == PlayerCharacter)
	{
		bPlayerInside = false;
		ExtractingPlayer = nullptr;

		if (bDecayProgressWhenLockedOrEmpty)
		{
			ExtractionProgress = FMath::Clamp(ExtractionProgress - 0.15f, 0.0f, 1.0f);
		}

		UE_LOG(LogTemp, Warning, TEXT("Player left extraction zone"));
	}
}

bool APGExtractionZone::IsExtracted() const
{
	return bExtracted;
}

bool APGExtractionZone::IsExtractionUnlocked() const
{
	return AreRequiredObjectivesComplete();
}

float APGExtractionZone::GetExtractionProgress01() const
{
	return ExtractionProgress;
}

void APGExtractionZone::UpdateExtraction(float DeltaTime)
{
	if (bExtracted && bCanExtractOnlyOnce)
	{
		return;
	}

	const bool bUnlocked = AreRequiredObjectivesComplete();

	if (!bUnlocked)
	{
		if (bDecayProgressWhenLockedOrEmpty)
		{
			ExtractionProgress = FMath::Clamp(ExtractionProgress - DeltaTime * 0.45f, 0.0f, 1.0f);
		}

		return;
	}

	if (!bPlayerInside || !ExtractingPlayer.IsValid())
	{
		if (bDecayProgressWhenLockedOrEmpty)
		{
			ExtractionProgress = FMath::Clamp(ExtractionProgress - DeltaTime * 0.15f, 0.0f, 1.0f);
		}

		return;
	}

	const float SafeExtractionTime = FMath::Max(0.1f, ExtractionTime);
	ExtractionProgress = FMath::Clamp(ExtractionProgress + DeltaTime / SafeExtractionTime, 0.0f, 1.0f);

	if (ExtractionProgress >= 1.0f)
	{
		CompleteExtraction();
	}
}

void APGExtractionZone::CompleteExtraction()
{
	if (bExtracted && bCanExtractOnlyOnce)
	{
		return;
	}

	bExtracted = true;
	ExtractionProgress = 1.0f;

	APGCharacter* PlayerCharacter = ExtractingPlayer.Get();

	if (PlayerCharacter)
	{
		PlayerCharacter->AddScore(ScoreReward, FString::Printf(TEXT("%s complete"), *ExtractionName));
		PlayerCharacter->AddHealth(HealthReward);
		PlayerCharacter->AddArmor(ArmorReward);
	}

	if (bCanExtractOnlyOnce && ExtractionBox)
	{
		ExtractionBox->SetGenerateOverlapEvents(false);
	}

	UpdateExtractionText();

	UE_LOG(
		LogTemp,
		Error,
		TEXT("MISSION COMPLETE: %s | Score: %d"),
		*ExtractionName,
		ScoreReward
	);
}

bool APGExtractionZone::AreRequiredObjectivesComplete() const
{
	if (!bRequireObjectiveBeforeExtraction)
	{
		return true;
	}

	if (!GetWorld())
	{
		return true;
	}

	TArray<AActor*> ObjectiveActors;
	UGameplayStatics::GetAllActorsOfClass(
		GetWorld(),
		APGObjectiveZone::StaticClass(),
		ObjectiveActors
	);

	if (ObjectiveActors.Num() <= 0)
	{
		// Se o mapa nao tem objetivo, nao trava a extraction.
		return true;
	}

	int32 ObjectiveCount = 0;
	int32 CapturedCount = 0;

	for (AActor* Actor : ObjectiveActors)
	{
		APGObjectiveZone* ObjectiveZone = Cast<APGObjectiveZone>(Actor);

		if (!ObjectiveZone)
		{
			continue;
		}

		ObjectiveCount++;

		if (ObjectiveZone->IsCaptured())
		{
			CapturedCount++;
		}
	}

	if (ObjectiveCount <= 0)
	{
		return true;
	}

	if (bRequireAllObjectives)
	{
		return CapturedCount >= ObjectiveCount;
	}

	return CapturedCount > 0;
}

void APGExtractionZone::UpdateExtractionText()
{
	if (!ExtractionText)
	{
		return;
	}

	const bool bUnlocked = AreRequiredObjectivesComplete();
	FString Label;

	if (bExtracted)
	{
		Label = FString::Printf(
			TEXT("%s\nMISSION COMPLETE\nSCORE +%d"),
			*ExtractionName,
			ScoreReward
		);
	}
	else if (!bUnlocked)
	{
		Label = FString::Printf(
			TEXT("%s\nLOCKED\nSECURE OBJECTIVE FIRST"),
			*ExtractionName
		);
	}
	else if (bPlayerInside)
	{
		Label = FString::Printf(
			TEXT("%s\nEXTRACTING %.0f%%"),
			*ExtractionName,
			ExtractionProgress * 100.0f
		);
	}
	else
	{
		Label = FString::Printf(
			TEXT("%s\nREADY FOR EXTRACTION\n%.0f%%"),
			*ExtractionName,
			ExtractionProgress * 100.0f
		);
	}

	ExtractionText->SetText(FText::FromString(Label));
}
