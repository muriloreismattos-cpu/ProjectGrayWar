#include "PGTeamSpawnPoint.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGTeamSpawnPoint::APGTeamSpawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;

	SpawnTeam = EPGTeam::Neutral;
	bShowDebugText = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	SpawnMarkerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SpawnMarkerMesh"));
	SpawnMarkerMesh->SetupAttachment(SceneRoot);
	SpawnMarkerMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 18.0f));
	SpawnMarkerMesh->SetRelativeScale3D(FVector(0.45f, 0.45f, 0.10f));
	SpawnMarkerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMeshObj(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	if (CylinderMeshObj.Succeeded())
	{
		SpawnMarkerMesh->SetStaticMesh(CylinderMeshObj.Object);
	}

	SpawnLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("SpawnLight"));
	SpawnLight->SetupAttachment(SceneRoot);
	SpawnLight->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
	SpawnLight->SetIntensity(1200.0f);
	SpawnLight->SetAttenuationRadius(360.0f);

	SpawnText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SpawnText"));
	SpawnText->SetupAttachment(SceneRoot);
	SpawnText->SetRelativeLocation(FVector(0.0f, 0.0f, 165.0f));
	SpawnText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	SpawnText->SetHorizontalAlignment(EHTA_Center);
	SpawnText->SetVerticalAlignment(EVRTA_TextCenter);
	SpawnText->SetWorldSize(24.0f);
}

void APGTeamSpawnPoint::BeginPlay()
{
	Super::BeginPlay();

	UpdateSpawnVisual();
}

void APGTeamSpawnPoint::SetSpawnTeam(EPGTeam NewSpawnTeam)
{
	SpawnTeam = NewSpawnTeam;
	UpdateSpawnVisual();
}

EPGTeam APGTeamSpawnPoint::GetSpawnTeam() const
{
	return SpawnTeam;
}

FVector APGTeamSpawnPoint::GetSpawnLocation() const
{
	return GetActorLocation();
}

FRotator APGTeamSpawnPoint::GetSpawnRotation() const
{
	return GetActorRotation();
}

void APGTeamSpawnPoint::UpdateSpawnVisual()
{
	FLinearColor TeamColor = FLinearColor(0.75f, 0.75f, 0.75f, 1.0f);
	FString TeamName = TEXT("NEUTRAL SPAWN");

	if (SpawnTeam == EPGTeam::TeamOne)
	{
		TeamColor = FLinearColor(0.05f, 0.35f, 1.0f, 1.0f);
		TeamName = TEXT("TEAM ONE SPAWN");
	}
	else if (SpawnTeam == EPGTeam::TeamTwo)
	{
		TeamColor = FLinearColor(1.0f, 0.12f, 0.04f, 1.0f);
		TeamName = TEXT("TEAM TWO SPAWN");
	}
	else if (SpawnTeam == EPGTeam::Spectator)
	{
		TeamColor = FLinearColor(0.25f, 1.0f, 0.45f, 1.0f);
		TeamName = TEXT("SPECTATOR SPAWN");
	}

	if (SpawnLight)
	{
		SpawnLight->SetLightColor(TeamColor);
	}

	if (SpawnText)
	{
		SpawnText->SetVisibility(bShowDebugText, true);
		SpawnText->SetText(FText::FromString(TeamName));
	}
}
