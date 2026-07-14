#include "PGTDMLoadoutSelectPad.h"
#include "PGCharacter.h"

#include "PGMultiplayerGameState.h"
#include "PGMultiplayerPlayerState.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "UObject/ConstructorHelpers.h"

APGTDMLoadoutSelectPad::APGTDMLoadoutSelectPad()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	PadLoadout = EPGTDMLoadout::Assault;
	bOnlyChangeLoadoutDuringWarmup = true;
	RepeatSelectionCooldownSeconds = 0.75f;
	PadScale = FVector(1.35f, 1.35f, 0.18f);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	PadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadMesh"));
	PadMesh->SetupAttachment(SceneRoot);
	PadMesh->SetRelativeScale3D(PadScale);
	PadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMeshObj(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	if (CylinderMeshObj.Succeeded())
	{
		PadMesh->SetStaticMesh(CylinderMeshObj.Object);
	}

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(SceneRoot);
	TriggerBox->SetBoxExtent(FVector(125.0f, 125.0f, 95.0f));
	TriggerBox->SetRelativeLocation(FVector(0.0f, 0.0f, 80.0f));
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	LabelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelText"));
	LabelText->SetupAttachment(SceneRoot);
	LabelText->SetRelativeLocation(FVector(0.0f, 0.0f, 135.0f));
	LabelText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	LabelText->SetHorizontalAlignment(EHTA_Center);
	LabelText->SetVerticalAlignment(EVRTA_TextCenter);
	LabelText->SetWorldSize(28.0f);
	LabelText->SetText(FText::FromString(TEXT("LOADOUT")));

	PadLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PadLight"));
	PadLight->SetupAttachment(SceneRoot);
	PadLight->SetRelativeLocation(FVector(0.0f, 0.0f, 80.0f));
	PadLight->SetIntensity(650.0f);
	PadLight->SetAttenuationRadius(230.0f);
}

void APGTDMLoadoutSelectPad::BeginPlay()
{
	Super::BeginPlay();

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &APGTDMLoadoutSelectPad::HandleTriggerBeginOverlap);
	}

	UpdateVisuals();
}

void APGTDMLoadoutSelectPad::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateVisuals();
}

void APGTDMLoadoutSelectPad::SetPadLoadout(EPGTDMLoadout NewLoadout)
{
	PadLoadout = NewLoadout;
	UpdateVisuals();
}

EPGTDMLoadout APGTDMLoadoutSelectPad::GetPadLoadout() const
{
	return PadLoadout;
}

void APGTDMLoadoutSelectPad::HandleTriggerBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult
)
{
	ApplyLoadoutToActor(OtherActor);
}

void APGTDMLoadoutSelectPad::ApplyLoadoutToActor(AActor* OtherActor)
{
	if (!HasAuthority() || !OtherActor || !GetWorld())
	{
		return;
	}

	if (bOnlyChangeLoadoutDuringWarmup)
	{
		const APGMultiplayerGameState* PGGameState = GetWorld()->GetGameState<APGMultiplayerGameState>();

		if (PGGameState && PGGameState->GetMatchPhase() == EPGMultiplayerMatchPhase::InProgress)
		{
			// PG TDM loadout pad live-match gate
			return;
		}
	}

	AController* Controller = nullptr;

	if (APawn* Pawn = Cast<APawn>(OtherActor))
	{
		Controller = Pawn->GetController();
	}

	if (!Controller)
	{
		Controller = OtherActor->GetInstigatorController();
	}

	if (!Controller)
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();

	if (float* LastSelectionTime = LastSelectionTimeByController.Find(Controller))
	{
		if (Now - *LastSelectionTime < RepeatSelectionCooldownSeconds)
		{
			return;
		}
	}

	LastSelectionTimeByController.Add(Controller, Now);

	APGMultiplayerPlayerState* PGPlayerState = Controller->GetPlayerState<APGMultiplayerPlayerState>();

	if (!PGPlayerState)
	{
		return;
	}

	PGPlayerState->SetSelectedLoadout(PadLoadout);
		int32 CODPresetIndex = 0;

		switch (PadLoadout)
		{
		case EPGTDMLoadout::Assault:
			CODPresetIndex = 0;
			break;

		case EPGTDMLoadout::SMG:
			CODPresetIndex = 1;
			break;

		case EPGTDMLoadout::Marksman:
			CODPresetIndex = 2;
			break;

		case EPGTDMLoadout::Support:
			CODPresetIndex = 3;
			break;

		default:
			CODPresetIndex = 0;
			break;
		}

		PGPlayerState->BuildDefaultCreateClassPresets();
		PGPlayerState->SetActiveCreateClassIndex(CODPresetIndex);

		// PG COD create class bridge from prototype loadout pad
	if (APGMultiplayerGameState* LoadoutSummaryGameState = GetWorld()->GetGameState<APGMultiplayerGameState>())
	{
		// PG loadout gameplay summary feed message
		LoadoutSummaryGameState->AddKillFeedMessage(
			FString::Printf(
				TEXT("%s: %s"),
				*PGPlayerState->GetLoadoutDisplayName(),
				*PGPlayerState->GetLoadoutGameplaySummary()
			)
		);
	}
	if (APGMultiplayerGameState* AnnouncerGameState = GetWorld()->GetGameState<APGMultiplayerGameState>())
	{
		// PG announcer loadout select feed message
		AnnouncerGameState->AddKillFeedMessage(
			FString::Printf(
				TEXT("%s selected %s"),
				*PGPlayerState->GetPlayerName(),
				*GetLoadoutLabel()
			)
		);
	}
	if (APGCharacter* PGCharacter = Cast<APGCharacter>(Controller->GetPawn()))
	{
		// PG loadout pad applies gameplay modifiers
		PGCharacter->ApplyTDMLoadoutGameplayModifiers();
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("TDM loadout selected | Player: %s | Loadout: %s"),
		*PGPlayerState->GetPlayerName(),
		*GetLoadoutLabel()
	);
}

void APGTDMLoadoutSelectPad::UpdateVisuals()
{
	const FColor LoadoutColor = GetLoadoutColor();

	if (LabelText)
	{
		const FString Label = FString::Printf(TEXT("%s\nLOADOUT"), *GetLoadoutLabel());
		LabelText->SetText(FText::FromString(Label));
		LabelText->SetTextRenderColor(LoadoutColor);
	}

	if (PadLight)
	{
		PadLight->SetLightColor(LoadoutColor);
	}

	if (PadMesh)
	{
		PadMesh->SetWorldScale3D(PadScale);
	}
}

FString APGTDMLoadoutSelectPad::GetLoadoutLabel() const
{
	switch (PadLoadout)
	{
	case EPGTDMLoadout::Assault:
		return TEXT("ASSAULT");
	case EPGTDMLoadout::SMG:
		return TEXT("SMG");
	case EPGTDMLoadout::Marksman:
		return TEXT("MARKSMAN");
	case EPGTDMLoadout::Support:
		return TEXT("SUPPORT");
	default:
		return TEXT("UNKNOWN");
	}
}

FColor APGTDMLoadoutSelectPad::GetLoadoutColor() const
{
	switch (PadLoadout)
	{
	case EPGTDMLoadout::Assault:
		return FColor(255, 230, 120);
	case EPGTDMLoadout::SMG:
		return FColor(120, 220, 255);
	case EPGTDMLoadout::Marksman:
		return FColor(255, 130, 100);
	case EPGTDMLoadout::Support:
		return FColor(140, 255, 150);
	default:
		return FColor::White;
	}
}
