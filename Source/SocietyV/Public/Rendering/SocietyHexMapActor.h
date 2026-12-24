#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Simulation/SocietyWorldState.h"
#include "SocietyHexMapActor.generated.h"

class UProceduralMeshComponent;
class UMaterialInterface;
class USocietyRuleset;

/**
 * Client-side 3D Hex World Renderer.
 * Renders the local player's Fog-filtered FSocietyPlayerView with beveled terrain hexes,
 * terraced hills, alpine mountains, forests, ancient city keeps, unit tokens, and
 * Civ V-faithful 3-state Fog of War (Visible / Explored parchment / Unexplored cloud layer).
 */
UCLASS()
class SOCIETYV_API ASocietyHexMapActor : public AActor
{
	GENERATED_BODY()

public:
	ASocietyHexMapActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SocietyV|Hex")
	float HexRadius = 100.0f;

	/** Rebuild visual geometry from the latest server-replicated FSocietyPlayerView. */
	void RebuildFromPlayerView(
		const FSocietyPlayerView& View,
		const USocietyRuleset* Ruleset,
		const FHexCoord& SelectedHex,
		bool bHasSelection,
		const TArray<FHexCoord>& ReachableHexes);

	/** Compute top surface Z height for a tile (used for unit/city/camera placement). */
	static float GetTileSurfaceZ(const FPlayerViewTile& Tile);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> TerrainMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> OverlayMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> EntitiesMesh = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> VertexColorMaterial = nullptr;

	void EnsureDefaultLighting();
	FLinearColor GetTileColor(const FPlayerViewTile& Tile) const;
};
