#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PGMultiplayerTypes.h"

#include "PGTDMPlayerHUD.generated.h"

class APGMultiplayerGameState;
class APGMultiplayerPlayerState;
class UFont;

UCLASS()
class PROJECTGRAYWAR_API APGTDMPlayerHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	void DrawLine(const FString& Text, float X, float& Y, const FColor& Color, float Scale = 1.0f);
	void DrawTopMatchBar(const APGMultiplayerGameState* PGGameState);
	void DrawLocalPlayerPanel(const APGMultiplayerPlayerState* PGPlayerState, const APGMultiplayerGameState* PGGameState);
	void DrawMiniScoreboard(const APGMultiplayerGameState* PGGameState);
	void DrawKillFeedPanel(const APGMultiplayerGameState* PGGameState);
	void DrawPhaseBanner(const APGMultiplayerGameState* PGGameState);

	FString GetPhaseLabel(const APGMultiplayerGameState* PGGameState) const;
	FString GetTeamLabelFromState(const APGMultiplayerPlayerState* PGPlayerState) const;
	FString GetTeamLabel(EPGTeam Team) const;
	FColor GetTeamColor(EPGTeam Team) const;
	UFont* GetHUDFont() const;
};
