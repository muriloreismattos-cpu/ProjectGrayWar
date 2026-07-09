#include "PGTargetDummy.h"

#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

APGTargetDummy::APGTargetDummy()
{
	PrimaryActorTick.bCanEverTick = false;

	MaxHealth = 100.0f;
	CurrentHealth = MaxHealth;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	RootComponent = MeshComponent;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMesh.Succeeded())
	{
		MeshComponent->SetStaticMesh(CubeMesh.Object);
	}

	MeshComponent->SetWorldScale3D(FVector(0.75f, 0.75f, 1.75f));
}

void APGTargetDummy::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;
}

float APGTargetDummy::TakeDamage(
	float DamageAmount,
	FDamageEvent const& DamageEvent,
	AController* EventInstigator,
	AActor* DamageCauser
)
{
	const float DamageApplied = FMath::Min(CurrentHealth, DamageAmount);
	CurrentHealth -= DamageApplied;

	UE_LOG(LogTemp, Warning, TEXT("Target Dummy took %.1f damage. Health: %.1f"), DamageApplied, CurrentHealth);

	if (CurrentHealth <= 0.0f)
	{
		UE_LOG(LogTemp, Warning, TEXT("Target Dummy destroyed"));
		Destroy();
	}

	return DamageApplied;
}