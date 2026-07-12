#include "PGBattlefieldPropsSpawner.h"

#include "PGBarbedWireDamageZone.h"
#include "PGConcreteCoverBlock.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

APGBattlefieldPropsSpawner::APGBattlefieldPropsSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	bSpawnOnBeginPlay = true;
	bSpawnExtraCover = true;
	bSpawnBarbedWire = true;
	bSpawnRubble = true;
	PropsScale = 1.0f;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	PropsText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("PropsText"));
	PropsText->SetupAttachment(SceneRoot);
	PropsText->SetRelativeLocation(FVector(0.0f, 0.0f, 180.0f));
	PropsText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	PropsText->SetHorizontalAlignment(EHTA_Center);
	PropsText->SetVerticalAlignment(EVRTA_TextCenter);
	PropsText->SetWorldSize(26.0f);
	PropsText->SetText(FText::FromString(TEXT("BATTLEFIELD PROPS")));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	CubeMesh = CubeMeshObj.Succeeded() ? CubeMeshObj.Object : nullptr;
}

void APGBattlefieldPropsSpawner::BeginPlay()
{
	Super::BeginPlay();

	if (bSpawnOnBeginPlay)
	{
		SpawnBattlefieldProps();
	}
}

void APGBattlefieldPropsSpawner::SpawnBattlefieldProps()
{
	if (bSpawnExtraCover)
	{
		SpawnExtraCover();
	}

	if (bSpawnBarbedWire)
	{
		SpawnBarbedWire();
	}

	if (bSpawnRubble)
	{
		SpawnRubble();
	}

	if (PropsText)
	{
		PropsText->SetText(FText::FromString(TEXT("BATTLEFIELD PROPS ACTIVE\ncover / wire / rubble")));
	}

	UE_LOG(LogTemp, Warning, TEXT("Battlefield props spawned"));
}

void APGBattlefieldPropsSpawner::SpawnExtraCover()
{
	if (!GetWorld())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	const TArray<FVector> CoverLocations =
	{
		FVector(-1580.0f, -840.0f, 35.0f),
		FVector(-1180.0f, 180.0f, 35.0f),
		FVector(-220.0f, -1120.0f, 35.0f),
		FVector(420.0f, 980.0f, 35.0f),
		FVector(1160.0f, -220.0f, 35.0f),
		FVector(1620.0f, 880.0f, 35.0f)
	};

	const TArray<float> CoverYaw =
	{
		8.0f,
		92.0f,
		-14.0f,
		24.0f,
		86.0f,
		-20.0f
	};

	for (int32 Index = 0; Index < CoverLocations.Num(); Index++)
	{
		APGConcreteCoverBlock* Cover = GetWorld()->SpawnActor<APGConcreteCoverBlock>(
			APGConcreteCoverBlock::StaticClass(),
			ToWorld(CoverLocations[Index]),
			ToWorldRotation(FRotator(0.0f, CoverYaw[Index], 0.0f)),
			SpawnParams
		);

#if WITH_EDITOR
		if (Cover)
		{
			Cover->SetActorLabel(FString::Printf(TEXT("Auto_Cover_%d"), Index));
		}
#endif
	}
}

void APGBattlefieldPropsSpawner::SpawnBarbedWire()
{
	if (!GetWorld())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	const TArray<FVector> WireLocations =
	{
		FVector(-760.0f, 760.0f, 40.0f),
		FVector(720.0f, -760.0f, 40.0f),
		FVector(1720.0f, 520.0f, 40.0f),
		FVector(-1720.0f, -420.0f, 40.0f)
	};

	const TArray<float> WireYaw =
	{
		25.0f,
		-35.0f,
		90.0f,
		90.0f
	};

	for (int32 Index = 0; Index < WireLocations.Num(); Index++)
	{
		GetWorld()->SpawnActor<APGBarbedWireDamageZone>(
			APGBarbedWireDamageZone::StaticClass(),
			ToWorld(WireLocations[Index]),
			ToWorldRotation(FRotator(0.0f, WireYaw[Index], 0.0f)),
			SpawnParams
		);
	}
}

void APGBattlefieldPropsSpawner::SpawnRubble()
{
	SpawnStaticBlock(TEXT("Rubble_A"), FVector(-520.0f, -260.0f, 0.0f), FRotator(0.0f, 18.0f, 0.0f), FVector(1.3f, 0.5f, 0.22f));
	SpawnStaticBlock(TEXT("Rubble_B"), FVector(-470.0f, -190.0f, 4.0f), FRotator(0.0f, -31.0f, 0.0f), FVector(0.8f, 0.42f, 0.18f));
	SpawnStaticBlock(TEXT("Rubble_C"), FVector(900.0f, 520.0f, 0.0f), FRotator(0.0f, -12.0f, 0.0f), FVector(1.5f, 0.45f, 0.20f));
	SpawnStaticBlock(TEXT("Rubble_D"), FVector(960.0f, 580.0f, 6.0f), FRotator(0.0f, 44.0f, 0.0f), FVector(0.9f, 0.40f, 0.18f));
	SpawnStaticBlock(TEXT("Rubble_E"), FVector(1480.0f, -920.0f, 0.0f), FRotator(0.0f, 60.0f, 0.0f), FVector(1.2f, 0.5f, 0.22f));
	SpawnStaticBlock(TEXT("Rubble_F"), FVector(-1450.0f, 970.0f, 0.0f), FRotator(0.0f, -72.0f, 0.0f), FVector(1.25f, 0.5f, 0.22f));
}

AActor* APGBattlefieldPropsSpawner::SpawnStaticBlock(const FString& Label, const FVector& LocalLocation, const FRotator& LocalRotation, const FVector& Scale)
{
	if (!GetWorld() || !CubeMesh)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AStaticMeshActor* StaticMeshActor = GetWorld()->SpawnActor<AStaticMeshActor>(
		AStaticMeshActor::StaticClass(),
		ToWorld(LocalLocation),
		ToWorldRotation(LocalRotation),
		SpawnParams
	);

	if (!StaticMeshActor || !StaticMeshActor->GetStaticMeshComponent())
	{
		return StaticMeshActor;
	}

#if WITH_EDITOR
	StaticMeshActor->SetActorLabel(Label);
#endif

	UStaticMeshComponent* MeshComponent = StaticMeshActor->GetStaticMeshComponent();
	MeshComponent->SetStaticMesh(CubeMesh);
	MeshComponent->SetWorldScale3D(Scale * PropsScale);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	MeshComponent->SetCollisionResponseToAllChannels(ECR_Block);

	return StaticMeshActor;
}

FVector APGBattlefieldPropsSpawner::ToWorld(const FVector& LocalLocation) const
{
	const FVector ScaledLocation = LocalLocation * PropsScale;
	return GetActorLocation() + GetActorRotation().RotateVector(ScaledLocation);
}

FRotator APGBattlefieldPropsSpawner::ToWorldRotation(const FRotator& LocalRotation) const
{
	return GetActorRotation() + LocalRotation;
}
