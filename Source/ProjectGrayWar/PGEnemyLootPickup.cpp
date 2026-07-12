#include "PGEnemyLootPickup.h"

#include "PGCharacter.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGEnemyLootPickup::APGEnemyLootPickup()
{
	PrimaryActorTick.bCanEverTick = true;

	LootName = TEXT("ENEMY LOOT");
	AmmoAmount = 35;
	FragAmount = 0;
	HealthAmount = 12.0f;
	ArmorAmount = 8.0f;
	ScoreAmount = 35;
	LifeTimeSeconds = 20.0f;
	BobHeight = 18.0f;
	BobSpeed = 3.2f;
	RotationSpeed = 95.0f;
	bDestroyOnPickup = true;

	bCollected = false;
	InitialZ = 0.0f;
	SpawnTime = 0.0f;

	PickupSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PickupSphere"));
	RootComponent = PickupSphere;

	PickupSphere->InitSphereRadius(85.0f);
	PickupSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupSphere->SetCollisionObjectType(ECC_WorldDynamic);
	PickupSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupSphere->SetGenerateOverlapEvents(true);

	PickupMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupMesh"));
	PickupMesh->SetupAttachment(PickupSphere);
	PickupMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PickupMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 0.25f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMeshObj.Succeeded())
	{
		PickupMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	PickupText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("PickupText"));
	PickupText->SetupAttachment(PickupSphere);
	PickupText->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
	PickupText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	PickupText->SetHorizontalAlignment(EHTA_Center);
	PickupText->SetVerticalAlignment(EVRTA_TextCenter);
	PickupText->SetWorldSize(21.0f);
}

void APGEnemyLootPickup::BeginPlay()
{
	Super::BeginPlay();

	InitialZ = GetActorLocation().Z;
	SpawnTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

	if (LifeTimeSeconds > 0.0f)
	{
		SetLifeSpan(LifeTimeSeconds);
	}

	UpdateLootText();

	UE_LOG(LogTemp, Warning, TEXT("Enemy loot spawned"));
}

void APGEnemyLootPickup::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateLootVisual(DeltaTime);
}

void APGEnemyLootPickup::NotifyActorBeginOverlap(AActor* OtherActor)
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

	Collect(PlayerCharacter);
}

void APGEnemyLootPickup::Collect(APGCharacter* PlayerCharacter)
{
	if (!PlayerCharacter || bCollected)
	{
		return;
	}

	bCollected = true;

	PlayerCharacter->AddReserveAmmoToCurrentWeapon(AmmoAmount);
	PlayerCharacter->AddFragGrenades(FragAmount);
	PlayerCharacter->AddHealth(HealthAmount);
	PlayerCharacter->AddArmor(ArmorAmount);
	PlayerCharacter->AddScore(ScoreAmount, LootName);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Enemy loot collected | Ammo: %d | Frag: %d | HP: %.0f | Armor: %.0f | Score: %d"),
		AmmoAmount,
		FragAmount,
		HealthAmount,
		ArmorAmount,
		ScoreAmount
	);

	if (bDestroyOnPickup)
	{
		Destroy();
	}
	else
	{
		if (PickupMesh)
		{
			PickupMesh->SetVisibility(false, true);
		}

		if (PickupSphere)
		{
			PickupSphere->SetGenerateOverlapEvents(false);
		}

		if (PickupText)
		{
			PickupText->SetText(FText::FromString(TEXT("LOOT COLLECTED")));
		}
	}
}

void APGEnemyLootPickup::UpdateLootVisual(float DeltaTime)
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
}

void APGEnemyLootPickup::UpdateLootText()
{
	if (!PickupText)
	{
		return;
	}

	const FString Label = FString::Printf(
		TEXT("%s\nAMMO +%d | HP +%.0f | ARM +%.0f\nSCORE +%d"),
		*LootName,
		AmmoAmount,
		HealthAmount,
		ArmorAmount,
		ScoreAmount
	);

	PickupText->SetText(FText::FromString(Label));
}
