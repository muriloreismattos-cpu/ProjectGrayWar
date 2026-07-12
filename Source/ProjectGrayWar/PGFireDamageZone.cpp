#include "PGFireDamageZone.h"

#include "PGCharacter.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGFireDamageZone::APGFireDamageZone()
{
	PrimaryActorTick.bCanEverTick = true;

	DamagePerSecond = 16.0f;
	DamageTickInterval = 0.35f;
	LightMinIntensity = 1800.0f;
	LightMaxIntensity = 6400.0f;
	bShowText = true;

	NextDamageTime = 0.0f;
	FlickerSeed = FMath::FRandRange(0.0f, 1000.0f);

	FireBox = CreateDefaultSubobject<UBoxComponent>(TEXT("FireBox"));
	RootComponent = FireBox;

	FireBox->SetBoxExtent(FVector(180.0f, 180.0f, 90.0f));
	FireBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	FireBox->SetCollisionObjectType(ECC_WorldDynamic);
	FireBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	FireBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	FireBox->SetGenerateOverlapEvents(true);

	FireMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FireMesh"));
	FireMesh->SetupAttachment(FireBox);
	FireMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FireMesh->SetRelativeScale3D(FVector(2.6f, 2.6f, 0.08f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMeshObj.Succeeded())
	{
		FireMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	FireLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FireLight"));
	FireLight->SetupAttachment(FireBox);
	FireLight->SetRelativeLocation(FVector(0.0f, 0.0f, 110.0f));
	FireLight->SetLightColor(FLinearColor(1.0f, 0.28f, 0.05f, 1.0f));
	FireLight->SetAttenuationRadius(620.0f);
	FireLight->SetIntensity(LightMaxIntensity);

	FireText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("FireText"));
	FireText->SetupAttachment(FireBox);
	FireText->SetRelativeLocation(FVector(0.0f, 0.0f, 150.0f));
	FireText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	FireText->SetHorizontalAlignment(EHTA_Center);
	FireText->SetVerticalAlignment(EVRTA_TextCenter);
	FireText->SetWorldSize(24.0f);
	FireText->SetText(FText::FromString(TEXT("FIRE HAZARD\nDAMAGE ZONE")));
}

void APGFireDamageZone::BeginPlay()
{
	Super::BeginPlay();

	if (FireText)
	{
		FireText->SetVisibility(bShowText, true);
	}

	UpdateFireVisual();
}

void APGFireDamageZone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateFireVisual();
	ApplyFireDamage();
}

void APGFireDamageZone::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	APGCharacter* PlayerCharacter = Cast<APGCharacter>(OtherActor);

	if (PlayerCharacter)
	{
		BurningPlayer = PlayerCharacter;
		NextDamageTime = 0.0f;

		UE_LOG(LogTemp, Warning, TEXT("Player entered fire damage zone"));
	}
}

void APGFireDamageZone::NotifyActorEndOverlap(AActor* OtherActor)
{
	Super::NotifyActorEndOverlap(OtherActor);

	APGCharacter* PlayerCharacter = Cast<APGCharacter>(OtherActor);

	if (PlayerCharacter && BurningPlayer.Get() == PlayerCharacter)
	{
		BurningPlayer = nullptr;

		UE_LOG(LogTemp, Warning, TEXT("Player left fire damage zone"));
	}
}

void APGFireDamageZone::ApplyFireDamage()
{
	if (!GetWorld() || !BurningPlayer.IsValid())
	{
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();

	if (CurrentTime < NextDamageTime)
	{
		return;
	}

	NextDamageTime = CurrentTime + DamageTickInterval;

	const float DamageAmount = DamagePerSecond * DamageTickInterval;
	BurningPlayer->ApplyPlayerDamage(DamageAmount, this);

	UE_LOG(LogTemp, Warning, TEXT("Fire damage applied: %.1f"), DamageAmount);
}

void APGFireDamageZone::UpdateFireVisual()
{
	if (!FireLight || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();
	const float Flicker = (FMath::Sin((Time + FlickerSeed) * 8.0f) + 1.0f) * 0.5f;
	const float Noise = (FMath::PerlinNoise1D((Time + FlickerSeed) * 5.0f) + 1.0f) * 0.5f;
	const float Alpha = FMath::Clamp((Flicker * 0.55f) + (Noise * 0.45f), 0.0f, 1.0f);

	FireLight->SetIntensity(FMath::Lerp(LightMinIntensity, LightMaxIntensity, Alpha));
}
