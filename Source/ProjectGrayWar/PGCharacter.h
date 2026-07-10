#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "TimerManager.h"

#include "PGCharacter.generated.h"

class UCameraComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UInputMappingContext;
class UInputAction;
class UUserWidget;
class UTextBlock;
class USoundBase;
class UMaterialInterface;

UCLASS()
class PROJECTGRAYWAR_API APGCharacter : public ACharacter
{
	GENERATED_BODY()

public:

	APGCharacter();

protected:

	virtual void BeginPlay() override;

public:

	virtual void Tick(float DeltaTime) override;

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

private:

	// Camera
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	UCameraComponent* FirstPersonCamera;

	// First person weapon mesh
	UPROPERTY(VisibleAnywhere, Category = "Weapon Visuals")
	UStaticMeshComponent* WeaponMesh;

	// MP7 extra parts
	UPROPERTY(VisibleAnywhere, Category = "Weapon Visuals")
	UStaticMeshComponent* WeaponBarForFirearmSight;

	UPROPERTY(VisibleAnywhere, Category = "Weapon Visuals")
	UStaticMeshComponent* WeaponBarForFrontSight;

	UPROPERTY(VisibleAnywhere, Category = "Weapon Visuals")
	UStaticMeshComponent* WeaponButtstock;

	UPROPERTY(VisibleAnywhere, Category = "Weapon Visuals")
	UStaticMeshComponent* WeaponFirearmSight;

	UPROPERTY(VisibleAnywhere, Category = "Weapon Visuals")
	UStaticMeshComponent* WeaponFoldingHandle;

	UPROPERTY(VisibleAnywhere, Category = "Weapon Visuals")
	UStaticMeshComponent* WeaponFrontSight;

	UPROPERTY(VisibleAnywhere, Category = "Weapon Visuals")
	UStaticMeshComponent* WeaponMagazine;

	// Magazine reload visual animation
	FVector MagazineRestLocation;
	FVector MagazineReloadLocation;

	float ReloadStartTime;
	float MagazineDropStartTime;
	float MagazineDropDuration;
	float MagazineInsertStartTime;
	float MagazineInsertDuration;

	// Temporary muzzle flash light
	UPROPERTY(VisibleAnywhere, Category = "Weapon Visuals")
	UPointLightComponent* MuzzleFlashLight;

	FTimerHandle MuzzleFlashTimerHandle;
	float MuzzleFlashDuration;

	// Enhanced Input
	UPROPERTY()
	UInputMappingContext* DefaultMappingContext;

	UPROPERTY()
	UInputAction* MoveAction;

	UPROPERTY()
	UInputAction* LookAction;

	UPROPERTY()
	UInputAction* JumpAction;

	UPROPERTY()
	UInputAction* SprintAction;

	UPROPERTY()
	UInputAction* FireAction;

	UPROPERTY()
	UInputAction* ReloadAction;

	UPROPERTY()
	UInputAction* AimAction;

	// Movement tuning
	float WalkSpeed;
	float SprintSpeed;
	float AimWalkSpeed;

	// Look sensitivity tuning
	float LookSensitivity;
	float AimLookSensitivity;

	// FOV tuning
	float NormalFOV;
	float SprintFOV;
	float AimFOV;
	float TargetFOV;
	float FOVInterpSpeed;

	// Weapon / Fire tuning
	float FireRange;
	float FireRate;
	float TimeBetweenShots;
	float LastFireTime;
	bool bIsFiring;
	bool bIsSprinting;
	bool bIsAiming;

	// Accuracy / Spread tuning
	float HipFireSpreadDegrees;
	float AimSpreadDegrees;
	float SprintSpreadDegrees;

	// Damage tuning
	float WeaponDamage;
	float HeadshotMultiplier;

	// Ammo / Reload
	int32 MaxAmmoInMagazine;
	int32 CurrentAmmoInMagazine;
	int32 ReserveAmmo;

	float ReloadDuration;
	bool bIsReloading;

	FTimerHandle ReloadTimerHandle;

	// Debug
	bool bShowDebugFire;

	// Weapon audio
	UPROPERTY()
	USoundBase* FireSound;

	UPROPERTY()
	USoundBase* HitMarkerSound;

	UPROPERTY()
	USoundBase* ReloadSound;

	UPROPERTY()
	USoundBase* EmptyClickSound;

	float EmptyClickCooldown;
	float LastEmptyClickTime;

	// Impact visuals
	UPROPERTY()
	UMaterialInterface* BulletHoleDecal;

	FVector BulletHoleSize;
	float BulletHoleLifeSpan;

	// Camera recoil tuning - temporário universal, depois vai para cada arma
	float RecoilPitch;
	float RecoilYawMin;
	float RecoilYawMax;

	// Weapon visual recoil tuning
	FVector WeaponRestLocation;
	FRotator WeaponRestRotation;

	FVector WeaponReloadLocation;
	FRotator WeaponReloadRotation;

	FVector WeaponAimLocation;
	FRotator WeaponAimRotation;

	FVector WeaponSprintLocation;
	FRotator WeaponSprintRotation;

	float WeaponVisualReturnSpeed;
	float WeaponReloadInterpSpeed;
	float WeaponAimInterpSpeed;
	float WeaponSprintInterpSpeed;

	float WeaponVisualKickBack;
	float WeaponVisualKickUp;
	float WeaponVisualPitchKick;
	float WeaponVisualYawKick;

	// Weapon bob tuning
	float WeaponBobTime;
	float WeaponBobWalkSpeed;
	float WeaponBobSprintSpeed;
	float WeaponBobWalkAmount;
	float WeaponBobSprintAmount;
	float WeaponBobInterpSpeed;

	// Weapon sway tuning
	float WeaponSwayTargetYaw;
	float WeaponSwayTargetPitch;
	float WeaponSwayCurrentYaw;
	float WeaponSwayCurrentPitch;

	float WeaponSwayAmount;
	float WeaponSwayMaxAmount;
	float WeaponSwayInterpSpeed;
	float WeaponSwayReturnSpeed;

	// Crosshair UI
	UPROPERTY()
	TSubclassOf<UUserWidget> CrosshairWidgetClass;

	UPROPERTY()
	UUserWidget* CrosshairWidget;

	// Ammo HUD UI
	UPROPERTY()
	TSubclassOf<UUserWidget> AmmoHUDWidgetClass;

	UPROPERTY()
	UUserWidget* AmmoHUDWidget;

	UPROPERTY()
	UTextBlock* AmmoText;

	UPROPERTY()
	UTextBlock* ReloadText;

	// Hitmarker UI
	UPROPERTY()
	TSubclassOf<UUserWidget> HitMarkerWidgetClass;

	UPROPERTY()
	UUserWidget* HitMarkerWidget;

	FTimerHandle HitMarkerTimerHandle;
	float HitMarkerDisplayTime;

	// Input functions
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	void StartJump();
	void StopJump();

	void StartSprint();
	void StopSprint();
	void StartAim();
	void StopAim();
	void UpdateTargetFOV();

	void StartFire();
	void StopFire();
	void TryFire();
	void Fire();

	void StartReload();
	void FinishReload();

	void ApplyRecoil();
	void ApplyWeaponVisualRecoil();

	void UpdateMagazineVisualReload(float DeltaTime);

	void PlayReloadSound();
	void PlayEmptyClickSound();

	// HUD functions
	void InitializeAmmoHUD();
	void UpdateAmmoHUD();
	void SetReloadHUDVisible(bool bVisible);
	void SetCrosshairVisible(bool bVisible);
	void UpdateCrosshairVisibility();

	// Hitmarker functions
	void ShowHitMarker();
	void HideHitMarker();

	// Impact functions
	void SpawnBulletHole(const FHitResult& HitResult);

	// Muzzle flash functions
	void ShowMuzzleFlash();
	void HideMuzzleFlash();
};