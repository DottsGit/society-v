#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Simulation/SocietyWorldState.h"
#include "SocietyHexMapActor.generated.h"

class UProceduralMeshComponent;
class UHierarchicalInstancedStaticMeshComponent;
class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;
class USocietyRuleset;

/**
 * Modernized Civilization V 3D World Renderer.
 * - Continuous high-density sculpted 2K Poly Haven Photogrammetry PBR terrain (smooth biome & cliff slope blending)
 * - Continuous animated Ocean & Coastal Shallows water plane with white shoreline foam
 * - Continuous painterly drifting Civ V Cumulus Cloud Fog canopy (zero 3D cloud balls)
 * - Scattered real CC0 Photogrammetry trees (fir, pine, broadleaf island trees with real alpha-masked leaf/needle cards)
 * - Composed Photogrammetry Nanite rocky mountain crags & alpine cliffs
 * - Classical Cities textured with real 2K Byzantine stone, terracotta roof tiles, and cobblestone PBR maps
 * - Team-colored multi-figure historical Unit Squads & outer-perimeter dual-color Civ V Cultural Borders
 */
UCLASS()
class SOCIETYV_API ASocietyHexMapActor : public AActor
{
	GENERATED_BODY()

public:
	ASocietyHexMapActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SocietyV|Hex")
	float HexRadius = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SocietyV|Hex")
	bool bShowHexGrid = true;

	void RebuildFromPlayerView(
		const FSocietyPlayerView& View,
		const USocietyRuleset* Ruleset,
		const FHexCoord& SelectedHex,
		bool bHasSelection,
		const TArray<FHexCoord>& ReachableHexes);

	float SampleTerrainHeight(float WorldX, float WorldY) const;
	float GetHexCenterSurfaceZ(const FHexCoord& Coord) const;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> TerrainMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> WaterMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> CloudMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> OverlayMesh = nullptr;

	// Real Photogrammetry Nanite Mountain Crags & Cliffs
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> MountainsideHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> CliffCragHISM = nullptr;

	// Real Photogrammetry Trees (alpha-masked needle & leaf cards, scattered naturally per hex)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> FirTreeAHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> FirTreeBHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> PineTreeAHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> IslandTree1HISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> IslandTree2HISM = nullptr;

	// Cities & Improvements
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> CityClassicalHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> FarmFieldsHISM = nullptr;

	// Loaded Master PBR Materials
	UPROPERTY()
	TObjectPtr<UMaterialInterface> TerrainMaterial = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> WaterMaterial = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> CloudMaterial = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BorderMaterial = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> UnitTeamMaterial = nullptr;

	// Loaded Unit Static Meshes
	UPROPERTY()
	TObjectPtr<UStaticMesh> MeshWarriorSquad = nullptr;

	UPROPERTY()
	TObjectPtr<UStaticMesh> MeshArcherSquad = nullptr;

	UPROPERTY()
	TObjectPtr<UStaticMesh> MeshSettlerCaravan = nullptr;

	UPROPERTY()
	TObjectPtr<UStaticMesh> MeshWorkerSquad = nullptr;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> UnitMeshComponents;

	int32 GridCols = 0;
	int32 GridRows = 0;
	float GridOriginX = 0.0f;
	float GridOriginY = 0.0f;
	float GridStep = 30.0f;
	TArray<float> CachedHeights;

	void LoadAssetsAndMaterials();
	void EnsureDefaultLighting();
	void BuildContinuousTerrainWaterAndClouds(const FSocietyPlayerView& View);
	void BuildInstancedPhotogrammetryProps(const FSocietyPlayerView& View);
	void BuildUnits(const FSocietyPlayerView& View, const USocietyRuleset* Ruleset);
	void BuildBordersAndOverlays(
		const FSocietyPlayerView& View,
		const USocietyRuleset* Ruleset,
		const FHexCoord& SelectedHex,
		bool bHasSelection,
		const TArray<FHexCoord>& ReachableHexes);
};
