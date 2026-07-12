#include "PGDestructibleCover.h"

#include "PGCharacter.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGDestructibleCover::APGDestructibleCover()
{
	PrimaryActorTick.bCanEverTick = false;

	CoverName = TEXT("DESTRUCTIBLE COVER");
	MaxHealth = 165.0f;
	CurrentHealth = MaxHealth;
	CoverScale = FVector(2.9f, 0.75f, 1.18f);
	bRespawnAfterDestroyed = true;
	RespawnTime = 18.0f;
	BreakScoreReward = 75;
	bShowText = true;
	bDebugLogs = true;
	bDestroyed = false;

	CoverMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoverMesh"));
	RootComponent = CoverMesh;

	CoverMesh->SetRelativeScale3D(CoverScale);
	CoverMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CoverMesh->SetCollisionObjectType(ECC_WorldStatic);
	CoverMesh->SetCollisionResponseToAllChannels(ECR_Block);
	CoverMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	CoverMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMeshObj.Succeeded())
	{
		CoverMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	DamageLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("DamageLight"));
	DamageLight->SetupAttachment(CoverMesh);
	DamageLight->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	DamageLight->SetLightColor(FLinearColor(1.0f, 0.18f, 0.05f, 1.0f));
	DamageLight->SetIntensity(0.0f);
	DamageLight->SetAttenuationRadius(240.0f);

	CoverText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("CoverText"));
	CoverText->SetupAttachment(CoverMesh);
	CoverText->SetRelativeLocation(FVector(0.0f, 0.0f, 128.0f));
	CoverText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	CoverText->SetHorizontalAlignment(EHTA_Center);
	CoverText->SetVerticalAlignment(EVRTA_TextCenter);
	CoverText->SetWorldSize(22.0f);
}

void APGDestructibleCover::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;
	bDestroyed = false;

	SetCoverAliveVisual(true);
	UpdateCoverText();
}

float APGDestructibleCover::TakeDamage(
	float DamageAmount,
	FDamageEvent const& DamageEvent,
	AController* EventInstigator,
	AActor* DamageCauser
)
{
	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	const bool bWasDestroyed = ApplyBulletDamage(
		DamageAmount,
		GetActorLocation(),
		FVector::UpVector,
		DamageCauser
	);

	return bWasDestroyed ? DamageAmount : FMath::Max(0.0f, DamageAmount);
}

bool APGDestructibleCover::ApplyBulletDamage(
	float DamageAmount,
	const FVector& HitLocation,
	const FVector& HitNormal,
	AActor* DamageCauser
)
{
	if (bDestroyed || DamageAmount <= 0.0f)
	{
		return bDestroyed;
	}

	CurrentHealth = FMath::Clamp(CurrentHealth - DamageAmount, 0.0f, MaxHealth);

	FlashDamageLight();
	UpdateCoverText();

	if (bDebugLogs)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Destructible cover hit | Damage: %.1f | HP: %.1f/%.1f"),
			DamageAmount,
			CurrentHealth,
			MaxHealth
		);
	}

	if (CurrentHealth <= 0.0f)
	{
		BreakCover(DamageCauser);
	}

	return bDestroyed;
}

bool APGDestructibleCover::IsDestroyed() const
{
	return bDestroyed;
}

void APGDestructibleCover::BreakCover(AActor* DamageCauser)
{
	if (bDestroyed)
	{
		return;
	}

	bDestroyed = true;
	CurrentHealth = 0.0f;

	SetCoverAliveVisual(false);

	if (APGCharacter* PlayerCharacter = Cast<APGCharacter>(DamageCauser))
	{
		PlayerCharacter->AddScore(BreakScoreReward, CoverName);
	}

	UpdateCoverText();

	if (bRespawnAfterDestroyed && RespawnTime > 0.0f && GetWorld())
	{
		GetWorldTimerManager().SetTimer(
			RespawnTimerHandle,
			this,
			&APGDestructibleCover::RespawnCover,
			RespawnTime,
			false
		);
	}

	UE_LOG(LogTemp, Error, TEXT("Destructible cover broken"));
}

void APGDestructibleCover::RespawnCover()
{
	bDestroyed = false;
	CurrentHealth = MaxHealth;

	SetCoverAliveVisual(true);
	UpdateCoverText();

	UE_LOG(LogTemp, Warning, TEXT("Destructible cover respawned"));
}

void APGDestructibleCover::SetCoverAliveVisual(bool bAlive)
{
	if (CoverMesh)
	{
		CoverMesh->SetVisibility(bAlive, true);
		CoverMesh->SetCollisionEnabled(bAlive ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		CoverMesh->SetCollisionResponseToAllChannels(ECR_Block);
		CoverMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}

	if (DamageLight)
	{
		DamageLight->SetIntensity(0.0f);
	}

	if (CoverText)
	{
		CoverText->SetVisibility(bShowText, true);
	}
}

void APGDestructibleCover::FlashDamageLight()
{
	if (!DamageLight)
	{
		return;
	}

	const float HealthAlpha = CurrentHealth / FMath::Max(1.0f, MaxHealth);
	DamageLight->SetIntensity(FMath::Lerp(2600.0f, 650.0f, HealthAlpha));
}

void APGDestructibleCover::UpdateCoverText()
{
	if (!CoverText)
	{
		return;
	}

	CoverText->SetVisibility(bShowText, true);

	FString Label;

	if (bDestroyed)
	{
		Label = FString::Printf(
			TEXT("%s\nDESTROYED\nRESPAWN %.0fs"),
			*CoverName,
			RespawnTime
		);
	}
	else
	{
		Label = FString::Printf(
			TEXT("%s\nHP %.0f/%.0f"),
			*CoverName,
			CurrentHealth,
			MaxHealth
		);
	}

	CoverText->SetText(FText::FromString(Label));
}
