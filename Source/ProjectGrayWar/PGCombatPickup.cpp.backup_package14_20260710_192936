#include "PGCombatPickup.h"

#include "PGCharacter.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGCombatPickup::APGCombatPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	ReserveAmmoAmount = 60;
	FragGrenadeAmount = 1;
	HealthAmount = 35.0f;
	ArmorAmount = 25.0f;
	bRespawnAfterPickup = true;
	RespawnDelay = 8.0f;
	PickupVisualScale = 0.35f;
	bIsAvailable = true;

	PickupCollision = CreateDefaultSubobject<USphereComponent>(TEXT("PickupCollision"));
	RootComponent = PickupCollision;

	PickupCollision->InitSphereRadius(75.0f);
	PickupCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupCollision->SetCollisionObjectType(ECC_WorldDynamic);
	PickupCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupCollision->SetGenerateOverlapEvents(true);

	PickupMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupMesh"));
	PickupMesh->SetupAttachment(PickupCollision);
	PickupMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PickupMesh->SetRelativeScale3D(FVector(PickupVisualScale));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMeshObj.Succeeded())
	{
		PickupMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	PickupText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("PickupText"));
	PickupText->SetupAttachment(PickupCollision);
	PickupText->SetRelativeLocation(FVector(0.0f, 0.0f, 85.0f));
	PickupText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	PickupText->SetHorizontalAlignment(EHTA_Center);
	PickupText->SetVerticalAlignment(EVRTA_TextCenter);
	PickupText->SetWorldSize(24.0f);
	PickupText->SetText(FText::FromString(TEXT("AMMO + FRAG")));
}

void APGCombatPickup::BeginPlay()
{
	Super::BeginPlay();

	UpdatePickupText();
	SetPickupActive(true);
}

void APGCombatPickup::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (!bIsAvailable || !OtherActor)
	{
		return;
	}

	APGCharacter* Character = Cast<APGCharacter>(OtherActor);

	if (!Character)
	{
		return;
	}

	bool bPickedSomething = false;

	if (ReserveAmmoAmount > 0)
	{
		bPickedSomething |= Character->AddReserveAmmoToCurrentWeapon(ReserveAmmoAmount);
	}

	if (FragGrenadeAmount > 0)
	{
		bPickedSomething |= Character->AddFragGrenades(FragGrenadeAmount);
	}

	if (HealthAmount > 0.0f)
	{
		bPickedSomething |= Character->AddHealth(HealthAmount);
	}

	if (ArmorAmount > 0.0f)
	{
		bPickedSomething |= Character->AddArmor(ArmorAmount);
	}

	if (bPickedSomething)
	{
		HandlePickedUp();
	}
}

void APGCombatPickup::HandlePickedUp()
{
	SetPickupActive(false);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Combat pickup collected | Ammo: +%d | Frags: +%d | Health: +%.0f | Armor: +%.0f"),
		ReserveAmmoAmount,
		FragGrenadeAmount,
		HealthAmount,
		ArmorAmount
	);

	if (bRespawnAfterPickup && GetWorld())
	{
		GetWorldTimerManager().SetTimer(
			RespawnTimerHandle,
			this,
			&APGCombatPickup::RespawnPickup,
			RespawnDelay,
			false
		);
	}
	else
	{
		Destroy();
	}
}

void APGCombatPickup::RespawnPickup()
{
	SetPickupActive(true);

	UE_LOG(LogTemp, Warning, TEXT("Combat pickup respawned"));
}

void APGCombatPickup::SetPickupActive(bool bActive)
{
	bIsAvailable = bActive;

	if (PickupCollision)
	{
		PickupCollision->SetCollisionEnabled(bActive ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		PickupCollision->SetGenerateOverlapEvents(bActive);
	}

	if (PickupMesh)
	{
		PickupMesh->SetVisibility(bActive, true);
	}

	if (PickupText)
	{
		PickupText->SetVisibility(bActive, true);
	}
}

void APGCombatPickup::UpdatePickupText()
{
	if (!PickupText)
	{
		return;
	}

	TArray<FString> Lines;

	if (ReserveAmmoAmount > 0)
	{
		Lines.Add(FString::Printf(TEXT("AMMO +%d"), ReserveAmmoAmount));
	}

	if (FragGrenadeAmount > 0)
	{
		Lines.Add(FString::Printf(TEXT("FRAG +%d"), FragGrenadeAmount));
	}

	if (HealthAmount > 0.0f)
	{
		Lines.Add(FString::Printf(TEXT("HP +%.0f"), HealthAmount));
	}

	if (ArmorAmount > 0.0f)
	{
		Lines.Add(FString::Printf(TEXT("ARM +%.0f"), ArmorAmount));
	}

	if (Lines.Num() <= 0)
	{
		Lines.Add(TEXT("PICKUP"));
	}

	PickupText->SetText(FText::FromString(FString::Join(Lines, TEXT("\n"))));
}
