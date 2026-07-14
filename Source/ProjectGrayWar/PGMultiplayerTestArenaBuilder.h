#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "PGMultiplayerTypes.h"

class APGTDMClassInfoBoard;
class APGTDMArenaSign;
class APGTDMSpawnZoneMarker;
class APGTDMLaneRouteMarker;
class APGTDMMatchRulesBoard;
class APGTDMLiveScoreTower;
#include "PGMultiplayerTestArenaBuilder.generated.h"

class UTextRenderComponent;
class APGTeamSpawnPoint;
class APGTDMLoadoutSelectPad;
class APGTDMRoundStatusController;
class APGTDMRespawnStatusController;
class APGTDMTeamBalanceStatusController;
class APGTDMScoreTestPad;
class APGTDMCombatFeedController;

UCLASS()
class PROJECTGRAYWAR_API APGMultiplayerTestArenaBuilder : public AActor
{
	GENERATED_BODY()

public:

	APGMultiplayerTestArenaBuilder();

	virtual void BeginPlay() override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	UTextRenderComponent* BuilderText;

	UPROPERTY(EditAnywhere, Category = "Multiplayer Arena")
	bool bBuildOnBeginPlay;

	UPROPERTY(EditAnywhere, Category = "Multiplayer Arena")
	bool bPreventDuplicateArenaBuilders;

	UPROPERTY(EditAnywhere, Category = "Multiplayer Arena")
	bool bSpawnBlockout;

	UPROPERTY(EditAnywhere, Category = "Multiplayer Arena")
	bool bSpawnTeamSpawns;

	UPROPERTY(EditAnywhere, Category = "Multiplayer Arena")
	bool bSpawnDebugScoreboard;
	UPROPERTY(EditAnywhere, Category = "Multiplayer Arena")
	bool bSpawnTDMRoundStatus;
	UPROPERTY(EditAnywhere, Category = "Multiplayer Arena")
	bool bSpawnTDMRespawnStatus;
	UPROPERTY(EditAnywhere, Category = "Multiplayer Arena")
	bool bSpawnTDMTeamBalanceStatus;

	UPROPERTY(EditAnywhere, Category = "Multiplayer Arena")
	bool bSpawnTDMModeInfo;

	UPROPERTY(EditAnywhere, Category = "Multiplayer Arena")
	bool bSpawnTDMCombatFeed;

	UPROPERTY(EditAnywhere, Category = "Multiplayer Arena")
	bool bSpawnTDMScoreTestPads;
	UPROPERTY(EditAnywhere, Category = "Multiplayer Arena")
	bool bDisableScoreTestPadsForRealPvP;

	UPROPERTY(EditAnywhere, Category = "Multiplayer Arena")
	float ArenaScale;

	UPROPERTY(EditAnywhere, Category = "Multiplayer Arena")
	TSubclassOf<APGTeamSpawnPoint> TeamSpawnPointClass;
	UPROPERTY(EditAnywhere, Category = "Multiplayer Arena|Loadouts")
	bool bSpawnLoadoutPads;

	UPROPERTY(EditAnywhere, Category = "Multiplayer Arena|Loadouts")
	TSubclassOf<APGTDMLoadoutSelectPad> LoadoutSelectPadClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Loadout")
	bool bSpawnTDMClassInfoBoard;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Loadout")
	TSubclassOf<APGTDMClassInfoBoard> TDMClassInfoBoardClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Arena Signs")
	bool bSpawnTDMArenaDirectionSigns;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Arena Signs")
	TSubclassOf<APGTDMArenaSign> TDMArenaSignClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Spawn Zones")
	bool bSpawnTDMSpawnZoneMarkers;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Spawn Zones")
	TSubclassOf<APGTDMSpawnZoneMarker> TDMSpawnZoneMarkerClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Lane Markers")
	bool bSpawnTDMLaneRouteMarkers;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Lane Markers")
	TSubclassOf<APGTDMLaneRouteMarker> TDMLaneRouteMarkerClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Rules Board")
	bool bSpawnTDMMatchRulesBoard;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Rules Board")
	TSubclassOf<APGTDMMatchRulesBoard> TDMMatchRulesBoardClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Live Score")
	bool bSpawnTDMLiveScoreTower;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ProjectGrayWar|TDM|Live Score")
	TSubclassOf<APGTDMLiveScoreTower> TDMLiveScoreTowerClass;

	bool bHasBuilt;

	void BuildMultiplayerTestArena();
	void BuildBlockout();
	void BuildTeamSpawns();
	void BuildDebugSystems();
	void BuildLoadoutPads();
	void BuildTDMClassInfoBoard();
	void BuildTDMArenaDirectionSigns();
	void BuildTDMSpawnZoneMarkers();
	void BuildTDMLaneRouteMarkers();
	void BuildTDMMatchRulesBoard();
	void BuildTDMLiveScoreTower();
	APGTDMLaneRouteMarker* SpawnTDMLaneRouteMarker(const FString& Header, const FString& Body, const FColor& Color, const FVector& Location, float YawDegrees);
	APGTDMSpawnZoneMarker* SpawnTDMSpawnZoneMarker(const FString& Header, const FString& Body, const FColor& Color, const FVector& Location, float YawDegrees);
	APGTDMArenaSign* SpawnTDMArenaSign(const FString& Header, const FString& Body, const FColor& Color, const FVector& Location, float YawDegrees);
	void BuildScoreTestPads();

	void SpawnBlock(const FString& Name, const FVector& Location, const FVector& Scale);
	APGTeamSpawnPoint* SpawnTeamSpawn(EPGTeam Team, const FVector& Location, float YawDegrees);
	APGTDMLoadoutSelectPad* SpawnLoadoutPad(EPGTDMLoadout Loadout, const FVector& Location, float YawDegrees);

	bool ShouldSkipBecauseAnotherBuilderExists() const;

	FVector ToWorld(const FVector& LocalLocation) const;
	FRotator GetYawRotation(float YawDegrees) const;
};
