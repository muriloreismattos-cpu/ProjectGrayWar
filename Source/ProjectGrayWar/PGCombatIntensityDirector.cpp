#include "PGCombatIntensityDirector.h"

#include "PGEnemyBot.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"

APGCombatIntensityDirector::APGCombatIntensityDirector()
{
	PrimaryActorTick.bCanEverTick = true;

	bEnableCombatScan = true;
	ScanInterval = 0.35f;
	CriticalEnemyDistance = 900.0f;
	LowThreatEnemyCount = 2;
	HighThreatEnemyCount = 6;
	bShowText = true;
	bLogThreatChanges = true;

	NextScanTime = 0.0f;
	AliveEnemyCount = 0;
	NearbyEnemyCount = 0;
	ClosestEnemyDistance = 0.0f;
	ThreatState = TEXT("QUIET");
	PreviousThreatState = TEXT("QUIET");

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	IntensityLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("IntensityLight"));
	IntensityLight->SetupAttachment(SceneRoot);
	IntensityLight->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	IntensityLight->SetLightColor(FLinearColor(0.1f, 0.45f, 1.0f, 1.0f));
	IntensityLight->SetIntensity(750.0f);
	IntensityLight->SetAttenuationRadius(420.0f);

	IntensityText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("IntensityText"));
	IntensityText->SetupAttachment(SceneRoot);
	IntensityText->SetRelativeLocation(FVector(0.0f, 0.0f, 210.0f));
	IntensityText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	IntensityText->SetHorizontalAlignment(EHTA_Center);
	IntensityText->SetVerticalAlignment(EVRTA_TextCenter);
	IntensityText->SetWorldSize(25.0f);
}

void APGCombatIntensityDirector::BeginPlay()
{
	Super::BeginPlay();

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	NextScanTime = Now;

	ScanCombatState();
	UpdateIntensityText();

	UE_LOG(LogTemp, Warning, TEXT("Combat intensity director online"));
}

void APGCombatIntensityDirector::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now >= NextScanTime)
	{
		ScanCombatState();
		NextScanTime = Now + ScanInterval;
	}

	UpdateIntensityVisual(DeltaTime);
	UpdateIntensityText();
}

void APGCombatIntensityDirector::ScanCombatState()
{
	if (!bEnableCombatScan || !GetWorld())
	{
		return;
	}

	AliveEnemyCount = 0;
	NearbyEnemyCount = 0;
	ClosestEnemyDistance = 0.0f;

	AActor* PlayerActor = GetPlayerActor();

	TArray<AActor*> FoundEnemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGEnemyBot::StaticClass(), FoundEnemies);

	for (AActor* Actor : FoundEnemies)
	{
		APGEnemyBot* EnemyBot = Cast<APGEnemyBot>(Actor);

		if (!EnemyBot || !EnemyBot->IsAlive())
		{
			continue;
		}

		AliveEnemyCount++;

		if (PlayerActor)
		{
			const float DistanceToPlayer = FVector::Dist(PlayerActor->GetActorLocation(), EnemyBot->GetActorLocation());

			if (ClosestEnemyDistance <= 0.0f || DistanceToPlayer < ClosestEnemyDistance)
			{
				ClosestEnemyDistance = DistanceToPlayer;
			}

			if (DistanceToPlayer <= CriticalEnemyDistance)
			{
				NearbyEnemyCount++;
			}
		}
	}

	UpdateThreatState();
}

void APGCombatIntensityDirector::UpdateThreatState()
{
	PreviousThreatState = ThreatState;

	if (AliveEnemyCount <= 0)
	{
		ThreatState = TEXT("QUIET");
	}
	else if (NearbyEnemyCount >= 3 || AliveEnemyCount >= HighThreatEnemyCount)
	{
		ThreatState = TEXT("HIGH CONTACT");
	}
	else if (NearbyEnemyCount >= 1 || AliveEnemyCount >= LowThreatEnemyCount)
	{
		ThreatState = TEXT("CONTACT");
	}
	else
	{
		ThreatState = TEXT("SEARCHING");
	}

	if (bLogThreatChanges && ThreatState != PreviousThreatState)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Combat intensity changed | %s | Alive: %d | Nearby: %d | Closest: %.0f"),
			*ThreatState,
			AliveEnemyCount,
			NearbyEnemyCount,
			ClosestEnemyDistance
		);
	}
}

void APGCombatIntensityDirector::UpdateIntensityVisual(float DeltaTime)
{
	if (!IntensityLight || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();

	float PulseSpeed = 2.0f;
	float MinIntensity = 400.0f;
	float MaxIntensity = 950.0f;
	FLinearColor CurrentColor = FLinearColor(0.1f, 0.45f, 1.0f, 1.0f);

	if (ThreatState == TEXT("HIGH CONTACT"))
	{
		PulseSpeed = 13.0f;
		MinIntensity = 2200.0f;
		MaxIntensity = 6200.0f;
		CurrentColor = FLinearColor(1.0f, 0.05f, 0.02f, 1.0f);
	}
	else if (ThreatState == TEXT("CONTACT"))
	{
		PulseSpeed = 8.0f;
		MinIntensity = 1500.0f;
		MaxIntensity = 3900.0f;
		CurrentColor = FLinearColor(1.0f, 0.45f, 0.02f, 1.0f);
	}
	else if (ThreatState == TEXT("SEARCHING"))
	{
		PulseSpeed = 4.0f;
		MinIntensity = 800.0f;
		MaxIntensity = 1900.0f;
		CurrentColor = FLinearColor(0.65f, 0.25f, 1.0f, 1.0f);
	}

	const float Pulse = (FMath::Sin(Time * PulseSpeed) + 1.0f) * 0.5f;

	IntensityLight->SetLightColor(CurrentColor);
	IntensityLight->SetIntensity(FMath::Lerp(MinIntensity, MaxIntensity, Pulse));
}

void APGCombatIntensityDirector::UpdateIntensityText()
{
	if (!IntensityText)
	{
		return;
	}

	IntensityText->SetVisibility(bShowText, true);

	const FString DistanceLine = ClosestEnemyDistance > 0.0f
		? FString::Printf(TEXT("CLOSEST %.0fm"), ClosestEnemyDistance / 100.0f)
		: FString(TEXT("NO CONTACT RANGE"));

	const FString Label = FString::Printf(
		TEXT("COMBAT INTENSITY\n%s\nALIVE %d | NEAR %d\n%s"),
		*ThreatState,
		AliveEnemyCount,
		NearbyEnemyCount,
		*DistanceLine
	);

	IntensityText->SetText(FText::FromString(Label));
}

AActor* APGCombatIntensityDirector::GetPlayerActor() const
{
	if (!GetWorld())
	{
		return nullptr;
	}

	if (ACharacter* PlayerCharacter = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0))
	{
		return PlayerCharacter;
	}

	return UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
}
