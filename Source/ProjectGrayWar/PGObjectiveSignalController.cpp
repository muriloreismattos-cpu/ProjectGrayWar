#include "PGObjectiveSignalController.h"

#include "PGObjectiveZone.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

APGObjectiveSignalController::APGObjectiveSignalController()
{
	PrimaryActorTick.bCanEverTick = true;

	SignalName = TEXT("OBJECTIVE SIGNAL");
	RefreshInterval = 0.20f;
	LockedIntensity = 1600.0f;
	CapturingIntensity = 4200.0f;
	CapturedIntensity = 6200.0f;
	LightRadius = 800.0f;
	bShowText = true;
	bSnapToObjectiveZone = true;
	ObjectiveSnapOffset = FVector(0.0f, 0.0f, 225.0f);

	NextRefreshTime = 0.0f;
	PulseSeed = FMath::FRandRange(0.0f, 1000.0f);
	bCachedObjectiveCaptured = false;
	CachedCaptureProgress = 0.0f;
	CachedObjectiveName = TEXT("PRIMARY OBJECTIVE");

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	SignalBaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SignalBaseMesh"));
	SignalBaseMesh->SetupAttachment(SceneRoot);
	SignalBaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 16.0f));
	SignalBaseMesh->SetRelativeScale3D(FVector(0.85f, 0.85f, 0.16f));
	SignalBaseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	SignalOrbMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SignalOrbMesh"));
	SignalOrbMesh->SetupAttachment(SceneRoot);
	SignalOrbMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
	SignalOrbMesh->SetRelativeScale3D(FVector(0.38f, 0.38f, 0.38f));
	SignalOrbMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMeshObj(
		TEXT("/Engine/BasicShapes/Cylinder.Cylinder")
	);

	if (CylinderMeshObj.Succeeded())
	{
		SignalBaseMesh->SetStaticMesh(CylinderMeshObj.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMeshObj(
		TEXT("/Engine/BasicShapes/Sphere.Sphere")
	);

	if (SphereMeshObj.Succeeded())
	{
		SignalOrbMesh->SetStaticMesh(SphereMeshObj.Object);
	}

	SignalLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("SignalLight"));
	SignalLight->SetupAttachment(SceneRoot);
	SignalLight->SetRelativeLocation(FVector(0.0f, 0.0f, 145.0f));
	SignalLight->SetLightColor(FLinearColor(1.0f, 0.22f, 0.03f, 1.0f));
	SignalLight->SetIntensity(LockedIntensity);
	SignalLight->SetAttenuationRadius(LightRadius);

	SignalText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SignalText"));
	SignalText->SetupAttachment(SceneRoot);
	SignalText->SetRelativeLocation(FVector(0.0f, 0.0f, 245.0f));
	SignalText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	SignalText->SetHorizontalAlignment(EHTA_Center);
	SignalText->SetVerticalAlignment(EVRTA_TextCenter);
	SignalText->SetWorldSize(28.0f);
}

void APGObjectiveSignalController::BeginPlay()
{
	Super::BeginPlay();

	CacheObjectives();
	UpdateObjectiveState();
	UpdateSignalText();

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	NextRefreshTime = Now + RefreshInterval;

	UE_LOG(LogTemp, Warning, TEXT("Objective signal controller online"));
}

void APGObjectiveSignalController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now >= NextRefreshTime)
	{
		UpdateObjectiveState();
		UpdateSignalText();
		NextRefreshTime = Now + RefreshInterval;
	}

	UpdateSignalVisual(DeltaTime);
}

void APGObjectiveSignalController::CacheObjectives()
{
	CachedObjectives.Empty();

	if (!GetWorld())
	{
		return;
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGObjectiveZone::StaticClass(), FoundActors);

	for (AActor* Actor : FoundActors)
	{
		if (APGObjectiveZone* Objective = Cast<APGObjectiveZone>(Actor))
		{
			CachedObjectives.Add(Objective);
		}
	}

	if (bSnapToObjectiveZone)
	{
		if (APGObjectiveZone* PrimaryObjective = GetPrimaryObjective())
		{
			SetActorLocation(PrimaryObjective->GetActorLocation() + ObjectiveSnapOffset);
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("Objective signal cached objectives: %d"), CachedObjectives.Num());
}

void APGObjectiveSignalController::UpdateObjectiveState()
{
	if (CachedObjectives.Num() == 0)
	{
		CacheObjectives();
	}

	bCachedObjectiveCaptured = IsObjectiveCaptured();
	CachedCaptureProgress = GetObjectiveProgress();
	CachedObjectiveName = GetPrimaryObjectiveName();
}

void APGObjectiveSignalController::UpdateSignalVisual(float DeltaTime)
{
	if (!SignalLight || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();

	float PulseSpeed = 3.0f;
	float MinIntensity = LockedIntensity * 0.55f;
	float MaxIntensity = LockedIntensity;
	FLinearColor CurrentColor = FLinearColor(1.0f, 0.22f, 0.03f, 1.0f);

	if (bCachedObjectiveCaptured)
	{
		PulseSpeed = 7.0f;
		MinIntensity = CapturedIntensity * 0.55f;
		MaxIntensity = CapturedIntensity;
		CurrentColor = FLinearColor(0.0f, 1.0f, 0.25f, 1.0f);
	}
	else if (CachedCaptureProgress > 0.01f)
	{
		PulseSpeed = 10.0f;
		MinIntensity = CapturingIntensity * 0.50f;
		MaxIntensity = CapturingIntensity;
		CurrentColor = FLinearColor(1.0f, 0.72f, 0.05f, 1.0f);
	}

	const float Pulse = (FMath::Sin((Time + PulseSeed) * PulseSpeed) + 1.0f) * 0.5f;

	SignalLight->SetLightColor(CurrentColor);
	SignalLight->SetIntensity(FMath::Lerp(MinIntensity, MaxIntensity, Pulse));
	SignalLight->SetAttenuationRadius(LightRadius);

	if (SignalOrbMesh)
	{
		SignalOrbMesh->AddLocalRotation(FRotator(DeltaTime * 35.0f, DeltaTime * 115.0f, 0.0f));

		const float Scale = FMath::Lerp(
			0.30f,
			bCachedObjectiveCaptured ? 0.58f : 0.48f,
			Pulse
		);

		SignalOrbMesh->SetRelativeScale3D(FVector(Scale, Scale, Scale));
	}
}

void APGObjectiveSignalController::UpdateSignalText()
{
	if (!SignalText)
	{
		return;
	}

	SignalText->SetVisibility(bShowText, true);

	FString StateLine;

	if (bCachedObjectiveCaptured)
	{
		StateLine = TEXT("OBJECTIVE SECURED");
	}
	else if (CachedCaptureProgress > 0.01f)
	{
		StateLine = FString::Printf(
			TEXT("CAPTURING %.0f%%"),
			CachedCaptureProgress * 100.0f
		);
	}
	else
	{
		StateLine = TEXT("SECURE THIS POSITION");
	}

	const FString Label = FString::Printf(
		TEXT("%s\n%s\n%s"),
		*SignalName,
		*CachedObjectiveName,
		*StateLine
	);

	SignalText->SetText(FText::FromString(Label));
}

APGObjectiveZone* APGObjectiveSignalController::GetPrimaryObjective() const
{
	for (APGObjectiveZone* Objective : CachedObjectives)
	{
		if (Objective)
		{
			return Objective;
		}
	}

	return nullptr;
}

bool APGObjectiveSignalController::IsObjectiveCaptured() const
{
	for (const APGObjectiveZone* Objective : CachedObjectives)
	{
		if (Objective && Objective->IsCaptured())
		{
			return true;
		}
	}

	return false;
}

float APGObjectiveSignalController::GetObjectiveProgress() const
{
	float BestProgress = 0.0f;

	for (const APGObjectiveZone* Objective : CachedObjectives)
	{
		if (Objective)
		{
			BestProgress = FMath::Max(BestProgress, Objective->GetCaptureProgress01());
		}
	}

	return FMath::Clamp(BestProgress, 0.0f, 1.0f);
}

FString APGObjectiveSignalController::GetPrimaryObjectiveName() const
{
	if (const APGObjectiveZone* Objective = GetPrimaryObjective())
	{
		return Objective->GetObjectiveName();
	}

	return TEXT("PRIMARY OBJECTIVE");
}
