#include "PGExtractionSignalController.h"

#include "PGExtractionZone.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

APGExtractionSignalController::APGExtractionSignalController()
{
	PrimaryActorTick.bCanEverTick = true;

	SignalName = TEXT("EXTRACTION SIGNAL");
	RefreshInterval = 0.25f;
	LockedLightIntensity = 450.0f;
	UnlockedLightIntensity = 4200.0f;
	CompleteLightIntensity = 6800.0f;
	LightRadius = 850.0f;
	bShowText = true;
	bSnapToExtractionZone = true;
	ExtractionSnapOffset = FVector(0.0f, 0.0f, 215.0f);

	NextRefreshTime = 0.0f;
	PulseSeed = FMath::FRandRange(0.0f, 1000.0f);
	bCachedExtractionUnlocked = false;
	bCachedExtractionComplete = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	SignalBaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SignalBaseMesh"));
	SignalBaseMesh->SetupAttachment(SceneRoot);
	SignalBaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 20.0f));
	SignalBaseMesh->SetRelativeScale3D(FVector(0.72f, 0.72f, 0.18f));
	SignalBaseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	SignalOrbMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SignalOrbMesh"));
	SignalOrbMesh->SetupAttachment(SceneRoot);
	SignalOrbMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
	SignalOrbMesh->SetRelativeScale3D(FVector(0.34f, 0.34f, 0.34f));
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
	SignalLight->SetLightColor(FLinearColor(1.0f, 0.08f, 0.03f, 1.0f));
	SignalLight->SetIntensity(LockedLightIntensity);
	SignalLight->SetAttenuationRadius(LightRadius);

	SignalText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SignalText"));
	SignalText->SetupAttachment(SceneRoot);
	SignalText->SetRelativeLocation(FVector(0.0f, 0.0f, 240.0f));
	SignalText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	SignalText->SetHorizontalAlignment(EHTA_Center);
	SignalText->SetVerticalAlignment(EVRTA_TextCenter);
	SignalText->SetWorldSize(28.0f);
}

void APGExtractionSignalController::BeginPlay()
{
	Super::BeginPlay();

	CacheExtractions();
	UpdateExtractionState();
	UpdateSignalText();

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	NextRefreshTime = Now + RefreshInterval;

	UE_LOG(LogTemp, Warning, TEXT("Extraction signal controller online"));
}

void APGExtractionSignalController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (Now >= NextRefreshTime)
	{
		UpdateExtractionState();
		UpdateSignalText();
		NextRefreshTime = Now + RefreshInterval;
	}

	UpdateSignalVisual(DeltaTime);
}

void APGExtractionSignalController::CacheExtractions()
{
	CachedExtractions.Empty();

	if (!GetWorld())
	{
		return;
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APGExtractionZone::StaticClass(), FoundActors);

	for (AActor* Actor : FoundActors)
	{
		if (APGExtractionZone* Extraction = Cast<APGExtractionZone>(Actor))
		{
			CachedExtractions.Add(Extraction);
		}
	}

	if (bSnapToExtractionZone)
	{
		if (APGExtractionZone* PrimaryExtraction = GetPrimaryExtraction())
		{
			SetActorLocation(PrimaryExtraction->GetActorLocation() + ExtractionSnapOffset);
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("Extraction signal cached extractions: %d"), CachedExtractions.Num());
}

void APGExtractionSignalController::UpdateExtractionState()
{
	if (CachedExtractions.Num() == 0)
	{
		CacheExtractions();
	}

	bCachedExtractionUnlocked = IsExtractionUnlocked();
	bCachedExtractionComplete = IsExtractionComplete();
}

void APGExtractionSignalController::UpdateSignalVisual(float DeltaTime)
{
	if (!SignalLight || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();
	float PulseSpeed = 2.5f;
	float MinIntensity = LockedLightIntensity * 0.65f;
	float MaxIntensity = LockedLightIntensity;
	FLinearColor CurrentColor = FLinearColor(1.0f, 0.08f, 0.03f, 1.0f);

	if (bCachedExtractionComplete)
	{
		PulseSpeed = 8.0f;
		MinIntensity = CompleteLightIntensity * 0.55f;
		MaxIntensity = CompleteLightIntensity;
		CurrentColor = FLinearColor(0.1f, 0.75f, 1.0f, 1.0f);
	}
	else if (bCachedExtractionUnlocked)
	{
		PulseSpeed = 6.0f;
		MinIntensity = UnlockedLightIntensity * 0.45f;
		MaxIntensity = UnlockedLightIntensity;
		CurrentColor = FLinearColor(0.0f, 1.0f, 0.22f, 1.0f);
	}

	const float Pulse = (FMath::Sin((Time + PulseSeed) * PulseSpeed) + 1.0f) * 0.5f;

	SignalLight->SetLightColor(CurrentColor);
	SignalLight->SetIntensity(FMath::Lerp(MinIntensity, MaxIntensity, Pulse));
	SignalLight->SetAttenuationRadius(LightRadius);

	if (SignalOrbMesh)
	{
		SignalOrbMesh->AddLocalRotation(FRotator(0.0f, DeltaTime * (bCachedExtractionUnlocked ? 130.0f : 45.0f), 0.0f));

		const float Scale = bCachedExtractionUnlocked
			? FMath::Lerp(0.30f, 0.48f, Pulse)
			: FMath::Lerp(0.28f, 0.36f, Pulse);

		SignalOrbMesh->SetRelativeScale3D(FVector(Scale, Scale, Scale));
	}
}

void APGExtractionSignalController::UpdateSignalText()
{
	if (!SignalText)
	{
		return;
	}

	SignalText->SetVisibility(bShowText, true);

	FString StateLine;

	if (bCachedExtractionComplete)
	{
		StateLine = TEXT("EVAC COMPLETE");
	}
	else if (bCachedExtractionUnlocked)
	{
		StateLine = TEXT("EXTRACTION ACTIVE\nMOVE TO GREEN SIGNAL");
	}
	else
	{
		StateLine = TEXT("EXTRACTION LOCKED\nSECURE OBJECTIVE FIRST");
	}

	const FString Label = FString::Printf(
		TEXT("%s\n%s"),
		*SignalName,
		*StateLine
	);

	SignalText->SetText(FText::FromString(Label));
}

APGExtractionZone* APGExtractionSignalController::GetPrimaryExtraction() const
{
	for (APGExtractionZone* Extraction : CachedExtractions)
	{
		if (Extraction)
		{
			return Extraction;
		}
	}

	return nullptr;
}

bool APGExtractionSignalController::IsExtractionUnlocked() const
{
	for (const APGExtractionZone* Extraction : CachedExtractions)
	{
		if (Extraction && Extraction->IsExtractionUnlocked())
		{
			return true;
		}
	}

	return false;
}

bool APGExtractionSignalController::IsExtractionComplete() const
{
	for (const APGExtractionZone* Extraction : CachedExtractions)
	{
		if (Extraction && Extraction->IsExtracted())
		{
			return true;
		}
	}

	return false;
}
