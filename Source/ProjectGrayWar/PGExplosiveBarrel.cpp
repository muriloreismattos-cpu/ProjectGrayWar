#include "PGExplosiveBarrel.h"

#include "PGCharacter.h"
#include "PGEnemyBot.h"
#include "PGTargetDummy.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

APGExplosiveBarrel::APGExplosiveBarrel()
{
	PrimaryActorTick.bCanEverTick = false;

	MaxHealth = 60.0f;
	CurrentHealth = MaxHealth;

	ExplosionDamage = 125.0f;
	MinimumExplosionDamage = 35.0f;
	ExplosionRadius = 520.0f;
	ExplosionDebugTime = 0.55f;

	bRespawnAfterExplosion = true;
	RespawnDelay = 6.0f;
	bHasExploded = false;

	BarrelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BarrelMesh"));
	RootComponent = BarrelMesh;

	BarrelMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	BarrelMesh->SetCollisionObjectType(ECC_WorldDynamic);
	BarrelMesh->SetCollisionResponseToAllChannels(ECR_Block);
	BarrelMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	BarrelMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	BarrelMesh->SetSimulatePhysics(false);
	BarrelMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 1.15f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMeshObj(
		TEXT("/Engine/BasicShapes/Cylinder.Cylinder")
	);

	if (CylinderMeshObj.Succeeded())
	{
		BarrelMesh->SetStaticMesh(CylinderMeshObj.Object);
	}

	ExplosionLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ExplosionLight"));
	ExplosionLight->SetupAttachment(BarrelMesh);
	ExplosionLight->SetVisibility(false);
	ExplosionLight->SetIntensity(18000.0f);
	ExplosionLight->SetAttenuationRadius(650.0f);

	BarrelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("BarrelText"));
	BarrelText->SetupAttachment(BarrelMesh);
	BarrelText->SetRelativeLocation(FVector(0.0f, 0.0f, 125.0f));
	BarrelText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	BarrelText->SetHorizontalAlignment(EHTA_Center);
	BarrelText->SetVerticalAlignment(EVRTA_TextCenter);
	BarrelText->SetWorldSize(22.0f);
}

void APGExplosiveBarrel::BeginPlay()
{
	Super::BeginPlay();

	SpawnLocation = GetActorLocation();
	SpawnRotation = GetActorRotation();

	CurrentHealth = MaxHealth;
	bHasExploded = false;

	UpdateBarrelText();
	SetBarrelActive(true);
}

float APGExplosiveBarrel::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bHasExploded || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	const float OldHealth = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth - DamageAmount, 0.0f, MaxHealth);
	const float DamageApplied = OldHealth - CurrentHealth;

	UpdateBarrelText();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Explosive barrel took %.1f damage | HP: %.1f/%.1f"),
		DamageApplied,
		CurrentHealth,
		MaxHealth
	);

	if (CurrentHealth <= 0.0f)
	{
		Explode(EventInstigator, DamageCauser);
	}

	return DamageApplied;
}

void APGExplosiveBarrel::Explode(AController* EventInstigator, AActor* DamageCauser)
{
	if (bHasExploded || !GetWorld())
	{
		return;
	}

	bHasExploded = true;

	const FVector ExplosionLocation = GetActorLocation();

	DrawDebugSphere(
		GetWorld(),
		ExplosionLocation,
		ExplosionRadius,
		32,
		FColor::Orange,
		false,
		ExplosionDebugTime,
		0,
		3.0f
	);

	// Mantemos o radial damage nativo para atores/Blueprints futuros.
	TArray<AActor*> IgnoredActors;
	IgnoredActors.Add(this);

	UGameplayStatics::ApplyRadialDamageWithFalloff(
		this,
		ExplosionDamage,
		MinimumExplosionDamage,
		ExplosionLocation,
		0.0f,
		ExplosionRadius,
		1.0f,
		UDamageType::StaticClass(),
		IgnoredActors,
		this,
		EventInstigator,
		ECC_Visibility
	);

	// Garantia manual para nossos C++ actors atuais.
	// Isso evita o problema de radial damage nativo ser bloqueado por collision/channel.
	auto CalculateDamageByDistance = [this, ExplosionLocation](AActor* TargetActor) -> float
	{
		if (!TargetActor)
		{
			return 0.0f;
		}

		const float Distance = FVector::Dist(ExplosionLocation, TargetActor->GetActorLocation());

		if (Distance > ExplosionRadius)
		{
			return 0.0f;
		}

		const float Alpha = FMath::Clamp(Distance / FMath::Max(1.0f, ExplosionRadius), 0.0f, 1.0f);
		return FMath::Lerp(ExplosionDamage, MinimumExplosionDamage, Alpha);
	};

	TArray<AActor*> FoundEnemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGEnemyBot::StaticClass(), FoundEnemies);

	for (AActor* Actor : FoundEnemies)
	{
		APGEnemyBot* EnemyBot = Cast<APGEnemyBot>(Actor);

		if (!EnemyBot || EnemyBot == DamageCauser)
		{
			continue;
		}

		const float FinalDamage = CalculateDamageByDistance(EnemyBot);

		if (FinalDamage <= 0.0f)
		{
			continue;
		}

		EnemyBot->ApplyBulletDamage(
			FinalDamage,
			false,
			EventInstigator,
			this
		);

		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Explosion damaged enemy bot | Damage: %.1f | Enemy: %s"),
			FinalDamage,
			*EnemyBot->GetName()
		);
	}

	TArray<AActor*> FoundPlayers;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGCharacter::StaticClass(), FoundPlayers);

	for (AActor* Actor : FoundPlayers)
	{
		APGCharacter* PlayerCharacter = Cast<APGCharacter>(Actor);

		if (!PlayerCharacter)
		{
			continue;
		}

		const float FinalDamage = CalculateDamageByDistance(PlayerCharacter);

		if (FinalDamage <= 0.0f)
		{
			continue;
		}

		PlayerCharacter->ApplyPlayerDamage(FinalDamage, this);

		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Explosion damaged player | Damage: %.1f"),
			FinalDamage
		);
	}

	TArray<AActor*> FoundDummies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGTargetDummy::StaticClass(), FoundDummies);

	for (AActor* Actor : FoundDummies)
	{
		APGTargetDummy* TargetDummy = Cast<APGTargetDummy>(Actor);

		if (!TargetDummy)
		{
			continue;
		}

		const float FinalDamage = CalculateDamageByDistance(TargetDummy);

		if (FinalDamage <= 0.0f)
		{
			continue;
		}

		TargetDummy->ApplyBulletDamage(
			FinalDamage,
			false,
			EventInstigator,
			this
		);

		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Explosion damaged target dummy | Damage: %.1f"),
			FinalDamage
		);
	}

	if (ExplosionLight)
	{
		ExplosionLight->SetVisibility(true);

		GetWorldTimerManager().SetTimer(
			HideExplosionLightTimerHandle,
			this,
			&APGExplosiveBarrel::HideExplosionLight,
			0.10f,
			false
		);
	}

	SetBarrelActive(false);

	UE_LOG(
		LogTemp,
		Error,
		TEXT("Explosive barrel exploded | Damage: %.1f-%.1f | Radius: %.0f"),
		ExplosionDamage,
		MinimumExplosionDamage,
		ExplosionRadius
	);

	if (bRespawnAfterExplosion)
	{
		GetWorldTimerManager().SetTimer(
			RespawnTimerHandle,
			this,
			&APGExplosiveBarrel::RespawnBarrel,
			RespawnDelay,
			false
		);
	}
	else
	{
		SetLifeSpan(0.20f);
	}
}

void APGExplosiveBarrel::RespawnBarrel()
{
	bHasExploded = false;
	CurrentHealth = MaxHealth;

	SetActorLocationAndRotation(SpawnLocation, SpawnRotation, false, nullptr, ETeleportType::TeleportPhysics);

	SetBarrelActive(true);
	UpdateBarrelText();

	UE_LOG(LogTemp, Warning, TEXT("Explosive barrel respawned"));
}

void APGExplosiveBarrel::HideExplosionLight()
{
	if (ExplosionLight)
	{
		ExplosionLight->SetVisibility(false);
	}
}

void APGExplosiveBarrel::SetBarrelActive(bool bActive)
{
	if (BarrelMesh)
	{
		BarrelMesh->SetVisibility(bActive, true);
		BarrelMesh->SetCollisionEnabled(bActive ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	}

	if (BarrelText)
	{
		BarrelText->SetVisibility(bActive, true);
	}
}

void APGExplosiveBarrel::UpdateBarrelText()
{
	if (!BarrelText)
	{
		return;
	}

	const FString Label = FString::Printf(
		TEXT("EXPLOSIVE\nHP: %.0f / %.0f"),
		CurrentHealth,
		MaxHealth
	);

	BarrelText->SetText(FText::FromString(Label));
}
