#include "PGTargetDummy.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

APGTargetDummy::APGTargetDummy()
{
	PrimaryActorTick.bCanEverTick = false;

	MaxHealth = 100.0f;
	CurrentHealth = MaxHealth;
	bIsAlive = true;
	bWasKilledByLastDamage = false;
	LastDamageTaken = 0.0f;

	bRespawnAfterDeath = true;
	RespawnDelay = 2.0f;

	DamageTextDisplayTime = 0.55f;
	HitPulseScale = 1.08f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	BodyComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyHitbox"));
	BodyComponent->SetupAttachment(SceneRoot);

	HeadComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadHitbox"));
	HeadComponent->SetupAttachment(SceneRoot);

	HealthTextComponent = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HealthText"));
	HealthTextComponent->SetupAttachment(SceneRoot);

	DamageTextComponent = CreateDefaultSubobject<UTextRenderComponent>(TEXT("DamageText"));
	DamageTextComponent->SetupAttachment(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMesh.Succeeded())
	{
		BodyComponent->SetStaticMesh(CubeMesh.Object);
		HeadComponent->SetStaticMesh(CubeMesh.Object);
	}

	BodyComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	BodyDefaultScale = FVector(0.70f, 0.45f, 1.35f);
	BodyComponent->SetRelativeScale3D(BodyDefaultScale);

	HeadComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 185.0f));
	HeadDefaultScale = FVector(0.45f, 0.45f, 0.45f);
	HeadComponent->SetRelativeScale3D(HeadDefaultScale);

	HealthTextComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 245.0f));
	HealthTextComponent->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	HealthTextComponent->SetHorizontalAlignment(EHTA_Center);
	HealthTextComponent->SetWorldSize(22.0f);
	HealthTextComponent->SetTextRenderColor(FColor::Green);
	HealthTextComponent->SetText(FText::FromString(TEXT("HP: 100 / 100")));

	DamageTextComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 275.0f));
	DamageTextComponent->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	DamageTextComponent->SetHorizontalAlignment(EHTA_Center);
	DamageTextComponent->SetWorldSize(26.0f);
	DamageTextComponent->SetTextRenderColor(FColor::White);
	DamageTextComponent->SetText(FText::FromString(TEXT("")));
	DamageTextComponent->SetVisibility(false);

	ConfigureHitbox(BodyComponent);
	ConfigureHitbox(HeadComponent);
}

void APGTargetDummy::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;
	bIsAlive = true;
	bWasKilledByLastDamage = false;
	LastDamageTaken = 0.0f;

	SetDummyAliveVisual(true);
	UpdateHealthText();

	UE_LOG(LogTemp, Warning, TEXT("Target Dummy spawned. Health: %.1f"), CurrentHealth);
}

float APGTargetDummy::TakeDamage(
	float DamageAmount,
	FDamageEvent const& DamageEvent,
	AController* EventInstigator,
	AActor* DamageCauser
)
{
	return HandleDamage(DamageAmount, false, EventInstigator, DamageCauser);
}

float APGTargetDummy::ApplyBulletDamage(
	float DamageAmount,
	bool bHeadshot,
	AController* EventInstigator,
	AActor* DamageCauser
)
{
	return HandleDamage(DamageAmount, bHeadshot, EventInstigator, DamageCauser);
}

float APGTargetDummy::HandleDamage(
	float DamageAmount,
	bool bHeadshot,
	AController* EventInstigator,
	AActor* DamageCauser
)
{
	if (!bIsAlive || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	bWasKilledByLastDamage = false;

	const float DamageApplied = FMath::Min(CurrentHealth, DamageAmount);
	CurrentHealth -= DamageApplied;
	LastDamageTaken = DamageApplied;

	const bool bKilled = CurrentHealth <= 0.0f;
	bWasKilledByLastDamage = bKilled;

	UpdateHealthText();
	ShowDamageText(DamageApplied, bHeadshot, bKilled);
	PlayHitPulse();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Target Dummy took %.1f damage%s. Health: %.1f / %.1f"),
		DamageApplied,
		bHeadshot ? TEXT(" [HEADSHOT]") : TEXT(""),
		CurrentHealth,
		MaxHealth
	);

	if (bKilled)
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

bool APGTargetDummy::WasKilledByLastDamage() const
{
	return bWasKilledByLastDamage;
}

float APGTargetDummy::GetLastDamageTaken() const
{
	return LastDamageTaken;
}

void APGTargetDummy::Respawn()
{
	CurrentHealth = MaxHealth;
	bIsAlive = true;
	bWasKilledByLastDamage = false;
	LastDamageTaken = 0.0f;

	ResetHitPulse();
	SetDummyAliveVisual(true);
	UpdateHealthText();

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

void APGTargetDummy::UpdateHealthText()
{
	if (!HealthTextComponent)
	{
		return;
	}

	if (bIsAlive)
	{
		const FString HealthString = FString::Printf(
			TEXT("HP: %.0f / %.0f"),
			CurrentHealth,
			MaxHealth
		);

		HealthTextComponent->SetText(FText::FromString(HealthString));
		HealthTextComponent->SetTextRenderColor(FColor::Green);
	}
	else
	{
		HealthTextComponent->SetText(FText::FromString(TEXT("RESPAWNING...")));
		HealthTextComponent->SetTextRenderColor(FColor::Orange);
	}

	HealthTextComponent->SetVisibility(true);
}

void APGTargetDummy::ShowDamageText(float DamageApplied, bool bHeadshot, bool bKilled)
{
	if (!DamageTextComponent || !GetWorld())
	{
		return;
	}

	FString DamageString;

	if (bKilled)
	{
		DamageString = FString::Printf(TEXT("KILL\n-%.0f"), DamageApplied);
		DamageTextComponent->SetTextRenderColor(FColor::Red);
		DamageTextComponent->SetWorldSize(34.0f);
	}
	else if (bHeadshot)
	{
		DamageString = FString::Printf(TEXT("HEADSHOT\n-%.0f"), DamageApplied);
		DamageTextComponent->SetTextRenderColor(FColor::Yellow);
		DamageTextComponent->SetWorldSize(30.0f);
	}
	else
	{
		DamageString = FString::Printf(TEXT("-%.0f"), DamageApplied);
		DamageTextComponent->SetTextRenderColor(FColor::White);
		DamageTextComponent->SetWorldSize(26.0f);
	}

	DamageTextComponent->SetText(FText::FromString(DamageString));
	DamageTextComponent->SetVisibility(true);

	GetWorldTimerManager().ClearTimer(DamageTextTimerHandle);
	GetWorldTimerManager().SetTimer(
		DamageTextTimerHandle,
		this,
		&APGTargetDummy::HideDamageText,
		DamageTextDisplayTime,
		false
	);
}

void APGTargetDummy::HideDamageText()
{
	if (DamageTextComponent)
	{
		DamageTextComponent->SetVisibility(false);
	}
}

void APGTargetDummy::PlayHitPulse()
{
	if (!GetWorld() || !bIsAlive)
	{
		return;
	}

	if (BodyComponent)
	{
		BodyComponent->SetRelativeScale3D(BodyDefaultScale * HitPulseScale);
	}

	if (HeadComponent)
	{
		HeadComponent->SetRelativeScale3D(HeadDefaultScale * HitPulseScale);
	}

	GetWorldTimerManager().ClearTimer(HitPulseTimerHandle);
	GetWorldTimerManager().SetTimer(
		HitPulseTimerHandle,
		this,
		&APGTargetDummy::ResetHitPulse,
		0.055f,
		false
	);
}

void APGTargetDummy::ResetHitPulse()
{
	if (BodyComponent)
	{
		BodyComponent->SetRelativeScale3D(BodyDefaultScale);
	}

	if (HeadComponent)
	{
		HeadComponent->SetRelativeScale3D(HeadDefaultScale);
	}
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

	if (!bAlive)
	{
		UpdateHealthText();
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