#include "PGDamageZone.h"

#include "PGCharacter.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGDamageZone::APGDamageZone()
{
	PrimaryActorTick.bCanEverTick = true;

	DamagePerTick = 18.0f;
	DamageInterval = 0.50f;
	bDamageEnabled = true;
	LastDamageTime = -999.0f;

	DamageBox = CreateDefaultSubobject<UBoxComponent>(TEXT("DamageBox"));
	RootComponent = DamageBox;

	DamageBox->SetBoxExtent(FVector(160.0f, 160.0f, 45.0f));
	DamageBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	DamageBox->SetCollisionObjectType(ECC_WorldDynamic);
	DamageBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	DamageBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	DamageBox->SetGenerateOverlapEvents(true);

	ZoneMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ZoneMesh"));
	ZoneMesh->SetupAttachment(DamageBox);
	ZoneMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ZoneMesh->SetRelativeScale3D(FVector(3.2f, 3.2f, 0.08f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMeshObj.Succeeded())
	{
		ZoneMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	ZoneText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ZoneText"));
	ZoneText->SetupAttachment(DamageBox);
	ZoneText->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	ZoneText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	ZoneText->SetHorizontalAlignment(EHTA_Center);
	ZoneText->SetVerticalAlignment(EVRTA_TextCenter);
	ZoneText->SetWorldSize(24.0f);
}

void APGDamageZone::BeginPlay()
{
	Super::BeginPlay();

	UpdateZoneText();
}

void APGDamageZone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bDamageEnabled || !GetWorld())
	{
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();

	if (CurrentTime - LastDamageTime >= DamageInterval)
	{
		LastDamageTime = CurrentTime;
		ApplyDamageTick();
	}
}

void APGDamageZone::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (APGCharacter* Character = Cast<APGCharacter>(OtherActor))
	{
		OverlappingCharacters.Add(Character);

		UE_LOG(LogTemp, Warning, TEXT("Player entered damage zone"));
	}
}

void APGDamageZone::NotifyActorEndOverlap(AActor* OtherActor)
{
	Super::NotifyActorEndOverlap(OtherActor);

	if (APGCharacter* Character = Cast<APGCharacter>(OtherActor))
	{
		OverlappingCharacters.Remove(Character);

		UE_LOG(LogTemp, Warning, TEXT("Player left damage zone"));
	}
}

void APGDamageZone::ApplyDamageTick()
{
	if (OverlappingCharacters.Num() <= 0)
	{
		return;
	}

	for (APGCharacter* Character : OverlappingCharacters)
	{
		if (!Character)
		{
			continue;
		}

		Character->ApplyPlayerDamage(DamagePerTick, this);
	}
}

void APGDamageZone::UpdateZoneText()
{
	if (!ZoneText)
	{
		return;
	}

	const FString Label = FString::Printf(
		TEXT("DAMAGE ZONE\n-%.0f HP / %.1fs"),
		DamagePerTick,
		DamageInterval
	);

	ZoneText->SetText(FText::FromString(Label));
}
