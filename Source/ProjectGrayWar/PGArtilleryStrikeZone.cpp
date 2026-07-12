#include "PGArtilleryStrikeZone.h"

#include "PGCharacter.h"
#include "PGEnemyBot.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

APGArtilleryStrikeZone::APGArtilleryStrikeZone()
{
	PrimaryActorTick.bCanEverTick = true;

	bAutoStart = true;
	FirstStrikeDelay = 5.0f;
	MinTimeBetweenStrikes = 8.0f;
	MaxTimeBetweenStrikes = 14.0f;
	WarningTime = 2.25f;

	ExplosionRadius = 520.0f;
	ExplosionDamage = 135.0f;
	MinimumExplosionDamage = 35.0f;
	MarkerHeightOffset = 6.0f;
	bShowDebugExplosion = true;
	bDamageEnemies = true;

	bWarningActive = false;
	bStrikeSystemActive = false;
	WarningStartedTime = 0.0f;
	CurrentImpactLocation = FVector::ZeroVector;

	StrikeArea = CreateDefaultSubobject<UBoxComponent>(TEXT("StrikeArea"));
	RootComponent = StrikeArea;

	StrikeArea->SetBoxExtent(FVector(1750.0f, 1050.0f, 120.0f));
	StrikeArea->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ImpactMarkerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ImpactMarkerMesh"));
	ImpactMarkerMesh->SetupAttachment(StrikeArea);
	ImpactMarkerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ImpactMarkerMesh->SetRelativeScale3D(FVector(2.8f, 2.8f, 0.05f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMeshObj(
		TEXT("/Engine/BasicShapes/Cylinder.Cylinder")
	);

	if (CylinderMeshObj.Succeeded())
	{
		ImpactMarkerMesh->SetStaticMesh(CylinderMeshObj.Object);
	}

	WarningLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("WarningLight"));
	WarningLight->SetupAttachment(StrikeArea);
	WarningLight->SetRelativeLocation(FVector(0.0f, 0.0f, 140.0f));
	WarningLight->SetLightColor(FLinearColor(1.0f, 0.05f, 0.02f, 1.0f));
	WarningLight->SetAttenuationRadius(750.0f);
	WarningLight->SetIntensity(0.0f);

	StrikeText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StrikeText"));
	StrikeText->SetupAttachment(StrikeArea);
	StrikeText->SetRelativeLocation(FVector(0.0f, 0.0f, 260.0f));
	StrikeText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	StrikeText->SetHorizontalAlignment(EHTA_Center);
	StrikeText->SetVerticalAlignment(EVRTA_TextCenter);
	StrikeText->SetWorldSize(28.0f);
}

void APGArtilleryStrikeZone::BeginPlay()
{
	Super::BeginPlay();

	SetWarningVisual(false);
	UpdateStrikeText();

	if (bAutoStart)
	{
		bStrikeSystemActive = true;
		ScheduleNextStrike(FirstStrikeDelay);
	}
}

void APGArtilleryStrikeZone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateWarningVisual(DeltaTime);
	UpdateStrikeText();
}

void APGArtilleryStrikeZone::ScheduleNextStrike(float DelayOverride)
{
	if (!GetWorld() || !bStrikeSystemActive)
	{
		return;
	}

	const float Delay = DelayOverride >= 0.0f
		? DelayOverride
		: FMath::FRandRange(MinTimeBetweenStrikes, MaxTimeBetweenStrikes);

	GetWorldTimerManager().ClearTimer(StrikeWarningTimerHandle);
	GetWorldTimerManager().SetTimer(
		StrikeWarningTimerHandle,
		this,
		&APGArtilleryStrikeZone::StartStrikeWarning,
		Delay,
		false
	);

	UE_LOG(LogTemp, Warning, TEXT("Next artillery strike scheduled in %.1f seconds"), Delay);
}

void APGArtilleryStrikeZone::StartStrikeWarning()
{
	if (!GetWorld())
	{
		return;
	}

	bWarningActive = true;
	WarningStartedTime = GetWorld()->GetTimeSeconds();
	CurrentImpactLocation = GetRandomImpactLocation();

	SetWarningVisual(true);

	GetWorldTimerManager().ClearTimer(StrikeDetonationTimerHandle);
	GetWorldTimerManager().SetTimer(
		StrikeDetonationTimerHandle,
		this,
		&APGArtilleryStrikeZone::DetonateStrike,
		WarningTime,
		false
	);

	UE_LOG(LogTemp, Warning, TEXT("ARTILLERY WARNING at %s"), *CurrentImpactLocation.ToString());
}

void APGArtilleryStrikeZone::DetonateStrike()
{
	if (!GetWorld())
	{
		return;
	}

	ApplyExplosionDamage();

	if (bShowDebugExplosion)
	{
		DrawDebugSphere(
			GetWorld(),
			CurrentImpactLocation,
			ExplosionRadius,
			32,
			FColor::Red,
			false,
			2.0f,
			0,
			4.0f
		);
	}

	bWarningActive = false;
	SetWarningVisual(false);

	UE_LOG(LogTemp, Error, TEXT("ARTILLERY IMPACT"));

	ScheduleNextStrike();
}

void APGArtilleryStrikeZone::ApplyExplosionDamage()
{
	if (!GetWorld())
	{
		return;
	}

	TArray<AActor*> PlayerActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGCharacter::StaticClass(), PlayerActors);

	for (AActor* Actor : PlayerActors)
	{
		APGCharacter* PlayerCharacter = Cast<APGCharacter>(Actor);

		if (!PlayerCharacter)
		{
			continue;
		}

		const float Distance = FVector::Dist(CurrentImpactLocation, PlayerCharacter->GetActorLocation());

		if (Distance > ExplosionRadius)
		{
			continue;
		}

		const float Alpha = FMath::Clamp(Distance / FMath::Max(1.0f, ExplosionRadius), 0.0f, 1.0f);
		const float FinalDamage = FMath::Lerp(ExplosionDamage, MinimumExplosionDamage, Alpha);

		PlayerCharacter->ApplyPlayerDamage(FinalDamage, this);
	}

	if (!bDamageEnemies)
	{
		return;
	}

	TArray<AActor*> EnemyActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGEnemyBot::StaticClass(), EnemyActors);

	for (AActor* Actor : EnemyActors)
	{
		APGEnemyBot* EnemyBot = Cast<APGEnemyBot>(Actor);

		if (!EnemyBot || !EnemyBot->IsAlive())
		{
			continue;
		}

		const float Distance = FVector::Dist(CurrentImpactLocation, EnemyBot->GetActorLocation());

		if (Distance > ExplosionRadius)
		{
			continue;
		}

		const float Alpha = FMath::Clamp(Distance / FMath::Max(1.0f, ExplosionRadius), 0.0f, 1.0f);
		const float FinalDamage = FMath::Lerp(ExplosionDamage, MinimumExplosionDamage, Alpha);

		EnemyBot->ApplyBulletDamage(FinalDamage, false, nullptr, this);
	}
}

FVector APGArtilleryStrikeZone::GetRandomImpactLocation() const
{
	if (!StrikeArea)
	{
		return GetActorLocation();
	}

	const FVector Extent = StrikeArea->GetScaledBoxExtent();

	const FVector LocalOffset(
		FMath::FRandRange(-Extent.X, Extent.X),
		FMath::FRandRange(-Extent.Y, Extent.Y),
		0.0f
	);

	return StrikeArea->GetComponentLocation() + StrikeArea->GetComponentQuat().RotateVector(LocalOffset);
}

void APGArtilleryStrikeZone::SetWarningVisual(bool bVisible)
{
	if (ImpactMarkerMesh)
	{
		ImpactMarkerMesh->SetVisibility(bVisible, true);
	}

	if (WarningLight)
	{
		WarningLight->SetVisibility(bVisible, true);
		WarningLight->SetIntensity(bVisible ? 3500.0f : 0.0f);
	}

	if (bVisible)
	{
		const FVector MarkerLocation = CurrentImpactLocation + FVector(0.0f, 0.0f, MarkerHeightOffset);

		if (ImpactMarkerMesh)
		{
			ImpactMarkerMesh->SetWorldLocation(MarkerLocation);
		}

		if (WarningLight)
		{
			WarningLight->SetWorldLocation(CurrentImpactLocation + FVector(0.0f, 0.0f, 165.0f));
		}
	}
}

void APGArtilleryStrikeZone::UpdateWarningVisual(float DeltaTime)
{
	if (!bWarningActive || !GetWorld())
	{
		return;
	}

	const float Elapsed = GetWorld()->GetTimeSeconds() - WarningStartedTime;
	const float Alpha = FMath::Clamp(Elapsed / FMath::Max(0.1f, WarningTime), 0.0f, 1.0f);
	const float Pulse = (FMath::Sin(GetWorld()->GetTimeSeconds() * FMath::Lerp(8.0f, 22.0f, Alpha)) + 1.0f) * 0.5f;

	if (WarningLight)
	{
		WarningLight->SetIntensity(FMath::Lerp(1500.0f, 9800.0f, Pulse));
		WarningLight->SetAttenuationRadius(FMath::Lerp(520.0f, 980.0f, Alpha));
	}

	if (ImpactMarkerMesh)
	{
		const float Scale = FMath::Lerp(1.8f, 3.7f, Pulse);
		ImpactMarkerMesh->SetWorldScale3D(FVector(Scale, Scale, 0.05f));
	}
}

void APGArtilleryStrikeZone::UpdateStrikeText()
{
	if (!StrikeText)
	{
		return;
	}

	FString Label;

	if (bWarningActive && GetWorld())
	{
		const float Remaining = FMath::Max(0.0f, WarningTime - (GetWorld()->GetTimeSeconds() - WarningStartedTime));

		Label = FString::Printf(
			TEXT("ARTILLERY INCOMING\nIMPACT IN %.1fs"),
			Remaining
		);
	}
	else
	{
		Label = TEXT("ARTILLERY STRIKE ZONE\nrandom impacts active");
	}

	StrikeText->SetText(FText::FromString(Label));
}
