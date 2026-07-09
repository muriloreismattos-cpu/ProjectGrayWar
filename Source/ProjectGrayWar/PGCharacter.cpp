// Fill out your copyright notice in the Description page of Project Settings.


#include "PGCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "DrawDebugHelpers.h"

#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "InputMappingContext.h"
#include "InputAction.h"


APGCharacter::APGCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// Movement tuning - base estilo FPS arcade clássico
	WalkSpeed = 600.0f;
	SprintSpeed = 820.0f;

	// FOV tuning - sprint leve, estilo COD clássico
	NormalFOV = 90.0f;
	SprintFOV = 96.0f;
	TargetFOV = NormalFOV;
	FOVInterpSpeed = 8.0f;

	// Weapon / Fire tuning
	FireRange = 10000.0f;

	// 10 tiros por segundo = rifle automático arcade
	FireRate = 10.0f;
	TimeBetweenShots = 1.0f / FireRate;
	LastFireTime = -TimeBetweenShots;
	bIsFiring = false;

	// Recoil tuning - temporário universal
	RecoilPitch = 0.45f;
	RecoilYawMin = -0.15f;
	RecoilYawMax = 0.15f;

	// Character rotation setup
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = false;

	// Velocidade
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;

	// Feeling de movimento - mais seco, responsivo e menos "escorregadio"
	GetCharacterMovement()->MaxAcceleration = 8192.0f;
	GetCharacterMovement()->BrakingDecelerationWalking = 8192.0f;
	GetCharacterMovement()->GroundFriction = 12.0f;

	// Pulo - menos flutuante
	GetCharacterMovement()->JumpZVelocity = 390.0f;
	GetCharacterMovement()->AirControl = 0.18f;

	// First person camera
	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));
	FirstPersonCamera->bUsePawnControlRotation = true;
	FirstPersonCamera->SetFieldOfView(NormalFOV);

	// Load Enhanced Input assets directly from Content/Core/Input
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> MappingContextObj(
		TEXT("/Game/Core/Input/IMC_Player.IMC_Player")
	);

	if (MappingContextObj.Succeeded())
	{
		DefaultMappingContext = MappingContextObj.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> MoveActionObj(
		TEXT("/Game/Core/Input/IA_Move.IA_Move")
	);

	if (MoveActionObj.Succeeded())
	{
		MoveAction = MoveActionObj.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> LookActionObj(
		TEXT("/Game/Core/Input/IA_Look.IA_Look")
	);

	if (LookActionObj.Succeeded())
	{
		LookAction = LookActionObj.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> JumpActionObj(
		TEXT("/Game/Core/Input/IA_Jump.IA_Jump")
	);

	if (JumpActionObj.Succeeded())
	{
		JumpAction = JumpActionObj.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> SprintActionObj(
		TEXT("/Game/Core/Input/IA_Sprint.IA_Sprint")
	);

	if (SprintActionObj.Succeeded())
	{
		SprintAction = SprintActionObj.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> FireActionObj(
		TEXT("/Game/Core/Input/IA_Fire.IA_Fire")
	);

	if (FireActionObj.Succeeded())
	{
		FireAction = FireActionObj.Object;
	}
}


void APGCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (FirstPersonCamera)
	{
		FirstPersonCamera->SetFieldOfView(NormalFOV);
	}

	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
				LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				if (DefaultMappingContext)
				{
					InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
				}
			}
		}
	}
}


void APGCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Interpolação suave do FOV
	if (FirstPersonCamera)
	{
		const float CurrentFOV = FirstPersonCamera->FieldOfView;
		const float NewFOV = FMath::FInterpTo(CurrentFOV, TargetFOV, DeltaTime, FOVInterpSpeed);

		FirstPersonCamera->SetFieldOfView(NewFOV);
	}

	// Rifle automático: enquanto o botão estiver pressionado, tenta atirar respeitando fire rate
	if (bIsFiring)
	{
		TryFire();
	}
}


void APGCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APGCharacter::Move);
		}

		if (LookAction)
		{
			EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APGCharacter::Look);
		}

		if (JumpAction)
		{
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &APGCharacter::StartJump);
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &APGCharacter::StopJump);
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Canceled, this, &APGCharacter::StopJump);
		}

		if (SprintAction)
		{
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &APGCharacter::StartSprint);
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &APGCharacter::StopSprint);
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Canceled, this, &APGCharacter::StopSprint);
		}

		if (FireAction)
		{
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &APGCharacter::StartFire);
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Completed, this, &APGCharacter::StopFire);
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Canceled, this, &APGCharacter::StopFire);
		}
	}
}


void APGCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller)
	{
		const FRotator ControlRotation = Controller->GetControlRotation();
		const FRotator YawRotation(0.0f, ControlRotation.Yaw, 0.0f);

		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}


void APGCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();

	AddControllerYawInput(LookAxisVector.X);
	AddControllerPitchInput(LookAxisVector.Y);
}


void APGCharacter::StartJump()
{
	Jump();
}


void APGCharacter::StopJump()
{
	StopJumping();
}


void APGCharacter::StartSprint()
{
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
	TargetFOV = SprintFOV;
}


void APGCharacter::StopSprint()
{
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	TargetFOV = NormalFOV;
}


void APGCharacter::StartFire()
{
	bIsFiring = true;
	TryFire();
}


void APGCharacter::StopFire()
{
	bIsFiring = false;
}


void APGCharacter::TryFire()
{
	if (!GetWorld())
	{
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();

	if (CurrentTime - LastFireTime < TimeBetweenShots)
	{
		return;
	}

	LastFireTime = CurrentTime;
	Fire();
}


void APGCharacter::Fire()
{
	if (!FirstPersonCamera || !GetWorld())
	{
		return;
	}

	const FVector TraceStart = FirstPersonCamera->GetComponentLocation();
	const FVector TraceEnd = TraceStart + FirstPersonCamera->GetForwardVector() * FireRange;

	FHitResult HitResult;

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	const bool bHit = GetWorld()->LineTraceSingleByChannel(
		HitResult,
		TraceStart,
		TraceEnd,
		ECC_Visibility,
		QueryParams
	);

	const FVector DebugEnd = bHit ? HitResult.ImpactPoint : TraceEnd;

	DrawDebugLine(
		GetWorld(),
		TraceStart,
		DebugEnd,
		bHit ? FColor::Green : FColor::Red,
		false,
		0.15f,
		0,
		1.5f
	);

	if (bHit)
	{
		DrawDebugPoint(
			GetWorld(),
			HitResult.ImpactPoint,
			8.0f,
			FColor::Yellow,
			false,
			0.15f
		);

		if (AActor* HitActor = HitResult.GetActor())
		{
			UE_LOG(LogTemp, Warning, TEXT("Hit: %s"), *HitActor->GetName());
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Shot missed"));
	}

	ApplyRecoil();
}


void APGCharacter::ApplyRecoil()
{
	// Recoil vertical: joga a mira para cima
	AddControllerPitchInput(-RecoilPitch);

	// Recoil horizontal: pequena variação lateral aleatória
	const float RandomYaw = FMath::FRandRange(RecoilYawMin, RecoilYawMax);
	AddControllerYawInput(RandomYaw);
}