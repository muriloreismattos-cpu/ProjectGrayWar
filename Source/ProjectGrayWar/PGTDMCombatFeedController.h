#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGMultiplayerTypes.h"

#include "PGTDMCombatFeedController.generated.h"

class UPointLightComponent;
class UTextRenderComponent;

UCLASS()
class PROJECTGRAYWAR_API APGTDMCombatFeedController : public AActor
{
	GENERATED_BODY()

public:

	APGTDMCombatFeedController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UPointLightComponent* FeedLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* FeedText;

	UPROPERTY(EditAnywhere, Category = "TDM Combat Feed")
	bool bShowCombatFeed;

	UPROPERTY(EditAnywhere, Category = "TDM Combat Feed")
	float RefreshInterval;

	UPROPERTY(EditAnywhere, Category = "TDM Combat Feed")
	float FeedLineLifetime;

	UPROPERTY(EditAnywhere, Category = "TDM Combat Feed")
	int32 MaxFeedLines;

	float NextRefreshTime;

	TMap<FString, int32> LastKnownKills;
	TMap<FString, int32> LastKnownDeaths;
	TMap<FString, int32> LastKnownScores;

	TArray<FString> FeedLines;
	TArray<float> FeedLineExpireTimes;

	void PollScoreboard();
	void PrimeScoreboardCache(const TArray<FPGScoreboardEntry>& Entries);
	void AddFeedLine(const FString& NewLine);
	void RemoveExpiredLines();
	void UpdateFeedText();

	FString BuildTeamPrefix(EPGTeam Team) const;
	FString BuildPhaseLine() const;
};
