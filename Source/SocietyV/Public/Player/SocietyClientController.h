#pragma once

#include "CoreMinimal.h"
#include "Net/SocietyNetController.h"
#include "SocietyClientController.generated.h"

class ASocietyHexMapActor;

/**
 * Client PlayerController wiring hex raycast picking, Fog-safe path preview,
 * Civ V keyboard shortcuts, clickable HUD/minimap actions, and in-game Host/Join menu.
 */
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
	const FString& GetLastStatusBanner() const { return LastStatusBanner; }
	ASocietyHexMapActor* GetHexMapActor() const { return HexMapActor; }
	bool IsMenuOpen() const { return bMenuOpen; }

	// Public UI actions invoked by clickable Civ V HUD buttons & minimap
	void TriggerEndTurn();
	void TriggerFoundCity();
	void TriggerFortify();
	void TriggerSkipUnit();
	void TriggerBuildImprovement();
	void TriggerToggleHexGrid();
	void TriggerToggleMenu();
	void FocusCameraOnHex(const FHexCoord& Coord);
	void HostMultiplayerListenGame();
	void JoinMultiplayerLocalhost();
	void StartNewSingleplayerGame();

protected:
	UPROPERTY()
	TObjectPtr<ASocietyHexMapActor> HexMapActor = nullptr;

	bool bHasFocusedInitialStart = false;
	bool bHasSelectedHex = false;
	FHexCoord SelectedHex;
	bool bHasHoveredHex = false;
	FHexCoord HoveredHex;
	bool bMenuOpen = false;

	int32 SelectedUnitId = INDEX_NONE;
	int32 SelectedCityId = INDEX_NONE;
	TArray<FHexCoord> CachedReachableHexes;
	FString LastStatusBanner;

	void HandleViewUpdated(const FSocietyPlayerView& View);
	void HandleCommandAck(const FNetCommandAck& Ack);
	bool PickHexUnderCursor(FHexCoord& OutHex) const;
	void RefreshSelectionOverlay();

	void OnLeftClick();
	void OnRightClick();
	void OnZoomIn();
	void OnZoomOut();
	void OnResetTimerPressed();
	void OnSetResearchMiningPressed();
};
