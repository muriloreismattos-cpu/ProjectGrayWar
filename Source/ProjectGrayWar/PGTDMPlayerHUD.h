#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PGTDMPlayerHUD.generated.h"

UCLASS()
class PROJECTGRAYWAR_API APGTDMPlayerHUD : public AHUD
{
	GENERATED_BODY()

public:
	APGTDMPlayerHUD();

	virtual void BeginPlay() override;
	virtual void DrawHUD() override;
};
