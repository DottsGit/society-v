#pragma once

#include "CoreMinimal.h"
#include "Net/SocietyNetController.h"
#include "SocietyClientController.generated.h"

class ASocietyHexMapActor;

/**
 * Client PlayerController wiring hex mouse picking, Fog-safe path preview,
 * Civ V keyboard shortcuts, and live map re-rendering when server deltas arrive.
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

protected:
	UPROPERTY()
	TObjectPtr<ASocietyHexMapActor> HexMapActor = nullptr;

	bool bHasFocusedInitialStart = false;
	bool bHasSelectedHex = false;
	FHexCoord SelectedHex;
	bool bHasHoveredHex = false;
	FHexCoord HoveredHex;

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
	void OnFoundCityPressed();
	void OnFortifyPressed();
	void OnSkipUnitPressed();
	void OnEndTurnPressed();
	void OnResetTimerPressed();
	void OnBuildImprovementPressed();
	void OnSetResearchMiningPressed();
};
