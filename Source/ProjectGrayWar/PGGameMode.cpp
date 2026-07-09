// Fill out your copyright notice in the Description page of Project Settings.


#include "PGGameMode.h"
#include "PGCharacter.h"
#include "PGPlayerController.h"

APGGameMode::APGGameMode()
{
	DefaultPawnClass = APGCharacter::StaticClass();
	PlayerControllerClass = APGPlayerController::StaticClass();
}