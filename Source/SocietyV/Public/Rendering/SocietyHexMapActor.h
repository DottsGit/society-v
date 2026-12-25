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

UCLASS()
class SOCIETYV_API ASocietyHexMapActor : public AActor
{
	GENERATED_BODY()

public:
	ASocietyHexMapActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SocietyV|Hex")
	float HexRadius = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SocietyV|Hex")
	bool bShowHexGrid = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SocietyV|Hex")
	bool bShowTradeRoutes = false;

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
	TObjectPtr<UProceduralMeshComponent> RiverMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> CloudMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> OverlayMesh = nullptr;

	// Mountains & Photogrammetry Rocks/Boulders for crisp geological grit
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> MountainsideHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> CliffCragHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> BoulderHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> CoastRockHISM = nullptr;

	// Real Photogrammetry Trees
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

	// Modular Multi-Era Cities, River Bridges & On-Map World Wonders (with Construction Blueprints!)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> CityClassicalHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> CityAncientHutHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> CityAncientKeepHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> CityClassicalVillaHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> CityClassicalForumHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> CityMedievalHouseHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> CityMedievalKeepHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> CityIndustrialFactoryHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> CityModernTowerHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> CityBridgeHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> WonderConstructionHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> WonderPyramidHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> WonderStonehengeHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> WonderLibraryHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> WonderColossusHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> WonderMountainCitadelHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> WonderDomeHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> WonderTowerHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> FarmFieldsHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> RuinsHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> BarbCampHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> ResourceOreHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> ResHorsesHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> ResSaltHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> ResWheatHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> ResGoldVeinHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> ResSilverVeinHISM = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Instanced")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> ResGemOutcropHISM = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> TerrainMaterial = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> WaterMaterial = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> RiverMaterial = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> CloudMaterial = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BorderMaterial = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> UnitTeamMaterial = nullptr;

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
	int64 LastRebuiltRevision = -1;
	int32 LastRebuiltTileCount = -1;
	float GridOriginX = 0.0f;
	float GridOriginY = 0.0f;
	float GridStep = 28.0f;
	TArray<float> CachedHeights;

	void LoadAssetsAndMaterials();
	void EnsureDefaultLighting();
	void BuildContinuousTerrainWaterAndClouds(const FSocietyPlayerView& View);
	void BuildRivers(const FSocietyPlayerView& View);
	void BuildInstancedPhotogrammetryProps(const FSocietyPlayerView& View);
	void BuildUnits(const FSocietyPlayerView& View, const USocietyRuleset* Ruleset);
	void BuildBordersAndOverlays(
		const FSocietyPlayerView& View,
		const USocietyRuleset* Ruleset,
		const FHexCoord& SelectedHex,
		bool bHasSelection,
		const TArray<FHexCoord>& ReachableHexes);
};
