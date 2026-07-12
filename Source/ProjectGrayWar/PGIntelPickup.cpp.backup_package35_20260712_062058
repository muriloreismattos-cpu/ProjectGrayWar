#include "PGIntelPickup.h"

#include "PGCharacter.h"

#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGIntelPickup::APGIntelPickup()
{
	PrimaryActorTick.bCanEverTick = true;

	IntelName = TEXT("FIELD INTEL");
	ScoreReward = 250;
	AmmoReward = 25;
	ArmorReward = 15.0f;
	HealthReward = 10.0f;
	LifeTimeSeconds = 0.0f;
	BobHeight = 20.0f;
	BobSpeed = 2.7f;
	RotationSpeed = 70.0f;
	bDestroyOnPickup = true;

	bCollected = false;
	InitialZ = 0.0f;
	SpawnTime = 0.0f;

	PickupSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PickupSphere"));
	RootComponent = PickupSphere;

	PickupSphere->InitSphereRadius(95.0f);
	PickupSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupSphere->SetCollisionObjectType(ECC_WorldDynamic);
	PickupSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupSphere->SetGenerateOverlapEvents(true);

	IntelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("IntelMesh"));
	IntelMesh->SetupAttachment(PickupSphere);
	IntelMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	IntelMesh->SetRelativeScale3D(FVector(0.42f, 0.62f, 0.10f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMeshObj.Succeeded())
	{
		IntelMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	IntelLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("IntelLight"));
	IntelLight->SetupAttachment(PickupSphere);
	IntelLight->SetRelativeLocation(FVector(0.0f, 0.0f, 70.0f));
	IntelLight->SetLightColor(FLinearColor(0.1f, 0.65f, 1.0f, 1.0f));
	IntelLight->SetIntensity(1200.0f);
	IntelLight->SetAttenuationRadius(260.0f);

	IntelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("IntelText"));
	IntelText->SetupAttachment(PickupSphere);
	IntelText->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	IntelText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	IntelText->SetHorizontalAlignment(EHTA_Center);
	IntelText->SetVerticalAlignment(EVRTA_TextCenter);
	IntelText->SetWorldSize(22.0f);
}

void APGIntelPickup::BeginPlay()
{
	Super::BeginPlay();

	InitialZ = GetActorLocation().Z;
	SpawnTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

	if (LifeTimeSeconds > 0.0f)
	{
		SetLifeSpan(LifeTimeSeconds);
	}

	UpdateIntelText();
}

void APGIntelPickup::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateIntelVisual(DeltaTime);
}

void APGIntelPickup::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (bCollected)
	{
		return;
	}

	APGCharacter* PlayerCharacter = Cast<APGCharacter>(OtherActor);

	if (!PlayerCharacter)
	{
		return;
	}

	CollectIntel(PlayerCharacter);
}

void APGIntelPickup::CollectIntel(APGCharacter* PlayerCharacter)
{
	if (!PlayerCharacter || bCollected)
	{
		return;
	}

	bCollected = true;

	PlayerCharacter->AddScore(ScoreReward, IntelName);
	PlayerCharacter->AddReserveAmmoToCurrentWeapon(AmmoReward);
	PlayerCharacter->AddHealth(HealthReward);
	PlayerCharacter->AddArmor(ArmorReward);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Intel collected: %s | Score: %d | Ammo: %d | HP: %.0f | Armor: %.0f"),
		*IntelName,
		ScoreReward,
		AmmoReward,
		HealthReward,
		ArmorReward
	);

	if (bDestroyOnPickup)
	{
		Destroy();
		return;
	}

	if (IntelMesh)
	{
		IntelMesh->SetVisibility(false, true);
	}

	if (IntelLight)
	{
		IntelLight->SetVisibility(false, true);
	}

	if (PickupSphere)
	{
		PickupSphere->SetGenerateOverlapEvents(false);
	}

	if (IntelText)
	{
		IntelText->SetText(FText::FromString(TEXT("INTEL COLLECTED")));
	}
}

void APGIntelPickup::UpdateIntelVisual(float DeltaTime)
{
	if (bCollected || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds() - SpawnTime;

	FVector Location = GetActorLocation();
	Location.Z = InitialZ + FMath::Sin(Time * BobSpeed) * BobHeight;
	SetActorLocation(Location);

	AddActorWorldRotation(FRotator(0.0f, RotationSpeed * DeltaTime, 0.0f));

	if (IntelLight)
	{
		const float Pulse = (FMath::Sin(Time * 4.2f) + 1.0f) * 0.5f;
		IntelLight->SetIntensity(FMath::Lerp(650.0f, 1750.0f, Pulse));
	}
}

void APGIntelPickup::UpdateIntelText()
{
	if (!IntelText)
	{
		return;
	}

	const FString Label = FString::Printf(
		TEXT("%s\nSCORE +%d\nAMMO +%d"),
		*IntelName,
		ScoreReward,
		AmmoReward
	);

	IntelText->SetText(FText::FromString(Label));
}
