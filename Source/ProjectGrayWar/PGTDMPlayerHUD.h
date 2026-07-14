#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PGTDMPlayerHUD.generated.h"

class APGCharacter;

struct FPGTDMHudFeedMessage
{
	FString Message;
	float ExpireTime = 0.0f;
};

UCLASS()
class PROJECTGRAYWAR_API APGTDMPlayerHUD : public AHUD
{
	GENERATED_BODY()

public:
	APGTDMPlayerHUD();

	virtual void BeginPlay() override;
	virtual void DrawHUD() override;

	// Compatibility/event feed helpers. Kept intentionally simple so old gameplay code can still call the HUD.
	UFUNCTION(BlueprintCallable, Category = "GrayWar|HUD")
	void AddEventFeedMessage(const FString& Message);

	UFUNCTION(BlueprintCallable, Category = "GrayWar|HUD")
	void AddEventFeedEntry(const FString& Message);

	UFUNCTION(BlueprintCallable, Category = "GrayWar|HUD")
	void AddTDMEventMessage(const FString& Message);

	UFUNCTION(BlueprintCallable, Category = "GrayWar|HUD")
	void AddKillFeedMessage(const FString& Killer, const FString& Victim);

	UFUNCTION(BlueprintCallable, Category = "GrayWar|HUD")
	void AddKillFeedMessageText(const FString& Message);

	UFUNCTION(BlueprintCallable, Category = "GrayWar|HUD")
	void ShowMatchWarning(const FString& Message);

	UFUNCTION(BlueprintCallable, Category = "GrayWar|HUD")
	void SetMatchStatusText(const FString& Message);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Clean HUD")
	bool bDrawCleanHUD = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Clean HUD")
	bool bRemoveLegacyWidgetsOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Clean HUD")
	bool bAlwaysRemoveLegacyWidgets = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Clean HUD")
	float FeedMessageLifetime = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GrayWar|Clean HUD")
	float HUDTextScale = 1.0f;

private:
	TArray<FPGTDMHudFeedMessage> FeedMessages;

	int32 LegacyWidgetCleanupFramesRemaining = 0;
	FString MatchStatusText;

	APGCharacter* GetOwningPGCharacter() const;

	void DrawCleanCrosshair();
	void DrawTopMatchBar();
	void DrawBottomLeftStatus(APGCharacter* Character);
	void DrawBottomRightWeapon(APGCharacter* Character);
	void DrawEventFeed();
	void DrawShadowText(const FString& Text, float X, float Y, float Scale, const FColor& Color, bool bRightAlign = false);

	static int32 ReadIntPropertyByNames(const UObject* Object, const TCHAR* const* Names, int32 Count, int32 DefaultValue);
	static float ReadFloatPropertyByNames(const UObject* Object, const TCHAR* const* Names, int32 Count, float DefaultValue);
};