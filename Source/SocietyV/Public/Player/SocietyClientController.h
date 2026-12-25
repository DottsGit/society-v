#pragma once

#include "CoreMinimal.h"
#include "Net/SocietyNetController.h"
#include "SocietyClientController.generated.h"

class ASocietyHexMapActor;

UENUM(BlueprintType)
enum class ESocietyActiveScreen : uint8
{
	WorldMap,
	CityScreen,
	ChooseProduction,
	TechTree,
	SocialPolicies,
	Religion,
	TradeRoutes,
	Diplomacy,
	MainMenu
};

UCLASS()
class SOCIETYV_API ASocietyClientController : public ASocietyNetController
{
	GENERATED_BODY()

public:
	ASocietyClientController();

	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void SetupInputComponent() override;

	bool HasSelectedHex() const { return bHasSelectedHex; }
	FHexCoord GetSelectedHex() const { return SelectedHex; }
	bool HasHoveredHex() const { return bHasHoveredHex; }
	FHexCoord GetHoveredHex() const { return HoveredHex; }
	int32 GetSelectedUnitId() const { return SelectedUnitId; }
	int32 GetSelectedCityId() const { return SelectedCityId; }
	int32 GetBombardingCityId() const { return BombardingCityId; }
	bool IsMovePreviewActive() const { return bRightMouseHeld && SelectedUnitId != INDEX_NONE && bHasHoveredHex; }
	const TArray<FHexCoord>& GetMovePreviewPath() const { return MovePreviewPath; }
	int32 GetMovePreviewTurns() const { return MovePreviewTurns; }
	bool GetMovePreviewIsAttack() const { return bMovePreviewIsAttack; }
	void StartCityBombard(int32 CityId);
	void CancelCityBombard();
	void GetCityBombardTargets(int32 CityId, TArray<FHexCoord>& OutTargets) const;
	bool HasAnyCityBombardTarget(int32 CityId) const;
	void TriggerCityBombard(int32 CityId, const FHexCoord& TargetHex);
	const FString& GetLastStatusBanner() const { return LastStatusBanner; }
	ASocietyHexMapActor* GetHexMapActor() const { return HexMapActor; }
	ESocietyActiveScreen GetActiveScreen() const { return ActiveScreen; }
	bool IsCtrlHeld() const;

	// Screen & gameplay actions invoked by Art Deco HUD
	void SetActiveScreen(ESocietyActiveScreen NewScreen);
	void OpenCityScreen(int32 CityId);
	void OpenChooseProductionScreen(int32 CityId);
	void TriggerCycleCity(int32 Direction);
	void ToggleCityProductionMenu();
	void ToggleCityBuyTileMode();
	void ToggleCityPurchaseMode();
	bool GetCityProductionMenuOpen() const { return bCityProductionMenuOpen; }
	bool GetCityBuyTileMode() const { return bCityBuyTileMode; }
	bool GetCityPurchaseMode() const { return bCityPurchaseMode; }
	void SetPolicyIdeologyTab(bool bIdeology);
	bool GetPolicyIdeologyTab() const { return bPolicyIdeologyTab; }
	void SetSelectedPolicyBranch(FName BranchId);
	FName GetSelectedPolicyBranch() const { return SelectedPolicyBranch; }

	int32 ComputeLocalTileBuyCost(const FCityState& City, const FHexCoord& Hex) const;
	void GetPurchasableTilesForCity(int32 CityId, TArray<TPair<FHexCoord, int32>>& OutTiles) const;
	void TriggerBuyTile(int32 CityId, const FHexCoord& Hex);
	void TriggerToggleWorkTile(int32 CityId, const FHexCoord& Hex);
	void TriggerSetCityFocus(int32 CityId, int32 FocusInt);
	void TriggerAssignSpecialist(int32 CityId, FName BuildingId, int32 Delta);
	void TriggerAdoptIdeology(FName IdeologyId);
	void TriggerChooseBelief(FName BeliefId);
	void TriggerPurchaseWithFaith(int32 CityId, EProductionKind Kind, FName DefId);
	void TriggerEstablishTradeRoute(int32 UnitId, int32 DestCityId, FName RouteKind);
	void TriggerActivateGreatPerson();
	void TriggerGiftCityStateGold(int32 CityStateId, int32 GoldAmount);
	void TriggerDemandCityStateTribute(int32 CityStateId, bool bDemandWorker);
	void TriggerPledgeProtectCityState(int32 CityStateId);
	void TriggerEndTurnOrNextPrompt();
	void TriggerEndTurn();
	void TriggerFoundCity();
	void TriggerFortify();
	void TriggerSkipUnit();
	void TriggerBuildImprovement();
	void TriggerToggleHexGrid();
	void TriggerToggleResourceIcons();
	void TriggerToggleYieldIcons();
	void TriggerToggleTradeRoutes();
	void TriggerToggleHideRecommendations();
	void TriggerToggleMapOptionsPopout();
	void TriggerToggleTechCollapsed();
	void TriggerCycleUnit(int32 Direction);
	void TriggerSelectResearch(FName TechId);

	bool GetShowResourceIcons() const { return bShowResourceIcons; }
	bool GetShowYieldIcons() const { return bShowYieldIcons; }
	bool GetShowTradeRoutes() const { return bShowTradeRoutes; }
	bool GetHideRecommendations() const { return bHideRecommendations; }
	bool GetShowHexGrid() const;
	bool GetMapOptionsOpen() const { return bMapOptionsOpen; }
	bool GetTechPanelCollapsed() const { return bTechPanelCollapsed; }
	int32 GetHUDStateNonce() const { return HUDStateNonce; }
	int32 GetStrategicResourceCount(FName ResourceId) const;
	void TriggerSetCityProduction(int32 CityId, EProductionKind Kind, FName DefId);
	void TriggerPurchaseWithGold(int32 CityId, EProductionKind Kind, FName DefId);
	void TriggerAdoptPolicy(FName PolicyId);
	void TriggerDeclareWar(int32 TargetPlayerId);
	void TriggerOfferPeace(int32 TargetPlayerId);
	void FocusCameraOnHex(const FHexCoord& Coord);
	void HostMultiplayerListenGame();
	void JoinMultiplayerServer();
	void StartNewSingleplayerGame();

	// In-game Lobby / Match Setup Controls
	void CycleLobbyCiv();
	void CycleLobbyMapSize();
	void CycleLobbyTurnMode();
	void ToggleLobbyNoDestructiveRecapture();
	void ToggleLobbyRandomActivation();
	void CycleJoinHostPreset();

	FName GetLobbyCivId() const;
	FString GetLobbyMapSizeLabel() const;
	FString GetLobbyTurnModeLabel() const;
	bool GetLobbyNoDestructiveRecapture() const { return bLobbyNoDestructiveRecapture; }
	bool GetLobbyRandomActivation() const { return bLobbyRandomActivation; }
	const FString& GetJoinHostIP() const { return JoinHostIP; }

	// Live client-side combat preview (supports Lekmod v35.4 CTRL reverse preview) & hovered tile yields
	bool ComputeHoveredCombatPreview(FCombatPreview& OutPreview, FString& OutAttackerName, FString& OutDefenderName, bool& OutIsReversed) const;
	FYieldBundle EvaluateLocalTileYield(const FPlayerViewTile& Tile) const;

protected:
	UPROPERTY()
	TObjectPtr<ASocietyHexMapActor> HexMapActor = nullptr;

	ESocietyActiveScreen ActiveScreen = ESocietyActiveScreen::WorldMap;
	bool bHasFocusedInitialStart = false;
	bool bHasSelectedHex = false;
	FHexCoord SelectedHex;
	bool bHasHoveredHex = false;
	FHexCoord HoveredHex;

	int32 SelectedUnitId = INDEX_NONE;
	int32 SelectedCityId = INDEX_NONE;
	int32 BombardingCityId = INDEX_NONE;
	bool bLeftMouseHeld = false;
	bool bIsDraggingMap = false;
	FVector2D LeftDownScreenPos = FVector2D::ZeroVector;
	FVector2D LastDragScreenPos = FVector2D::ZeroVector;
	bool bRightMouseHeld = false;
	TArray<FHexCoord> MovePreviewPath;
	int32 MovePreviewTurns = 0;
	bool bMovePreviewIsAttack = false;
	TArray<FHexCoord> CachedReachableHexes;
	FString LastStatusBanner;

	// Lobby / Game Setup Config
	int32 LobbyCivIndex = 0;
	int32 LobbyMapSizeIndex = 1; // 0=Duel, 1=Small (44x28), 2=Standard (56x36), 3=Large (68x44)
	int32 LobbyTurnModeIndex = 0; // 0=Simultaneous, 1=Hybrid, 2=Sequential
	bool bLobbyNoDestructiveRecapture = true;
	bool bLobbyRandomActivation = true;
	int32 JoinHostPresetIndex = 0;
	FString JoinHostIP = TEXT("127.0.0.1");

	// Civ V Map Options Popout & Collapsible UI State
	bool bShowResourceIcons = true;
	bool bShowYieldIcons = true;
	bool bShowTradeRoutes = false;
	bool bHideRecommendations = false;
	bool bMapOptionsOpen = false;
	bool bTechPanelCollapsed = false;
	bool bCityProductionMenuOpen = false;
	bool bCityBuyTileMode = false;
	bool bCityPurchaseMode = false;
	bool bPolicyIdeologyTab = false;
	FName SelectedPolicyBranch = TEXT("BRANCH_TRADITION");
	int32 HUDStateNonce = 0;

	FString BuildMatchOptionsUrl(bool bListen) const;

	void HandleViewUpdated(const FSocietyPlayerView& View);
	void HandleCommandAck(const FNetCommandAck& Ack);
	bool PickHexUnderCursor(FHexCoord& OutHex) const;
	void RefreshSelectionOverlay();

	void OnLeftMousePressed();
	void OnLeftMouseReleased();
	void HandleWorldLeftClick();
	void OnRightMousePressed();
	void OnRightMouseReleased();
	void UpdateMovePreviewPath();
	void OnZoomIn();
	void OnZoomOut();
	void OnEscapePressed();
	void OnResetTimerPressed();
};
