#include "PGBarbedWireDamageZone.h"

#include "PGCharacter.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

APGBarbedWireDamageZone::APGBarbedWireDamageZone()
{
	PrimaryActorTick.bCanEverTick = true;

	DamagePerSecond = 8.0f;
	DamageTickInterval = 0.45f;
	bShowText = true;
	NextDamageTime = 0.0f;

	WireBox = CreateDefaultSubobject<UBoxComponent>(TEXT("WireBox"));
	RootComponent = WireBox;

	WireBox->SetBoxExtent(FVector(240.0f, 65.0f, 65.0f));
	WireBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	WireBox->SetCollisionObjectType(ECC_WorldDynamic);
	WireBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	WireBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	WireBox->SetGenerateOverlapEvents(true);

	WireMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WireMesh"));
	WireMesh->SetupAttachment(WireBox);
	WireMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WireMesh->SetRelativeScale3D(FVector(4.8f, 0.45f, 0.22f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshObj(
		TEXT("/Engine/BasicShapes/Cube.Cube")
	);

	if (CubeMeshObj.Succeeded())
	{
		WireMesh->SetStaticMesh(CubeMeshObj.Object);
	}

	WireText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("WireText"));
	WireText->SetupAttachment(WireBox);
	WireText->SetRelativeLocation(FVector(0.0f, 0.0f, 105.0f));
	WireText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	WireText->SetHorizontalAlignment(EHTA_Center);
	WireText->SetVerticalAlignment(EVRTA_TextCenter);
	WireText->SetWorldSize(20.0f);
}

void APGBarbedWireDamageZone::BeginPlay()
{
	Super::BeginPlay();

	UpdateWireText();
}

void APGBarbedWireDamageZone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	ApplyWireDamage();
}

void APGBarbedWireDamageZone::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	APGCharacter* PlayerCharacter = Cast<APGCharacter>(OtherActor);

	if (PlayerCharacter)
	{
		TrappedPlayer = PlayerCharacter;
		NextDamageTime = 0.0f;

		UE_LOG(LogTemp, Warning, TEXT("Player entered barbed wire"));
	}
}

void APGBarbedWireDamageZone::NotifyActorEndOverlap(AActor* OtherActor)
{
	Super::NotifyActorEndOverlap(OtherActor);

	APGCharacter* PlayerCharacter = Cast<APGCharacter>(OtherActor);

	if (PlayerCharacter && TrappedPlayer.Get() == PlayerCharacter)
	{
		TrappedPlayer = nullptr;

		UE_LOG(LogTemp, Warning, TEXT("Player left barbed wire"));
	}
}

void APGBarbedWireDamageZone::ApplyWireDamage()
{
	if (!GetWorld() || !TrappedPlayer.IsValid())
	{
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();

	if (CurrentTime < NextDamageTime)
	{
		return;
	}

	NextDamageTime = CurrentTime + DamageTickInterval;

	const float DamageAmount = DamagePerSecond * DamageTickInterval;
	TrappedPlayer->ApplyPlayerDamage(DamageAmount, this);

	UE_LOG(LogTemp, Warning, TEXT("Barbed wire damage applied: %.1f"), DamageAmount);
}

void APGBarbedWireDamageZone::UpdateWireText()
{
	if (!WireText)
	{
		return;
	}

	WireText->SetVisibility(bShowText, true);
	WireText->SetText(FText::FromString(TEXT("BARBED WIRE\nDAMAGE ZONE")));
}
