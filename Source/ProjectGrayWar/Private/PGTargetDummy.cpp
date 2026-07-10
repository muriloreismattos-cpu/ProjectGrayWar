#include "PGTargetDummy.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

APGTargetDummy::APGTargetDummy()
{
	PrimaryActorTick.bCanEverTick = false;

	MaxHealth = 100.0f;
	CurrentHealth = MaxHealth;
	bIsAlive = true;

	bRespawnAfterDeath = true;
	RespawnDelay = 2.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	BodyComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyHitbox"));
	BodyComponent->SetupAttachment(SceneRoot);

	HeadComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadHitbox"));
	HeadComponent->SetupAttachment(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMesh.Succeeded())
	{
		BodyComponent->SetStaticMesh(CubeMesh.Object);
		HeadComponent->SetStaticMesh(CubeMesh.Object);
	}

	// O cube da Unreal tem 100 unidades.
	// Body: tronco maior. Head: hitbox separada para o PGCharacter detectar headshot pelo nome do componente.
	BodyComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	BodyComponent->SetRelativeScale3D(FVector(0.70f, 0.45f, 1.35f));

	HeadComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 185.0f));
	HeadComponent->SetRelativeScale3D(FVector(0.45f, 0.45f, 0.45f));

	ConfigureHitbox(BodyComponent);
	ConfigureHitbox(HeadComponent);
}

void APGTargetDummy::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;
	bIsAlive = true;

	SetDummyAliveVisual(true);

	UE_LOG(LogTemp, Warning, TEXT("Target Dummy spawned. Health: %.1f"), CurrentHealth);
}

float APGTargetDummy::TakeDamage(
	float DamageAmount,
	FDamageEvent const& DamageEvent,
	AController* EventInstigator,
	AActor* DamageCauser
)
{
	if (!bIsAlive || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	const float DamageApplied = FMath::Min(CurrentHealth, DamageAmount);
	CurrentHealth -= DamageApplied;

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Target Dummy took %.1f damage. Health: %.1f / %.1f"),
		DamageApplied,
		CurrentHealth,
		MaxHealth
	);

	if (CurrentHealth <= 0.0f)
	{
		Die();
	}

	return DamageApplied;
}

float APGTargetDummy::GetCurrentHealth() const
{
	return CurrentHealth;
}

float APGTargetDummy::GetMaxHealth() const
{
	return MaxHealth;
}

float APGTargetDummy::GetHealthPercent() const
{
	if (MaxHealth <= 0.0f)
	{
		return 0.0f;
	}

	return CurrentHealth / MaxHealth;
}

bool APGTargetDummy::IsAlive() const
{
	return bIsAlive;
}

void APGTargetDummy::Respawn()
{
	CurrentHealth = MaxHealth;
	bIsAlive = true;

	SetDummyAliveVisual(true);

	UE_LOG(LogTemp, Warning, TEXT("Target Dummy respawned. Health: %.1f"), CurrentHealth);
}

void APGTargetDummy::ConfigureHitbox(UStaticMeshComponent* HitboxComponent)
{
	if (!HitboxComponent)
	{
		return;
	}

	HitboxComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	HitboxComponent->SetCollisionObjectType(ECC_WorldDynamic);
	HitboxComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	HitboxComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	HitboxComponent->SetGenerateOverlapEvents(false);
}

void APGTargetDummy::SetDummyAliveVisual(bool bAlive)
{
	const ECollisionEnabled::Type CollisionState = bAlive
		? ECollisionEnabled::QueryOnly
		: ECollisionEnabled::NoCollision;

	if (BodyComponent)
	{
		BodyComponent->SetVisibility(bAlive, true);
		BodyComponent->SetCollisionEnabled(CollisionState);
	}

	if (HeadComponent)
	{
		HeadComponent->SetVisibility(bAlive, true);
		HeadComponent->SetCollisionEnabled(CollisionState);
	}
}

void APGTargetDummy::Die()
{
	if (!bIsAlive)
	{
		return;
	}

	CurrentHealth = 0.0f;
	bIsAlive = false;

	UE_LOG(LogTemp, Warning, TEXT("Target Dummy killed"));

	SetDummyAliveVisual(false);

	if (bRespawnAfterDeath && GetWorld())
	{
		GetWorldTimerManager().ClearTimer(RespawnTimerHandle);
		GetWorldTimerManager().SetTimer(
			RespawnTimerHandle,
			this,
			&APGTargetDummy::Respawn,
			RespawnDelay,
			false
		);
	}
}