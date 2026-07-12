#include "PGConcreteCoverBlock.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGConcreteCoverBlock::APGConcreteCoverBlock()
{
	PrimaryActorTick.bCanEverTick = false;

	CoverName = TEXT("CONCRETE COVER");
	CoverScale = FVector(2.8f, 0.75f, 1.15f);
	bShowText = false;

	CoverMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoverMesh"));
	RootComponent = CoverMesh;

	CoverMesh->SetRelativeScale3D(CoverScale);
	CoverMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CoverMesh->SetCollisionObjectType(ECC_WorldStatic);
	CoverMesh->SetCollisionResponseToAllChannels(ECR_Block);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMeshObj.Succeeded())
	{
		CoverMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	CoverText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("CoverText"));
	CoverText->SetupAttachment(CoverMesh);
	CoverText->SetRelativeLocation(FVector(0.0f, 0.0f, 125.0f));
	CoverText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	CoverText->SetHorizontalAlignment(EHTA_Center);
	CoverText->SetVerticalAlignment(EVRTA_TextCenter);
	CoverText->SetWorldSize(22.0f);
}

void APGConcreteCoverBlock::BeginPlay()
{
	Super::BeginPlay();

	if (CoverMesh)
	{
		CoverMesh->SetRelativeScale3D(CoverScale);
	}

	UpdateCoverText();
}

void APGConcreteCoverBlock::UpdateCoverText()
{
	if (!CoverText)
	{
		return;
	}

	CoverText->SetVisibility(bShowText, true);
	CoverText->SetText(FText::FromString(CoverName));
}
