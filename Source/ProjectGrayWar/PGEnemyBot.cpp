#include "PGEnemyBot.h"

#include "PGCharacter.h"
#include "PGEnemyLootPickup.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

APGEnemyBot::APGEnemyBot()
{
	PrimaryActorTick.bCanEverTick = true;

	MaxHealth = 100.0f;
	CurrentHealth = MaxHealth;

	MoveSpeed = 245.0f;
	StrafeSpeed = 95.0f;
	DetectionRange = 4500.0f;
	AttackRange = 1750.0f;
	PreferredCombatDistance = 900.0f;

	AttackDamage = 6.0f;
	AttackIntervalMin = 1.05f;
	AttackIntervalMax = 1.55f;
	AimHeightOffset = 55.0f;
	EnemyAimSpreadDegrees = 6.5f;
	EnemyMinimumAimSpreadDegrees = 1.75f;
	ShotHitTolerance = 72.0f;
	bShowDebugShot = true;

	RespawnDelay = 3.0f;
	bRespawnAfterDeath = true;

	bDropPickupOnDeath = true;
	DeathPickupDropChance = 0.55f;
	DeathPickupSpawnOffset = FVector(0.0f, 0.0f, 45.0f);
	DeathPickupClass = APGEnemyLootPickup::StaticClass();

	bIsAlive = true;
	bWasKilledByLastDamage = false;
	LastDamageTaken = 0.0f;
	LastAttackTime = -999.0f;
	CurrentAttackInterval = 1.20f;
	StrafeDirection = 1.0f;
	NextStrafeChangeTime = 0.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	BodyComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyHitbox"));
	BodyComponent->SetupAttachment(SceneRoot);
	BodyComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	BodyComponent->SetRelativeScale3D(FVector(0.70f, 0.45f, 1.35f));

	HeadComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadHitbox"));
	HeadComponent->SetupAttachment(SceneRoot);
	HeadComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 185.0f));
	HeadComponent->SetRelativeScale3D(FVector(0.45f, 0.45f, 0.45f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMeshObj.Succeeded())
	{
		BodyComponent->SetStaticMesh(CubeMeshObj.Object);
		HeadComponent->SetStaticMesh(CubeMeshObj.Object);
	}

	ConfigureHitbox(BodyComponent);
	ConfigureHitbox(HeadComponent);

	HealthTextComponent = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HealthText"));
	HealthTextComponent->SetupAttachment(SceneRoot);
	HealthTextComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 245.0f));
	HealthTextComponent->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	HealthTextComponent->SetHorizontalAlignment(EHTA_Center);
	HealthTextComponent->SetVerticalAlignment(EVRTA_TextCenter);
	HealthTextComponent->SetWorldSize(24.0f);
}

void APGEnemyBot::BeginPlay()
{
	Super::BeginPlay();

	SpawnLocation = GetActorLocation();
	SpawnRotation = GetActorRotation();

	CurrentHealth = MaxHealth;
	bIsAlive = true;
	bWasKilledByLastDamage = false;
	LastDamageTaken = 0.0f;
	LastAttackTime = -999.0f;
	CurrentAttackInterval = FMath::FRandRange(AttackIntervalMin, AttackIntervalMax);
	UpdateStrafeDirection();

	UpdateHealthText();
	SetEnemyAliveVisual(true);
}

void APGEnemyBot::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateEnemy(DeltaTime);
}

float APGEnemyBot::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	return ApplyBulletDamage(DamageAmount, false, EventInstigator, DamageCauser);
}

float APGEnemyBot::ApplyBulletDamage(float DamageAmount, bool bHeadshot, AController* EventInstigator, AActor* DamageCauser)
{
	bWasKilledByLastDamage = false;
	LastDamageTaken = 0.0f;

	if (!bIsAlive || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	const float OldHealth = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth - DamageAmount, 0.0f, MaxHealth);

	const float DamageApplied = OldHealth - CurrentHealth;
	LastDamageTaken = DamageApplied;

	UpdateHealthText();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Enemy took %.1f damage | Headshot: %s | HP: %.1f/%.1f"),
		DamageApplied,
		bHeadshot ? TEXT("true") : TEXT("false"),
		CurrentHealth,
		MaxHealth
	);

	if (CurrentHealth <= 0.0f)
	{
		bWasKilledByLastDamage = true;
		Die();
	}

	return DamageApplied;
}

bool APGEnemyBot::WasKilledByLastDamage() const
{
	return bWasKilledByLastDamage;
}

bool APGEnemyBot::IsAlive() const
{
	return bIsAlive;
}

void APGEnemyBot::SetRespawnAfterDeath(bool bShouldRespawn)
{
	bRespawnAfterDeath = bShouldRespawn;
}

void APGEnemyBot::UpdateEnemy(float DeltaTime)
{
	if (!bIsAlive || !GetWorld())
	{
		return;
	}

	ACharacter* PlayerCharacterBase = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);
	APGCharacter* PlayerCharacter = Cast<APGCharacter>(PlayerCharacterBase);

	if (!PlayerCharacter)
	{
		return;
	}

	const FVector PlayerLocation = PlayerCharacter->GetActorLocation();
	const FVector EnemyLocation = GetActorLocation();

	FVector ToPlayer = PlayerLocation - EnemyLocation;
	ToPlayer.Z = 0.0f;

	const float DistanceToPlayer = ToPlayer.Size();

	if (DistanceToPlayer > DetectionRange)
	{
		return;
	}

	const FVector Direction = ToPlayer.GetSafeNormal();

	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(Direction.Rotation());
	}

	const bool bCanSeePlayer = HasLineOfSightToPlayer(PlayerCharacter);

	if (DistanceToPlayer <= AttackRange && bCanSeePlayer)
	{
		AttackPlayer(PlayerCharacter);

		if (!Direction.IsNearlyZero())
		{
			if (DistanceToPlayer < PreferredCombatDistance * 0.70f)
			{
				AddActorWorldOffset(-Direction * MoveSpeed * 0.50f * DeltaTime, true);
			}
			else if (DistanceToPlayer < PreferredCombatDistance * 1.35f)
			{
				UpdateStrafeDirection();

				const FVector StrafeVector = Direction.RotateAngleAxis(90.0f, FVector::UpVector);
				AddActorWorldOffset(StrafeVector * StrafeDirection * StrafeSpeed * DeltaTime, true);
			}
		}

		return;
	}

	if (!Direction.IsNearlyZero())
	{
		AddActorWorldOffset(Direction * MoveSpeed * DeltaTime, true);
	}
}

void APGEnemyBot::AttackPlayer(APGCharacter* PlayerCharacter)
{
	if (!PlayerCharacter || !GetWorld())
	{
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();

	if (CurrentTime - LastAttackTime < CurrentAttackInterval)
	{
		return;
	}

	LastAttackTime = CurrentTime;
	CurrentAttackInterval = FMath::FRandRange(AttackIntervalMin, AttackIntervalMax);

	const FVector FireStart = GetFireStartLocation();
	const FVector AimTarget = PlayerCharacter->GetActorLocation() + FVector(0.0f, 0.0f, AimHeightOffset);

	const float DistanceToPlayer = FVector::Dist(FireStart, AimTarget);
	const float DistanceAlpha = FMath::Clamp(DistanceToPlayer / FMath::Max(1.0f, AttackRange), 0.0f, 1.0f);
	const float CurrentSpreadDegrees = FMath::Lerp(EnemyMinimumAimSpreadDegrees, EnemyAimSpreadDegrees, DistanceAlpha);
	const float CurrentSpreadRadians = FMath::DegreesToRadians(CurrentSpreadDegrees);

	const FVector BaseDirection = (AimTarget - FireStart).GetSafeNormal();
	const FVector ShotDirection = FMath::VRandCone(BaseDirection, CurrentSpreadRadians);
	const FVector FireEnd = FireStart + ShotDirection * (AttackRange + 300.0f);

	FHitResult HitResult;

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	const bool bTraceHit = GetWorld()->LineTraceSingleByChannel(
		HitResult,
		FireStart,
		FireEnd,
		ECC_Visibility,
		QueryParams
	);

	const bool bHitPlayer = DoesShotHitPlayer(FireStart, FireEnd, HitResult, bTraceHit, PlayerCharacter);

	if (bShowDebugShot)
	{
		DrawDebugLine(
			GetWorld(),
			FireStart,
			FireEnd,
			bHitPlayer ? FColor::Red : FColor::Blue,
			false,
			0.12f,
			0,
			1.5f
		);
	}

	if (bHitPlayer)
	{
		PlayerCharacter->ApplyPlayerDamage(AttackDamage, this);

		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Enemy fired and hit player | Damage: %.1f | Spread: %.1f | Interval: %.2f"),
			AttackDamage,
			CurrentSpreadDegrees,
			CurrentAttackInterval
		);
	}
	else
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Enemy fired and missed | Spread: %.1f | Interval: %.2f"),
			CurrentSpreadDegrees,
			CurrentAttackInterval
		);
	}
}

bool APGEnemyBot::HasLineOfSightToPlayer(APGCharacter* PlayerCharacter) const
{
	if (!PlayerCharacter || !GetWorld())
	{
		return false;
	}

	const FVector FireStart = GetFireStartLocation();
	const FVector FireEnd = PlayerCharacter->GetActorLocation() + FVector(0.0f, 0.0f, AimHeightOffset);

	FHitResult HitResult;

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	const bool bHit = GetWorld()->LineTraceSingleByChannel(
		HitResult,
		FireStart,
		FireEnd,
		ECC_Visibility,
		QueryParams
	);

	if (!bHit)
	{
		return true;
	}

	return HitResult.GetActor() == PlayerCharacter;
}

bool APGEnemyBot::DoesShotHitPlayer(const FVector& FireStart, const FVector& FireEnd, const FHitResult& HitResult, bool bTraceHit, APGCharacter* PlayerCharacter) const
{
	if (!PlayerCharacter)
	{
		return false;
	}

	if (bTraceHit)
	{
		return HitResult.GetActor() == PlayerCharacter;
	}

	const FVector PlayerCenter = PlayerCharacter->GetActorLocation() + FVector(0.0f, 0.0f, AimHeightOffset);
	const FVector ClosestPoint = FMath::ClosestPointOnSegment(PlayerCenter, FireStart, FireEnd);
	const float DistanceToShot = FVector::Dist(PlayerCenter, ClosestPoint);

	return DistanceToShot <= ShotHitTolerance;
}

FVector APGEnemyBot::GetFireStartLocation() const
{
	return GetActorLocation() + FVector(0.0f, 0.0f, 165.0f);
}

void APGEnemyBot::Die()
{
	if (!bIsAlive)
	{
		return;
	}

	bIsAlive = false;

	TrySpawnDeathPickup();

	SetEnemyAliveVisual(false);
	UpdateHealthText();

	UE_LOG(LogTemp, Error, TEXT("Enemy died"));

	if (bRespawnAfterDeath && GetWorld())
	{
		GetWorldTimerManager().SetTimer(
			RespawnTimerHandle,
			this,
			&APGEnemyBot::Respawn,
			RespawnDelay,
			false
		);
	}
}

void APGEnemyBot::TrySpawnDeathPickup()
{
	if (!bDropPickupOnDeath || !GetWorld() || !DeathPickupClass)
	{
		return;
	}

	const float Roll = FMath::FRand();

	if (Roll > DeathPickupDropChance)
	{
		UE_LOG(LogTemp, Warning, TEXT("Enemy death pickup roll failed | Roll: %.2f | Chance: %.2f"), Roll, DeathPickupDropChance);
		return;
	}

	const FVector PickupSpawnLocation = GetActorLocation() + DeathPickupSpawnOffset;
	const FRotator PickupSpawnRotation = FRotator::ZeroRotator;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	APGEnemyLootPickup* Pickup = GetWorld()->SpawnActor<APGEnemyLootPickup>(
		DeathPickupClass,
		PickupSpawnLocation,
		PickupSpawnRotation,
		SpawnParams
	);

	if (Pickup)
	{
		UE_LOG(LogTemp, Warning, TEXT("Enemy dropped loot pickup"));
	}
}


void APGEnemyBot::Respawn()
{
	bIsAlive = true;
	bWasKilledByLastDamage = false;
	LastDamageTaken = 0.0f;
	CurrentHealth = MaxHealth;
	LastAttackTime = -999.0f;
	CurrentAttackInterval = FMath::FRandRange(AttackIntervalMin, AttackIntervalMax);

	SetActorLocationAndRotation(SpawnLocation, SpawnRotation, false, nullptr, ETeleportType::TeleportPhysics);

	SetEnemyAliveVisual(true);
	UpdateHealthText();

	UE_LOG(LogTemp, Warning, TEXT("Enemy respawned"));
}

void APGEnemyBot::UpdateHealthText()
{
	if (!HealthTextComponent)
	{
		return;
	}

	if (!bIsAlive)
	{
		HealthTextComponent->SetText(FText::FromString(TEXT("RIFLE BOT DOWN\nRESPAWNING...")));
		return;
	}

	const FString HealthString = FString::Printf(
		TEXT("RIFLE BOT\nHP: %.0f / %.0f"),
		CurrentHealth,
		MaxHealth
	);

	HealthTextComponent->SetText(FText::FromString(HealthString));
}

void APGEnemyBot::ConfigureHitbox(UStaticMeshComponent* Component)
{
	if (!Component)
	{
		return;
	}

	Component->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Component->SetCollisionObjectType(ECC_WorldDynamic);
	Component->SetCollisionResponseToAllChannels(ECR_Ignore);
	Component->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	// Importante: o bot ainda toma tiro, mas nao trava/bloqueia o player fisicamente.
	Component->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
}

void APGEnemyBot::SetEnemyAliveVisual(bool bAlive)
{
	if (BodyComponent)
	{
		BodyComponent->SetVisibility(bAlive, true);
		BodyComponent->SetCollisionEnabled(bAlive ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	}

	if (HeadComponent)
	{
		HeadComponent->SetVisibility(bAlive, true);
		HeadComponent->SetCollisionEnabled(bAlive ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	}

	if (HealthTextComponent)
	{
		HealthTextComponent->SetVisibility(true, true);
	}
}

void APGEnemyBot::UpdateStrafeDirection()
{
	if (!GetWorld())
	{
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();

	if (CurrentTime < NextStrafeChangeTime)
	{
		return;
	}

	StrafeDirection = FMath::RandBool() ? 1.0f : -1.0f;
	NextStrafeChangeTime = CurrentTime + FMath::FRandRange(1.0f, 2.3f);
}
