#include "PGMineTrap.h"

#include "PGCharacter.h"
#include "PGEnemyBot.h"

#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

APGMineTrap::APGMineTrap()
{
	PrimaryActorTick.bCanEverTick = true;

	ArmDelay = 0.75f;
	ExplosionDamage = 115.0f;
	MinimumExplosionDamage = 30.0f;
	ExplosionRadius = 430.0f;
	RespawnDelay = 14.0f;
	bRespawnAfterExplosion = true;
	bShowDebugExplosion = true;

	bArmed = false;
	bExploded = false;
	ArmTime = 0.0f;

	TriggerSphere = CreateDefaultSubobject<USphereComponent>(TEXT("TriggerSphere"));
	RootComponent = TriggerSphere;

	TriggerSphere->InitSphereRadius(95.0f);
	TriggerSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerSphere->SetCollisionObjectType(ECC_WorldDynamic);
	TriggerSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerSphere->SetGenerateOverlapEvents(true);

	MineMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MineMesh"));
	MineMesh->SetupAttachment(TriggerSphere);
	MineMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MineMesh->SetRelativeScale3D(FVector(0.65f, 0.65f, 0.10f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMeshObj(
		TEXT("/Engine/BasicShapes/Cylinder.Cylinder")
	);

	if (CylinderMeshObj.Succeeded())
	{
		MineMesh->SetStaticMesh(CylinderMeshObj.Object);
	}

	StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
	StatusLight->SetupAttachment(TriggerSphere);
	StatusLight->SetRelativeLocation(FVector(0.0f, 0.0f, 42.0f));
	StatusLight->SetAttenuationRadius(155.0f);
	StatusLight->SetIntensity(850.0f);

	MineText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("MineText"));
	MineText->SetupAttachment(TriggerSphere);
	MineText->SetRelativeLocation(FVector(0.0f, 0.0f, 110.0f));
	MineText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	MineText->SetHorizontalAlignment(EHTA_Center);
	MineText->SetVerticalAlignment(EVRTA_TextCenter);
	MineText->SetWorldSize(20.0f);
}

void APGMineTrap::BeginPlay()
{
	Super::BeginPlay();

	ArmTime = GetWorld() ? GetWorld()->GetTimeSeconds() + ArmDelay : 0.0f;
	bArmed = false;
	bExploded = false;

	UpdateMineText();
	UpdateStatusLight();
}

void APGMineTrap::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bArmed && !bExploded && GetWorld() && GetWorld()->GetTimeSeconds() >= ArmTime)
	{
		ArmMine();
	}

	UpdateStatusLight();
}

void APGMineTrap::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (!bArmed || bExploded || !OtherActor)
	{
		return;
	}

	if (Cast<APGCharacter>(OtherActor) || Cast<APGEnemyBot>(OtherActor))
	{
		Explode(OtherActor);
	}
}

void APGMineTrap::ArmMine()
{
	bArmed = true;
	UpdateMineText();

	UE_LOG(LogTemp, Warning, TEXT("Mine armed"));
}

void APGMineTrap::Explode(AActor* TriggerActor)
{
	if (bExploded)
	{
		return;
	}

	bExploded = true;
	bArmed = false;

	ApplyExplosionDamage(TriggerActor);

	if (bShowDebugExplosion && GetWorld())
	{
		DrawDebugSphere(
			GetWorld(),
			GetActorLocation(),
			ExplosionRadius,
			32,
			FColor::Orange,
			false,
			2.0f,
			0,
			3.0f
		);
	}

	SetMineVisual(false);
	UpdateMineText();

	if (bRespawnAfterExplosion && GetWorld())
	{
		GetWorldTimerManager().SetTimer(
			RespawnTimerHandle,
			this,
			&APGMineTrap::ResetMine,
			RespawnDelay,
			false
		);
	}

	UE_LOG(LogTemp, Error, TEXT("Mine exploded"));
}

void APGMineTrap::ResetMine()
{
	bExploded = false;
	bArmed = false;
	ArmTime = GetWorld() ? GetWorld()->GetTimeSeconds() + ArmDelay : 0.0f;

	SetMineVisual(true);
	UpdateMineText();

	UE_LOG(LogTemp, Warning, TEXT("Mine reset"));
}

void APGMineTrap::ApplyExplosionDamage(AActor* DamageCauser)
{
	if (!GetWorld())
	{
		return;
	}

	const FVector Origin = GetActorLocation();

	TArray<AActor*> PlayerActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGCharacter::StaticClass(), PlayerActors);

	for (AActor* Actor : PlayerActors)
	{
		APGCharacter* PlayerCharacter = Cast<APGCharacter>(Actor);

		if (!PlayerCharacter)
		{
			continue;
		}

		const float Distance = FVector::Dist(Origin, PlayerCharacter->GetActorLocation());

		if (Distance > ExplosionRadius)
		{
			continue;
		}

		const float Alpha = FMath::Clamp(Distance / FMath::Max(1.0f, ExplosionRadius), 0.0f, 1.0f);
		const float FinalDamage = FMath::Lerp(ExplosionDamage, MinimumExplosionDamage, Alpha);

		PlayerCharacter->ApplyPlayerDamage(FinalDamage, this);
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

		const float Distance = FVector::Dist(Origin, EnemyBot->GetActorLocation());

		if (Distance > ExplosionRadius)
		{
			continue;
		}

		const float Alpha = FMath::Clamp(Distance / FMath::Max(1.0f, ExplosionRadius), 0.0f, 1.0f);
		const float FinalDamage = FMath::Lerp(ExplosionDamage, MinimumExplosionDamage, Alpha);

		EnemyBot->ApplyBulletDamage(FinalDamage, false, nullptr, this);
	}
}

void APGMineTrap::SetMineVisual(bool bVisible)
{
	if (MineMesh)
	{
		MineMesh->SetVisibility(bVisible, true);
	}

	if (TriggerSphere)
	{
		TriggerSphere->SetGenerateOverlapEvents(bVisible);
	}

	if (StatusLight)
	{
		StatusLight->SetVisibility(bVisible, true);
	}
}

void APGMineTrap::UpdateMineText()
{
	if (!MineText)
	{
		return;
	}

	if (bExploded)
	{
		MineText->SetText(FText::FromString(TEXT("MINE\nRECHARGING")));
	}
	else if (bArmed)
	{
		MineText->SetText(FText::FromString(TEXT("MINE\nARMED")));
	}
	else
	{
		MineText->SetText(FText::FromString(TEXT("MINE\nARMING")));
	}
}

void APGMineTrap::UpdateStatusLight()
{
	if (!StatusLight || !GetWorld())
	{
		return;
	}

	if (bExploded)
	{
		StatusLight->SetIntensity(0.0f);
		return;
	}

	const float Blink = (FMath::Sin(GetWorld()->GetTimeSeconds() * (bArmed ? 10.0f : 4.0f)) + 1.0f) * 0.5f;
	StatusLight->SetIntensity(FMath::Lerp(200.0f, 1300.0f, Blink));
	StatusLight->SetLightColor(bArmed ? FLinearColor::Red : FLinearColor(1.0f, 0.75f, 0.1f, 1.0f));
}
