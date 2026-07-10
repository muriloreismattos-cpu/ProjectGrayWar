#include "PGFragGrenade.h"

#include "PGTargetDummy.h"

#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

APGFragGrenade::APGFragGrenade()
{
	PrimaryActorTick.bCanEverTick = false;

	FuseTime = 2.8f;
	ExplosionRadius = 420.0f;
	ExplosionDamage = 115.0f;
	MinimumExplosionDamage = 35.0f;
	ExplosionDebugTime = 0.45f;
	bHasExploded = false;

	CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComponent"));
	RootComponent = CollisionComponent;

	CollisionComponent->InitSphereRadius(12.0f);
	CollisionComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionComponent->SetCollisionObjectType(ECC_PhysicsBody);
	CollisionComponent->SetCollisionResponseToAllChannels(ECR_Block);
	CollisionComponent->SetSimulatePhysics(false);

	GrenadeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GrenadeMesh"));
	GrenadeMesh->SetupAttachment(CollisionComponent);
	GrenadeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GrenadeMesh->SetRelativeScale3D(FVector(0.22f, 0.22f, 0.22f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(
		TEXT("/Engine/BasicShapes/Sphere.Sphere")
	);

	if (SphereMesh.Succeeded())
	{
		GrenadeMesh->SetStaticMesh(SphereMesh.Object);
	}

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = CollisionComponent;
	ProjectileMovement->InitialSpeed = 0.0f;
	ProjectileMovement->MaxSpeed = 1600.0f;
	ProjectileMovement->ProjectileGravityScale = 1.0f;
	ProjectileMovement->bShouldBounce = true;
	ProjectileMovement->Bounciness = 0.35f;
	ProjectileMovement->Friction = 0.65f;
	ProjectileMovement->BounceVelocityStopSimulatingThreshold = 80.0f;

	ExplosionLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ExplosionLight"));
	ExplosionLight->SetupAttachment(CollisionComponent);
	ExplosionLight->SetVisibility(false);
	ExplosionLight->SetIntensity(12000.0f);
	ExplosionLight->SetAttenuationRadius(520.0f);
}

void APGFragGrenade::BeginPlay()
{
	Super::BeginPlay();

	if (GetWorld())
	{
		GetWorldTimerManager().SetTimer(
			FuseTimerHandle,
			this,
			&APGFragGrenade::Explode,
			FuseTime,
			false
		);
	}
}

void APGFragGrenade::Launch(const FVector& InitialVelocity)
{
	if (ProjectileMovement)
	{
		ProjectileMovement->Velocity = InitialVelocity;
	}
}

void APGFragGrenade::Explode()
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
		2.5f
	);

	if (ExplosionLight)
	{
		ExplosionLight->SetVisibility(true);
	}

	if (GrenadeMesh)
	{
		GrenadeMesh->SetVisibility(false, true);
	}

	if (CollisionComponent)
	{
		CollisionComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (ProjectileMovement)
	{
		ProjectileMovement->StopMovementImmediately();
	}

	TArray<AActor*> IgnoredActors;
	IgnoredActors.Add(this);

	if (GetOwner())
	{
		IgnoredActors.Add(GetOwner());
	}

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
		GetInstigatorController(),
		ECC_Visibility
	);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Frag grenade exploded | Damage: %.1f-%.1f | Radius: %.0f"),
		ExplosionDamage,
		MinimumExplosionDamage,
		ExplosionRadius
	);

	GetWorldTimerManager().SetTimer(
		DestroyAfterExplosionTimerHandle,
		this,
		&APGFragGrenade::FinishExplosion,
		0.12f,
		false
	);
}

void APGFragGrenade::FinishExplosion()
{
	Destroy();
}

float APGFragGrenade::CalculateExplosionDamage(float Distance) const
{
	const float Alpha = FMath::Clamp(Distance / ExplosionRadius, 0.0f, 1.0f);
	return FMath::Lerp(ExplosionDamage, MinimumExplosionDamage, Alpha);
}

