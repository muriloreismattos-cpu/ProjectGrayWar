#include "PGResupplyStation.h"

#include "PGCharacter.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGResupplyStation::APGResupplyStation()
{
	PrimaryActorTick.bCanEverTick = true;

	StationName = TEXT("RESUPPLY");
	AmmoReward = 90;
	FragReward = 2;
	HealthReward = 50.0f;
	ArmorReward = 50.0f;
	ScoreReward = 100;
	CooldownSeconds = 15.0f;

	bAvailable = true;
	NextAvailableTime = 0.0f;

	ResupplyCollision = CreateDefaultSubobject<USphereComponent>(TEXT("ResupplyCollision"));
	RootComponent = ResupplyCollision;

	ResupplyCollision->InitSphereRadius(120.0f);
	ResupplyCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ResupplyCollision->SetCollisionObjectType(ECC_WorldDynamic);
	ResupplyCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	ResupplyCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	ResupplyCollision->SetGenerateOverlapEvents(true);

	ResupplyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ResupplyMesh"));
	ResupplyMesh->SetupAttachment(ResupplyCollision);
	ResupplyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ResupplyMesh->SetRelativeScale3D(FVector(0.75f, 0.75f, 0.45f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMeshObj.Succeeded())
	{
		ResupplyMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	ResupplyText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ResupplyText"));
	ResupplyText->SetupAttachment(ResupplyCollision);
	ResupplyText->SetRelativeLocation(FVector(0.0f, 0.0f, 125.0f));
	ResupplyText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	ResupplyText->SetHorizontalAlignment(EHTA_Center);
	ResupplyText->SetVerticalAlignment(EVRTA_TextCenter);
	ResupplyText->SetWorldSize(24.0f);
}

void APGResupplyStation::BeginPlay()
{
	Super::BeginPlay();

	SetAvailable(true);
	UpdateResupplyText();
}

void APGResupplyStation::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bAvailable && GetWorld() && GetWorld()->GetTimeSeconds() >= NextAvailableTime)
	{
		SetAvailable(true);
	}

	UpdateResupplyText();
}

void APGResupplyStation::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (!bAvailable)
	{
		return;
	}

	APGCharacter* PlayerCharacter = Cast<APGCharacter>(OtherActor);

	if (!PlayerCharacter)
	{
		return;
	}

	UseStation(PlayerCharacter);
}

void APGResupplyStation::UseStation(APGCharacter* PlayerCharacter)
{
	if (!PlayerCharacter || !GetWorld())
	{
		return;
	}

	PlayerCharacter->AddReserveAmmoToCurrentWeapon(AmmoReward);
	PlayerCharacter->AddFragGrenades(FragReward);
	PlayerCharacter->AddHealth(HealthReward);
	PlayerCharacter->AddArmor(ArmorReward);
	PlayerCharacter->AddScore(ScoreReward, FString::Printf(TEXT("%s used"), *StationName));

	SetAvailable(false);
	NextAvailableTime = GetWorld()->GetTimeSeconds() + CooldownSeconds;

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Resupply used: ammo +%d | frag +%d | hp +%.0f | armor +%.0f"),
		AmmoReward,
		FragReward,
		HealthReward,
		ArmorReward
	);
}

void APGResupplyStation::SetAvailable(bool bNewAvailable)
{
	bAvailable = bNewAvailable;

	if (ResupplyMesh)
	{
		ResupplyMesh->SetVisibility(true, true);
	}

	if (ResupplyCollision)
	{
		ResupplyCollision->SetGenerateOverlapEvents(true);
	}
}

void APGResupplyStation::UpdateResupplyText()
{
	if (!ResupplyText)
	{
		return;
	}

	FString Label;

	if (bAvailable || !GetWorld())
	{
		Label = FString::Printf(
			TEXT("%s\nREADY\nAMMO +%d | FRAG +%d\nHP +%.0f | ARM +%.0f"),
			*StationName,
			AmmoReward,
			FragReward,
			HealthReward,
			ArmorReward
		);
	}
	else
	{
		const float Remaining = FMath::Max(0.0f, NextAvailableTime - GetWorld()->GetTimeSeconds());

		Label = FString::Printf(
			TEXT("%s\nRECHARGING %.0fs"),
			*StationName,
			Remaining
		);
	}

	ResupplyText->SetText(FText::FromString(Label));
}
