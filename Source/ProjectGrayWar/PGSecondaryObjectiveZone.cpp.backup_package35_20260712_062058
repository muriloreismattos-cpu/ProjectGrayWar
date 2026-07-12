#include "PGSecondaryObjectiveZone.h"

#include "PGCharacter.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGSecondaryObjectiveZone::APGSecondaryObjectiveZone()
{
	PrimaryActorTick.bCanEverTick = true;

	ObjectiveName = TEXT("DESTROY RADIO");
	ObjectiveActionText = TEXT("HOLD POSITION");
	CompletionTime = 4.0f;
	ProgressDecayMultiplier = 0.45f;
	ScoreReward = 650;
	AmmoReward = 50;
	FragReward = 1;
	ArmorReward = 30.0f;
	bCanCompleteOnlyOnce = true;

	Progress = 0.0f;
	bPlayerInside = false;
	bCompleted = false;

	ObjectiveBox = CreateDefaultSubobject<UBoxComponent>(TEXT("SecondaryObjectiveBox"));
	RootComponent = ObjectiveBox;

	ObjectiveBox->SetBoxExtent(FVector(155.0f, 155.0f, 95.0f));
	ObjectiveBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ObjectiveBox->SetCollisionObjectType(ECC_WorldDynamic);
	ObjectiveBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	ObjectiveBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	ObjectiveBox->SetGenerateOverlapEvents(true);

	ObjectiveMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ObjectiveMesh"));
	ObjectiveMesh->SetupAttachment(ObjectiveBox);
	ObjectiveMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ObjectiveMesh->SetRelativeScale3D(FVector(0.95f, 0.65f, 0.65f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMeshObj.Succeeded())
	{
		ObjectiveMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	ObjectiveLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ObjectiveLight"));
	ObjectiveLight->SetupAttachment(ObjectiveBox);
	ObjectiveLight->SetRelativeLocation(FVector(0.0f, 0.0f, 110.0f));
	ObjectiveLight->SetLightColor(FLinearColor(1.0f, 0.6f, 0.05f, 1.0f));
	ObjectiveLight->SetIntensity(1300.0f);
	ObjectiveLight->SetAttenuationRadius(380.0f);

	ObjectiveText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ObjectiveText"));
	ObjectiveText->SetupAttachment(ObjectiveBox);
	ObjectiveText->SetRelativeLocation(FVector(0.0f, 0.0f, 180.0f));
	ObjectiveText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	ObjectiveText->SetHorizontalAlignment(EHTA_Center);
	ObjectiveText->SetVerticalAlignment(EVRTA_TextCenter);
	ObjectiveText->SetWorldSize(24.0f);
}

void APGSecondaryObjectiveZone::BeginPlay()
{
	Super::BeginPlay();

	UpdateObjectiveText();
}

void APGSecondaryObjectiveZone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateProgress(DeltaTime);
	UpdateObjectiveVisual(DeltaTime);
	UpdateObjectiveText();
}

void APGSecondaryObjectiveZone::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (bCompleted && bCanCompleteOnlyOnce)
	{
		return;
	}

	APGCharacter* PlayerCharacter = Cast<APGCharacter>(OtherActor);

	if (!PlayerCharacter)
	{
		return;
	}

	bPlayerInside = true;
	CurrentPlayer = PlayerCharacter;

	UE_LOG(LogTemp, Warning, TEXT("Player entered secondary objective: %s"), *ObjectiveName);
}

void APGSecondaryObjectiveZone::NotifyActorEndOverlap(AActor* OtherActor)
{
	Super::NotifyActorEndOverlap(OtherActor);

	APGCharacter* PlayerCharacter = Cast<APGCharacter>(OtherActor);

	if (PlayerCharacter && CurrentPlayer.Get() == PlayerCharacter)
	{
		bPlayerInside = false;
		CurrentPlayer = nullptr;

		UE_LOG(LogTemp, Warning, TEXT("Player left secondary objective: %s"), *ObjectiveName);
	}
}

bool APGSecondaryObjectiveZone::IsCompleted() const
{
	return bCompleted;
}

float APGSecondaryObjectiveZone::GetProgress01() const
{
	return Progress;
}

void APGSecondaryObjectiveZone::UpdateProgress(float DeltaTime)
{
	if (bCompleted && bCanCompleteOnlyOnce)
	{
		return;
	}

	if (bPlayerInside && CurrentPlayer.IsValid())
	{
		Progress = FMath::Clamp(Progress + DeltaTime / FMath::Max(0.1f, CompletionTime), 0.0f, 1.0f);

		if (Progress >= 1.0f)
		{
			CompleteObjective();
		}

		return;
	}

	if (!bCompleted)
	{
		Progress = FMath::Clamp(Progress - DeltaTime * ProgressDecayMultiplier / FMath::Max(0.1f, CompletionTime), 0.0f, 1.0f);
	}
}

void APGSecondaryObjectiveZone::CompleteObjective()
{
	if (bCompleted && bCanCompleteOnlyOnce)
	{
		return;
	}

	bCompleted = true;
	Progress = 1.0f;

	APGCharacter* PlayerCharacter = CurrentPlayer.Get();

	if (PlayerCharacter)
	{
		PlayerCharacter->AddScore(ScoreReward, ObjectiveName);
		PlayerCharacter->AddReserveAmmoToCurrentWeapon(AmmoReward);
		PlayerCharacter->AddFragGrenades(FragReward);
		PlayerCharacter->AddArmor(ArmorReward);
	}

	if (ObjectiveBox && bCanCompleteOnlyOnce)
	{
		ObjectiveBox->SetGenerateOverlapEvents(false);
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Secondary objective completed: %s | Score: %d"),
		*ObjectiveName,
		ScoreReward
	);
}

void APGSecondaryObjectiveZone::UpdateObjectiveVisual(float DeltaTime)
{
	if (!ObjectiveLight || !GetWorld())
	{
		return;
	}

	if (bCompleted)
	{
		ObjectiveLight->SetLightColor(FLinearColor(0.1f, 0.9f, 0.25f, 1.0f));
		ObjectiveLight->SetIntensity(2200.0f);
		return;
	}

	const float Pulse = (FMath::Sin(GetWorld()->GetTimeSeconds() * (bPlayerInside ? 8.0f : 3.0f)) + 1.0f) * 0.5f;
	ObjectiveLight->SetIntensity(FMath::Lerp(750.0f, 2300.0f, Pulse));
}

void APGSecondaryObjectiveZone::UpdateObjectiveText()
{
	if (!ObjectiveText)
	{
		return;
	}

	FString Label;

	if (bCompleted)
	{
		Label = FString::Printf(TEXT("%s\nCOMPLETE\nSCORE +%d"), *ObjectiveName, ScoreReward);
	}
	else if (bPlayerInside)
	{
		Label = FString::Printf(TEXT("%s\n%s %.0f%%"), *ObjectiveName, *ObjectiveActionText, Progress * 100.0f);
	}
	else
	{
		Label = FString::Printf(TEXT("%s\nSECONDARY OBJECTIVE\n%.0f%%"), *ObjectiveName, Progress * 100.0f);
	}

	ObjectiveText->SetText(FText::FromString(Label));
}
