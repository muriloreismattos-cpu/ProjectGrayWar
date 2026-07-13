#pragma once

#include "CoreMinimal.h"

#include "PGMultiplayerGameMode.h"

#include "PGTeamDeathmatchGameMode.generated.h"

UCLASS()
class PROJECTGRAYWAR_API APGTeamDeathmatchGameMode : public APGMultiplayerGameMode
{
	GENERATED_BODY()

public:

	APGTeamDeathmatchGameMode();

	virtual void BeginPlay() override;
	virtual void StartMatchRound() override;
	virtual void EndMatchRound() override;
	virtual void NotifyPlayerKilled(AController* KillerController, AController* VictimController) override;
};
