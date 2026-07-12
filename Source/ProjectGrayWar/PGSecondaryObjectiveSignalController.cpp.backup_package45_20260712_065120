#include "PGSecondaryObjectiveSignalController.h"

#include "PGSecondaryObjectiveZone.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

APGSecondaryObjectiveSignalController::APGSecondaryObjectiveSignalController()
{
	PrimaryActorTick.bCanEverTick = true;

	SignalName = TEXT("SECONDARY SIGNAL");
	RefreshInterval = 0.25f;
	WaitingIntensity = 900.0f;
	ActiveIntensity = 3800.0f;
	CompletedIntensity = 5600.0f;
	LightRadius = 700.0f;
	bShowText = true;
	bSnapToCurrentSecondaryObjective = true;
	SecondarySnapOffset = FVector(0.0f, 0.0f, 215.0f);

	NextRefreshTime = 0.0f;
	PulseSeed = FMath::FRandRange(0.0f, 1000.0f);

	CachedCompletedCount = 0;
	CachedTotalCount = 0;
	CachedCurrentProgress = 0.0f;
	bAllSecondariesComplete = false;
	CurrentTrackedObjective = nullptr;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	SignalBaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SignalBaseMesh"));
	SignalBaseMesh->SetupAttachment(SceneRoot);
	SignalBaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 16.0f));
	SignalBaseMesh->SetRelativeScale3D(FVector(0.72f, 0.72f, 0.13f));
	SignalBaseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	SignalOrbMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SignalOrbMesh"));
	SignalOrbMesh->SetupAttachment(SceneRoot);
	SignalOrbMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 88.0f));
	SignalOrbMesh->SetRelativeScale3D(FVector(0.30f, 0.30f, 0.30f));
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
	SignalLight->SetRelativeLocation(FVector(0.0f, 0.0f, 135.0f));
	SignalLight->SetLightColor(FLinearColor(0.55f, 0.2f, 1.0f, 1.0f));
	SignalLight->SetIntensity(WaitingIntensity);
	SignalLight->SetAttenuationRadius(LightRadius);

	SignalText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SignalText"));
	SignalText->SetupAttachment(SceneRoot);
	SignalText->SetRelativeLocation(FVector(0.0f, 0.0f, 230.0f));
	SignalText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	SignalText->SetHorizontalAlignment(EHTA_Center);
	SignalText->SetVerticalAlignment(EVRTA_TextCenter);
	SignalText->SetWorldSize(24.0f);
}

void APGSecondaryObjectiveSignalController::BeginPlay()
{
	Super::BeginPlay();

	CacheSecondaryObjectives();
	UpdateSecondaryState();
	UpdateSignalText();

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	NextRefreshTime = Now + RefreshInterval;

	UE_LOG(LogTemp, Warning, TEXT("Secondary objective signal controller online"));
}

void APGSecondaryObjectiveSignalController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now >= NextRefreshTime)
	{
		UpdateSecondaryState();
		UpdateSignalText();
		NextRefreshTime = Now + RefreshInterval;
	}

	UpdateSignalVisual(DeltaTime);
}

void APGSecondaryObjectiveSignalController::CacheSecondaryObjectives()
{
	CachedSecondaryObjectives.Empty();

	if (!GetWorld())
	{
		return;
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGSecondaryObjectiveZone::StaticClass(), FoundActors);

	for (AActor* Actor : FoundActors)
	{
		if (APGSecondaryObjectiveZone* SecondaryObjective = Cast<APGSecondaryObjectiveZone>(Actor))
		{
			CachedSecondaryObjectives.Add(SecondaryObjective);
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("Secondary objective signal cached objectives: %d"), CachedSecondaryObjectives.Num());
}

void APGSecondaryObjectiveSignalController::UpdateSecondaryState()
{
	if (CachedSecondaryObjectives.Num() == 0)
	{
		CacheSecondaryObjectives();
	}

	CachedCompletedCount = GetCompletedSecondaryCount();
	CachedTotalCount = GetTotalSecondaryCount();
	bAllSecondariesComplete = AreAllSecondariesComplete();

	CurrentTrackedObjective = FindCurrentSecondaryObjective();
	CachedCurrentProgress = GetCurrentProgress();

	if (bSnapToCurrentSecondaryObjective && CurrentTrackedObjective)
	{
		SetActorLocation(CurrentTrackedObjective->GetActorLocation() + SecondarySnapOffset);
	}
}

void APGSecondaryObjectiveSignalController::UpdateSignalVisual(float DeltaTime)
{
	if (!SignalLight || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();

	float PulseSpeed = 3.0f;
	float MinIntensity = WaitingIntensity * 0.55f;
	float MaxIntensity = WaitingIntensity;
	FLinearColor CurrentColor = FLinearColor(0.55f, 0.2f, 1.0f, 1.0f);

	if (bAllSecondariesComplete && CachedTotalCount > 0)
	{
		PulseSpeed = 7.5f;
		MinIntensity = CompletedIntensity * 0.50f;
		MaxIntensity = CompletedIntensity;
		CurrentColor = FLinearColor(0.15f, 1.0f, 0.55f, 1.0f);
	}
	else if (CachedCurrentProgress > 0.01f)
	{
		PulseSpeed = 11.0f;
		MinIntensity = ActiveIntensity * 0.50f;
		MaxIntensity = ActiveIntensity;
		CurrentColor = FLinearColor(0.9f, 0.35f, 1.0f, 1.0f);
	}

	const float Pulse = (FMath::Sin((Time + PulseSeed) * PulseSpeed) + 1.0f) * 0.5f;

	SignalLight->SetLightColor(CurrentColor);
	SignalLight->SetIntensity(FMath::Lerp(MinIntensity, MaxIntensity, Pulse));
	SignalLight->SetAttenuationRadius(LightRadius);

	if (SignalOrbMesh)
	{
		SignalOrbMesh->AddLocalRotation(FRotator(DeltaTime * 55.0f, DeltaTime * 145.0f, DeltaTime * 25.0f));

		const float Scale = FMath::Lerp(
			0.25f,
			bAllSecondariesComplete ? 0.52f : 0.44f,
			Pulse
		);

		SignalOrbMesh->SetRelativeScale3D(FVector(Scale, Scale, Scale));
	}
}

void APGSecondaryObjectiveSignalController::UpdateSignalText()
{
	if (!SignalText)
	{
		return;
	}

	SignalText->SetVisibility(bShowText, true);

	FString StateLine;

	if (CachedTotalCount <= 0)
	{
		StateLine = TEXT("NO SECONDARY OBJECTIVES");
	}
	else if (bAllSecondariesComplete)
	{
		StateLine = TEXT("ALL OPTIONAL OBJECTIVES COMPLETE");
	}
	else if (CachedCurrentProgress > 0.01f)
	{
		StateLine = FString::Printf(
			TEXT("OPTIONAL CAPTURING %.0f%%"),
			CachedCurrentProgress * 100.0f
		);
	}
	else
	{
		StateLine = TEXT("OPTIONAL OBJECTIVE NEARBY");
	}

	const FString Label = FString::Printf(
		TEXT("%s\n%s\nSECONDARY %d/%d"),
		*SignalName,
		*StateLine,
		CachedCompletedCount,
		CachedTotalCount
	);

	SignalText->SetText(FText::FromString(Label));
}

APGSecondaryObjectiveZone* APGSecondaryObjectiveSignalController::FindCurrentSecondaryObjective() const
{
	for (APGSecondaryObjectiveZone* SecondaryObjective : CachedSecondaryObjectives)
	{
		if (SecondaryObjective && !SecondaryObjective->IsCompleted())
		{
			return SecondaryObjective;
		}
	}

	for (APGSecondaryObjectiveZone* SecondaryObjective : CachedSecondaryObjectives)
	{
		if (SecondaryObjective)
		{
			return SecondaryObjective;
		}
	}

	return nullptr;
}

int32 APGSecondaryObjectiveSignalController::GetCompletedSecondaryCount() const
{
	int32 Count = 0;

	for (const APGSecondaryObjectiveZone* SecondaryObjective : CachedSecondaryObjectives)
	{
		if (SecondaryObjective && SecondaryObjective->IsCompleted())
		{
			Count++;
		}
	}

	return Count;
}

int32 APGSecondaryObjectiveSignalController::GetTotalSecondaryCount() const
{
	return CachedSecondaryObjectives.Num();
}

float APGSecondaryObjectiveSignalController::GetCurrentProgress() const
{
	if (CurrentTrackedObjective)
	{
		return FMath::Clamp(CurrentTrackedObjective->GetProgress01(), 0.0f, 1.0f);
	}

	return 0.0f;
}

bool APGSecondaryObjectiveSignalController::AreAllSecondariesComplete() const
{
	if (CachedSecondaryObjectives.Num() <= 0)
	{
		return false;
	}

	for (const APGSecondaryObjectiveZone* SecondaryObjective : CachedSecondaryObjectives)
	{
		if (SecondaryObjective && !SecondaryObjective->IsCompleted())
		{
			return false;
		}
	}

	return true;
}
