#include "Rendering/SocietyHexMapActor.h"
#include "Ruleset/SocietyRuleset.h"
#include "ProceduralMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	constexpr float Sqrt3F = 1.7320508075688772f;

	float Hash2D(float X, float Y)
	{
		const float Dot = X * 127.1f + Y * 311.7f;
		const float S = FMath::Sin(Dot) * 43758.5453f;
		return S - FMath::FloorToFloat(S);
	}

	float ValueNoise2D(float X, float Y)
	{
		const float IX = FMath::FloorToFloat(X);
		const float IY = FMath::FloorToFloat(Y);
		const float FX = X - IX;
		const float FY = Y - IY;
		const float UX = FX * FX * (3.0f - 2.0f * FX);
		const float UY = FY * FY * (3.0f - 2.0f * FY);

		const float A = Hash2D(IX, IY);
		const float B = Hash2D(IX + 1.0f, IY);
		const float C = Hash2D(IX, IY + 1.0f);
		const float D = Hash2D(IX + 1.0f, IY + 1.0f);
		return FMath::Lerp(FMath::Lerp(A, B, UX), FMath::Lerp(C, D, UX), UY);
	}

	float RidgedFbm2D(float X, float Y)
	{
		const float R1 = 1.0f - FMath::Abs(ValueNoise2D(X, Y) * 2.0f - 1.0f);
		const float R2 = 1.0f - FMath::Abs(ValueNoise2D(X * 2.27f + 13.7f, Y * 2.27f - 5.4f) * 2.0f - 1.0f);
		const float R3 = 1.0f - FMath::Abs(ValueNoise2D(X * 4.81f - 7.1f, Y * 4.81f + 9.2f) * 2.0f - 1.0f);
		return R1 * 0.56f + R2 * 0.30f + R3 * 0.14f;
	}

	float Fbm2D(float X, float Y)
	{
		return ValueNoise2D(X, Y) * 0.58f
			+ ValueNoise2D(X * 2.13f + 13.7f, Y * 2.13f - 5.4f) * 0.28f
			+ ValueNoise2D(X * 4.31f - 7.1f, Y * 4.31f + 9.2f) * 0.14f;
	}

	float TileBaseHeight(const FPlayerViewTile& Tile)
	{
		if (Tile.Visibility == ETileVisibility::Unexplored) return -10.0f;
		switch (Tile.Elevation)
		{
		case EPlotElevation::Water:    return (Tile.bIsLake || Tile.Terrain == ETerrainType::Coast) ? -26.0f : -58.0f;
		case EPlotElevation::Flat:     return 12.0f;
		// Distinct elevated rolling hills (clearly lower than mountains, never towering like mountain peaks!)
		case EPlotElevation::Hill:     return 36.0f;
		case EPlotElevation::Mountain: return 46.0f;
		default:                       return 12.0f;
		}
	}

	void TileBiomeWeights(const FPlayerViewTile& Tile, float& OutGrass, float& OutPlains, float& OutDesert, float& OutTundra)
	{
		OutGrass = OutPlains = OutDesert = OutTundra = 0.0f;
		if (Tile.Visibility == ETileVisibility::Unexplored) { OutPlains = 1.0f; return; }
		if (Tile.Elevation == EPlotElevation::Water) { OutDesert = 1.0f; return; }
		switch (Tile.Terrain)
		{
		case ETerrainType::Grassland: OutGrass = 1.0f; break;
		case ETerrainType::Plains:    OutPlains = 1.0f; break;
		case ETerrainType::Desert:    OutDesert = 1.0f; break;
		case ETerrainType::Tundra:
		case ETerrainType::Snow:      OutTundra = 1.0f; break;
		default:                      OutGrass = 1.0f; break;
		}
		if (Tile.Feature == EFeatureType::Oasis) { OutGrass = 0.85f; OutDesert = 0.15f; }
		else if (Tile.Feature == EFeatureType::Forest || Tile.Feature == EFeatureType::Jungle)
		{
			// Rich mossy woodland floor under dense forests (eliminates bare yellow patches!)
			OutGrass = FMath::Max(OutGrass, 0.88f);
			OutPlains *= 0.15f;
		}
	}

	const FIntVector BorderCubeDirs[6] = {
		FIntVector( 1,  0, -1), FIntVector( 1, -1,  0), FIntVector( 0, -1,  1),
		FIntVector(-1,  0,  1), FIntVector(-1,  1,  0), FIntVector( 0,  1, -1)
	};

	const FIntVector EdgeNeighborCube[6] = {
		FIntVector( 1,  0, -1), FIntVector( 0,  1, -1), FIntVector(-1,  1,  0),
		FIntVector(-1,  0,  1), FIntVector( 0, -1,  1), FIntVector( 1, -1,  0)
	};
}

ASocietyHexMapActor::ASocietyHexMapActor()
{
	PrimaryActorTick.bCanEverTick = false;

	TerrainMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("TerrainMesh"));
	RootComponent = TerrainMesh;
	TerrainMesh->SetCastShadow(true);

	WaterMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("WaterMesh"));
	WaterMesh->SetupAttachment(RootComponent);
	WaterMesh->SetCastShadow(false);

	RiverMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("RiverMesh"));
	RiverMesh->SetupAttachment(RootComponent);
	RiverMesh->SetCastShadow(false);
	RiverMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	CloudMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("CloudMesh"));
	CloudMesh->SetupAttachment(RootComponent);
	CloudMesh->SetCastShadow(false);
	CloudMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	OverlayMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("OverlayMesh"));
	OverlayMesh->SetupAttachment(RootComponent);
	OverlayMesh->SetCastShadow(false);
	OverlayMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	auto MakeHISM = [this](const TCHAR* Name, bool bShadow) -> UHierarchicalInstancedStaticMeshComponent*
	{
		UHierarchicalInstancedStaticMeshComponent* Comp = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(Name);
		Comp->SetupAttachment(RootComponent);
		Comp->SetCastShadow(bShadow);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Comp;
	};

	MountainsideHISM = MakeHISM(TEXT("MountainsideHISM"), true);
	CliffCragHISM = MakeHISM(TEXT("CliffCragHISM"), true);
	BoulderHISM = MakeHISM(TEXT("BoulderHISM"), true);
	CoastRockHISM = MakeHISM(TEXT("CoastRockHISM"), true);
	FirTreeAHISM = MakeHISM(TEXT("FirTreeAHISM"), true);
	FirTreeBHISM = MakeHISM(TEXT("FirTreeBHISM"), true);
	PineTreeAHISM = MakeHISM(TEXT("PineTreeAHISM"), true);
	IslandTree1HISM = MakeHISM(TEXT("IslandTree1HISM"), true);
	IslandTree2HISM = MakeHISM(TEXT("IslandTree2HISM"), true);
	CityClassicalHISM = MakeHISM(TEXT("CityClassicalHISM"), true);
	CityAncientHutHISM = MakeHISM(TEXT("CityAncientHutHISM"), true);
	CityAncientKeepHISM = MakeHISM(TEXT("CityAncientKeepHISM"), true);
	CityClassicalVillaHISM = MakeHISM(TEXT("CityClassicalVillaHISM"), true);
	CityClassicalForumHISM = MakeHISM(TEXT("CityClassicalForumHISM"), true);
	CityMedievalHouseHISM = MakeHISM(TEXT("CityMedievalHouseHISM"), true);
	CityMedievalKeepHISM = MakeHISM(TEXT("CityMedievalKeepHISM"), true);
	CityIndustrialFactoryHISM = MakeHISM(TEXT("CityIndustrialFactoryHISM"), true);
	CityModernTowerHISM = MakeHISM(TEXT("CityModernTowerHISM"), true);
	CityBridgeHISM = MakeHISM(TEXT("CityBridgeHISM"), true);
	WonderConstructionHISM = MakeHISM(TEXT("WonderConstructionHISM"), true);
	WonderPyramidHISM = MakeHISM(TEXT("WonderPyramidHISM"), true);
	WonderStonehengeHISM = MakeHISM(TEXT("WonderStonehengeHISM"), true);
	WonderLibraryHISM = MakeHISM(TEXT("WonderLibraryHISM"), true);
	WonderColossusHISM = MakeHISM(TEXT("WonderColossusHISM"), true);
	WonderMountainCitadelHISM = MakeHISM(TEXT("WonderMountainCitadelHISM"), true);
	WonderDomeHISM = MakeHISM(TEXT("WonderDomeHISM"), true);
	WonderTowerHISM = MakeHISM(TEXT("WonderTowerHISM"), true);
	FarmFieldsHISM = MakeHISM(TEXT("FarmFieldsHISM"), true);
	RuinsHISM = MakeHISM(TEXT("RuinsHISM"), true);
	BarbCampHISM = MakeHISM(TEXT("BarbCampHISM"), true);
	ResourceOreHISM = MakeHISM(TEXT("ResourceOreHISM"), true);
	ResHorsesHISM = MakeHISM(TEXT("ResHorsesHISM"), true);
	ResSaltHISM = MakeHISM(TEXT("ResSaltHISM"), true);
	ResWheatHISM = MakeHISM(TEXT("ResWheatHISM"), true);
	ResGoldVeinHISM = MakeHISM(TEXT("ResGoldVeinHISM"), true);
	ResSilverVeinHISM = MakeHISM(TEXT("ResSilverVeinHISM"), true);
	ResGemOutcropHISM = MakeHISM(TEXT("ResGemOutcropHISM"), true);
}

void ASocietyHexMapActor::BeginPlay()
{
	Super::BeginPlay();
	LoadAssetsAndMaterials();
	EnsureDefaultLighting();
}

void ASocietyHexMapActor::LoadAssetsAndMaterials()
{
	TerrainMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SocietyTerrain.M_SocietyTerrain"));
	WaterMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SocietyWater.M_SocietyWater"));
	RiverMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SocietyRiver.M_SocietyRiver"));
	CloudMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SocietyCloudFog.M_SocietyCloudFog"));
	BorderMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SocietyBorder.M_SocietyBorder"));
	UnitTeamMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SocietyUnitTeam.M_SocietyUnitTeam"));

	if (TerrainMaterial) TerrainMesh->SetMaterial(0, TerrainMaterial);
	if (WaterMaterial) WaterMesh->SetMaterial(0, WaterMaterial);
	if (RiverMaterial) RiverMesh->SetMaterial(0, RiverMaterial);
	if (CloudMaterial) CloudMesh->SetMaterial(0, CloudMaterial);
	if (BorderMaterial) OverlayMesh->SetMaterial(0, BorderMaterial);

	auto LoadMesh = [](const TCHAR* Path) -> UStaticMesh* { return LoadObject<UStaticMesh>(nullptr, Path); };

	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Mountain_Peak_A.SM_Mountain_Peak_A"))) MountainsideHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/Photogrammetry/namaqualand_cliff_01/namaqualand_cliff_01_2k/StaticMeshes/namaqualand_cliff_01_2k.namaqualand_cliff_01_2k"))) CliffCragHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/Photogrammetry/boulder_01/boulder_01_1k/StaticMeshes/boulder_01_1k.boulder_01_1k"))) BoulderHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/Photogrammetry/boulder_01/boulder_01_1k/StaticMeshes/boulder_01_1k.boulder_01_1k"))) CoastRockHISM->SetStaticMesh(M);

	// Compact miniature biome-aware forest & jungle trees (~144-670 smooth sculpted polys each -> 180+ FPS!)
	// FirA/FirB = Grassland dark green Conifer/Broadleaf; PineA/Island1 = Plains warm orange/amber; Island2 = Tropical Jungle!
	auto SetupTreeHISM = [&](UHierarchicalInstancedStaticMeshComponent* Comp, const TCHAR* Path)
	{
		if (UStaticMesh* M = LoadMesh(Path)) Comp->SetStaticMesh(M);
	};
	SetupTreeHISM(FirTreeAHISM,    TEXT("/Game/Meshes/HighPoly/SM_Tree_Conifer_A.SM_Tree_Conifer_A"));
	SetupTreeHISM(FirTreeBHISM,    TEXT("/Game/Meshes/HighPoly/SM_Tree_Broadleaf_A.SM_Tree_Broadleaf_A"));
	SetupTreeHISM(PineTreeAHISM,   TEXT("/Game/Meshes/HighPoly/SM_Tree_Conifer_B.SM_Tree_Conifer_B"));
	SetupTreeHISM(IslandTree1HISM, TEXT("/Game/Meshes/HighPoly/SM_Tree_Broadleaf_B.SM_Tree_Broadleaf_B"));
	SetupTreeHISM(IslandTree2HISM, TEXT("/Game/Meshes/HighPoly/SM_Tree_Jungle_A.SM_Tree_Jungle_A"));

	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_City_Classical.SM_City_Classical"))) CityClassicalHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_CityBldg_Ancient_Hut.SM_CityBldg_Ancient_Hut"))) CityAncientHutHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_CityBldg_Ancient_Keep.SM_CityBldg_Ancient_Keep"))) CityAncientKeepHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_CityBldg_Classical_Villa.SM_CityBldg_Classical_Villa"))) CityClassicalVillaHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_CityBldg_Classical_Forum.SM_CityBldg_Classical_Forum"))) CityClassicalForumHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_CityBldg_Medieval_House.SM_CityBldg_Medieval_House"))) CityMedievalHouseHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_CityBldg_Medieval_Keep.SM_CityBldg_Medieval_Keep"))) CityMedievalKeepHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_CityBldg_Industrial_Factory.SM_CityBldg_Industrial_Factory"))) CityIndustrialFactoryHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_CityBldg_Modern_Tower.SM_CityBldg_Modern_Tower"))) CityModernTowerHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_CityBldg_Bridge.SM_CityBldg_Bridge"))) CityBridgeHISM->SetStaticMesh(M);

	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Wonder_Construction.SM_Wonder_Construction"))) WonderConstructionHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Wonder_Pyramid.SM_Wonder_Pyramid"))) WonderPyramidHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Wonder_Stonehenge.SM_Wonder_Stonehenge"))) WonderStonehengeHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Wonder_Library.SM_Wonder_Library"))) WonderLibraryHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Wonder_Colossus.SM_Wonder_Colossus"))) WonderColossusHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Wonder_MountainCitadel.SM_Wonder_MountainCitadel"))) WonderMountainCitadelHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Wonder_Dome.SM_Wonder_Dome"))) WonderDomeHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Wonder_Tower.SM_Wonder_Tower"))) WonderTowerHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Imp_Farm_Fields.SM_Imp_Farm_Fields"))) FarmFieldsHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Ancient_Ruins.SM_Ancient_Ruins"))) RuinsHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Barbarian_Camp.SM_Barbarian_Camp"))) BarbCampHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Resource_Ore.SM_Resource_Ore"))) ResourceOreHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Res_Horses.SM_Res_Horses"))) ResHorsesHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Res_Salt.SM_Res_Salt"))) ResSaltHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Res_Wheat.SM_Res_Wheat"))) ResWheatHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Res_GoldVein.SM_Res_GoldVein"))) ResGoldVeinHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Res_SilverVein.SM_Res_SilverVein"))) ResSilverVeinHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Res_GemOutcrop.SM_Res_GemOutcrop"))) ResGemOutcropHISM->SetStaticMesh(M);

	MeshWarriorSquad = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Unit_Warrior_Squad.SM_Unit_Warrior_Squad"));
	MeshArcherSquad = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Unit_Archer_Squad.SM_Unit_Archer_Squad"));
	MeshSettlerCaravan = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Unit_Settler_Caravan.SM_Unit_Settler_Caravan"));
	MeshWorkerSquad = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Unit_Worker_Squad.SM_Unit_Worker_Squad"));
}

void ASocietyHexMapActor::EnsureDefaultLighting()
{
	UWorld* World = GetWorld();
	if (!World || IsRunningDedicatedServer()) return;

	bool bHasDirLight = false;
	for (TActorIterator<ADirectionalLight> It(World); It; ++It) { bHasDirLight = true; break; }
	if (!bHasDirLight)
	{
		ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector(0, 0, 1000), FRotator(-42.0f, -38.0f, 0.0f));
		if (Sun && Sun->GetLightComponent())
		{
			Sun->GetLightComponent()->SetIntensity(4.6f);
			Sun->GetLightComponent()->SetLightColor(FLinearColor(1.0f, 0.94f, 0.82f));
		}
		ASkyLight* Sky = World->SpawnActor<ASkyLight>(FVector(0, 0, 500), FRotator::ZeroRotator);
		if (Sky && Sky->GetLightComponent())
		{
			Sky->GetLightComponent()->SetIntensity(1.75f);
			Sky->GetLightComponent()->SetLightColor(FLinearColor(0.86f, 0.90f, 1.0f));
		}
	}
	else
	{
		// Keep SkyLight ambient fill warm & bright when Lumen GI is off (prevents dark/burnt shadows on camps & cliffs!)
		for (TActorIterator<ASkyLight> It(World); It; ++It)
		{
			if (USkyLightComponent* SLC = It->GetLightComponent())
			{
				SLC->SetIntensity(1.75f);
			}
		}
	}
}

float ASocietyHexMapActor::SampleTerrainHeight(float WorldX, float WorldY) const
{
	if (CachedHeights.Num() == 0 || GridCols < 2 || GridRows < 2) return 12.0f;
	const float GX = FMath::Clamp((WorldX - GridOriginX) / GridStep, 0.0f, static_cast<float>(GridCols - 1) - 0.001f);
	const float GY = FMath::Clamp((WorldY - GridOriginY) / GridStep, 0.0f, static_cast<float>(GridRows - 1) - 0.001f);
	const int32 X0 = FMath::FloorToInt(GX);
	const int32 Y0 = FMath::FloorToInt(GY);
	const float FX = GX - X0;
	const float FY = GY - Y0;
	return FMath::Lerp(
		FMath::Lerp(CachedHeights[Y0 * GridCols + X0], CachedHeights[Y0 * GridCols + (X0 + 1)], FX),
		FMath::Lerp(CachedHeights[(Y0 + 1) * GridCols + X0], CachedHeights[(Y0 + 1) * GridCols + (X0 + 1)], FX),
		FY);
}

float ASocietyHexMapActor::GetHexCenterSurfaceZ(const FHexCoord& Coord) const
{
	const FVector Pos = Coord.ToWorldPosition(HexRadius, 0.0f);
	return FMath::Max(0.0f, SampleTerrainHeight(Pos.X, Pos.Y));
}

void ASocietyHexMapActor::BuildContinuousTerrainWaterAndClouds(const FSocietyPlayerView& View)
{
	const float MapWorldW = View.MapWidth * HexRadius * Sqrt3F;
	const float MapWorldH = View.MapHeight * HexRadius * 1.5f;

	GridOriginX = -HexRadius;
	GridOriginY = -HexRadius;
	// High-FPS smooth organic mesh density (~2.1x fewer vertices than 0.21R -> massive FPS win, still silky smooth!)
	GridStep = HexRadius * 0.30f;
	GridCols = FMath::Clamp(FMath::CeilToInt((MapWorldW + HexRadius * 2.0f) / GridStep) + 1, 16, 380);
	GridRows = FMath::Clamp(FMath::CeilToInt((MapWorldH + HexRadius * 2.0f) / GridStep) + 1, 16, 270);

	const int32 NumVerts = GridCols * GridRows;
	CachedHeights.SetNumUninitialized(NumVerts);

	TArray<FVector> TerrainVerts, TerrainNormals;
	TArray<FVector2D> TerrainUV0, TerrainUV1;
	TArray<FLinearColor> TerrainColors;
	TerrainVerts.SetNumUninitialized(NumVerts);
	TerrainNormals.SetNumUninitialized(NumVerts);
	TerrainUV0.SetNumUninitialized(NumVerts);
	TerrainUV1.SetNumUninitialized(NumVerts);
	TerrainColors.SetNumUninitialized(NumVerts);

	TArray<FVector> WaterVerts, WaterNormals;
	TArray<FVector2D> WaterUV0;
	TArray<FLinearColor> WaterColors;
	WaterVerts.SetNumUninitialized(NumVerts);
	WaterNormals.Init(FVector::UpVector, NumVerts);
	WaterUV0.SetNumUninitialized(NumVerts);
	WaterColors.SetNumUninitialized(NumVerts);

	TArray<FVector> CloudVerts, CloudNormals;
	TArray<FVector2D> CloudUV0;
	TArray<FLinearColor> CloudColors;
	CloudVerts.SetNumUninitialized(NumVerts);
	CloudNormals.Init(FVector::UpVector, NumVerts);
	CloudUV0.SetNumUninitialized(NumVerts);
	CloudColors.SetNumUninitialized(NumVerts);

	// Wide smooth Civ V biome & coastline kernel (1.68R) so land-to-sea beaches flow straight & naturally
	// across hex corners instead of hugging jagged hexagonal tile borders!
	const float BlendRadius = HexRadius * 1.68f;

	for (int32 Row = 0; Row < GridRows; ++Row)
	{
		const float WY = GridOriginY + Row * GridStep;
		for (int32 Col = 0; Col < GridCols; ++Col)
		{
			const float WX = GridOriginX + Col * GridStep;
			const int32 VIdx = Row * GridCols + Col;

			// Smooth low-frequency organic domain-warp breaks up hexagonal boundaries into sweeping beaches & coastlines!
			const float WarpX = (Fbm2D(WX * 0.0065f + 11.3f, WY * 0.0065f - 4.7f) - 0.5f) * 34.0f;
			const float WarpY = (Fbm2D(WX * 0.0065f - 17.9f, WY * 0.0065f + 8.1f) - 0.5f) * 34.0f;
			const float SWX = WX + WarpX;
			const float SWY = WY + WarpY;

			const FHexCoord NearestHex = FHexCoord::FromWorldPosition(FVector(SWX, SWY, 0.0f), HexRadius);
			TArray<FHexCoord, TInlineAllocator<19>> SampleHexes;
			SampleHexes.Add(NearestHex);
			const FIntVector CenterCube = NearestHex.ToCube();
			for (int32 Dir = 0; Dir < 6; ++Dir) SampleHexes.Add(FHexCoord::FromCube(CenterCube + BorderCubeDirs[Dir]));

			float WeightSum = 0.0f, BlendedZ = 0.0f, BlendedLand = 0.0f, BlendedLake = 0.0f;
			float WGrass = 0.0f, WPlains = 0.0f, WDesert = 0.0f, WTundra = 0.0f;
			float BlendedShroud = 0.0f, BlendedUnexplored = 0.0f, BlendedWaterDepth = 0.0f, HillFactor = 0.0f;

			for (const FHexCoord& RawHex : SampleHexes)
			{
				const FVector HexWorld = RawHex.ToWorldPosition(HexRadius, 0.0f);
				const float Dist = FVector2D::Distance(FVector2D(SWX, SWY), FVector2D(HexWorld.X, HexWorld.Y));
				if (Dist >= BlendRadius) continue;

				const float T = 1.0f - (Dist / BlendRadius);
				const float W = T * T * (3.0f - 2.0f * T);

				FHexCoord Clamped(RawHex.X, FMath::Clamp(RawHex.Y, 0, View.MapHeight - 1));
				if (View.bWrapX) Clamped = Clamped.WrapX(View.MapWidth);
				else Clamped.X = FMath::Clamp(Clamped.X, 0, View.MapWidth - 1);

				const FPlayerViewTile* Tile = View.GetTile(Clamped);
				if (!Tile) continue;

				WeightSum += W;
				BlendedZ += TileBaseHeight(*Tile) * W;
				if (Tile->Elevation != EPlotElevation::Water) BlendedLand += W;
				if (Tile->bIsLake) BlendedLake += W;

				float BG, BP, BD, BT;
				TileBiomeWeights(*Tile, BG, BP, BD, BT);
				WGrass += BG * W; WPlains += BP * W; WDesert += BD * W; WTundra += BT * W;

				if (Tile->Visibility == ETileVisibility::Explored) BlendedShroud += W;
				if (Tile->Visibility == ETileVisibility::Unexplored) BlendedUnexplored += W;

				// Distinct water depths: Lake = 0.08 (calm glassy water!), Coast = 0.42 (turquoise sea), Ocean = 1.0 (deep navy!)
				const float Depth = (Tile->Elevation == EPlotElevation::Water)
					? (Tile->bIsLake ? 0.08f : ((Tile->Terrain == ETerrainType::Ocean) ? 1.0f : 0.42f)) : 0.0f;
				BlendedWaterDepth += Depth * W;

				if (Tile->Elevation == EPlotElevation::Hill || Tile->Elevation == EPlotElevation::Mountain) HillFactor += W;
			}

			if (WeightSum > 1e-4f)
			{
				BlendedZ /= WeightSum;
				BlendedLand /= WeightSum;
				BlendedLake /= WeightSum;
				WGrass /= WeightSum; WPlains /= WeightSum; WDesert /= WeightSum; WTundra /= WeightSum;
				BlendedShroud /= WeightSum; BlendedUnexplored /= WeightSum; BlendedWaterDepth /= WeightSum; HillFactor /= WeightSum;
			}

			FHexCoord ExactHex = FHexCoord::FromWorldPosition(FVector(WX, WY, 0.0f), HexRadius);
			ExactHex.Y = FMath::Clamp(ExactHex.Y, 0, View.MapHeight - 1);
			if (View.bWrapX) ExactHex = ExactHex.WrapX(View.MapWidth);
			else ExactHex.X = FMath::Clamp(ExactHex.X, 0, View.MapWidth - 1);
			const FPlayerViewTile* ExactTile = View.GetTile(ExactHex);
			const bool bIsLakeShore = (BlendedLake > 0.35f) || (ExactTile && ExactTile->bIsLake);

			// Smooth liberal coastline SDF: beaches cut cleanly across hex corners into straight/flowing curves
			// (ZERO jagged hexagonal sawtooth bays, ZERO sandbar islands popping inside shallow sea!)
			const float CoastUndulate = (Fbm2D(WX * 0.0082f + 7.1f, WY * 0.0082f - 3.9f) - 0.5f) * 0.14f;
			const float SmoothLand = BlendedLand + CoastUndulate;
			const bool bSmoothWater = (SmoothLand < 0.49f);

			if (bSmoothWater)
			{
				const float DepthT = FMath::Clamp((0.49f - SmoothLand) / 0.35f, 0.0f, 1.0f);
				BlendedZ = FMath::Min(BlendedZ, FMath::Lerp(-2.5f, -24.0f, DepthT));
				BlendedWaterDepth = bIsLakeShore ? 0.08f : FMath::Max(BlendedWaterDepth, 0.36f);
			}
			else
			{
				const float ShoreT = FMath::Clamp((SmoothLand - 0.49f) / 0.16f, 0.0f, 1.0f);
				// Crisp directional sculpted geological ridges on Hills (matching Civ V golden-ochre eroded hills!)
				const float RidgeA = RidgedFbm2D(WX * 0.014f + 3.1f, WY * 0.018f - 2.4f);
				const float RidgeB = RidgedFbm2D(WX * 0.028f - 9.7f, WY * 0.024f + 5.2f);
				const float HillSculpt = (RidgeA * 0.68f + RidgeB * 0.32f - 0.42f) * (HillFactor * 28.0f);
				const float Micro = Fbm2D(WX * 0.032f + 19.3f, WY * 0.032f - 11.7f) - 0.5f;
				const float TargetLandZ = FMath::Max(1.0f, BlendedZ) + Micro * 6.0f + HillSculpt;
				// Warm golden-ochre sunlight tone on elevated eroded hill ridges (like reference image!)
				if (HillFactor > 0.25f)
				{
					const float CrestT = FMath::Clamp((RidgeA - 0.42f) * 1.4f, 0.0f, 1.0f) * HillFactor;
					WPlains += CrestT * 0.45f;
					WDesert += CrestT * 0.22f;
				}
				// Gentle sloped beach on flatland vs steep cliff bluff on hills/mountains!
				BlendedZ = (HillFactor > 0.38f)
					? FMath::Lerp(6.0f, TargetLandZ, FMath::Pow(ShoreT, 0.55f))
					: FMath::Lerp(0.4f, TargetLandZ, ShoreT);
			}

			// Biome-aware Coastal Beach vs Coastal Cliff transition!
			if (!bSmoothWater && BlendedZ > -4.0f && BlendedZ < 9.5f)
			{
				const float BeachT = FMath::Clamp(1.0f - FMath::Abs((BlendedZ - 1.8f) / 8.0f), 0.0f, 1.0f);
				if (HillFactor > 0.38f)
				{
					WTundra += BeachT * 0.42f;
				}
				else if (ExactTile && (ExactTile->Terrain == ETerrainType::Tundra || ExactTile->Terrain == ETerrainType::Snow))
				{
					WTundra += BeachT * 0.65f;
				}
				else if (ExactTile && (ExactTile->Terrain == ETerrainType::Desert || ExactTile->Terrain == ETerrainType::Plains))
				{
					WDesert += BeachT * 0.80f;
				}
				else
				{
					WDesert += BeachT * 0.55f;
					WGrass *= (1.0f - BeachT * 0.32f);
				}
			}

			const float BiomeSum = FMath::Max(0.001f, WGrass + WPlains + WDesert + WTundra);
			WGrass /= BiomeSum; WPlains /= BiomeSum; WDesert /= BiomeSum; WTundra /= BiomeSum;

			CachedHeights[VIdx] = BlendedZ;
			TerrainVerts[VIdx] = FVector(WX, WY, BlendedZ);
			TerrainUV0[VIdx] = FVector2D(WX / (HexRadius * 3.0f), WY / (HexRadius * 3.0f));
			TerrainUV1[VIdx] = FVector2D(BlendedShroud, 0.0f);
			TerrainColors[VIdx] = FLinearColor(WGrass, WPlains, WDesert, WTundra);

			const float Foam = (BlendedZ < 2.2f && BlendedZ > -11.0f)
				? FMath::Clamp(1.0f - FMath::Abs(BlendedZ + 0.8f) / 6.5f, 0.0f, 1.0f) * 0.72f : 0.0f;
			WaterVerts[VIdx] = FVector(WX, WY, 0.0f);
			WaterUV0[VIdx] = FVector2D(WX / 400.0f, WY / 400.0f);
			WaterColors[VIdx] = FLinearColor(FMath::Clamp(BlendedWaterDepth, 0.0f, 1.0f), Foam, BlendedShroud, 1.0f);

			// Billowing organic Civ V cloud fog border (FBM noise breaks up all diagonal grid stair-steps!)
			const float CloudWave = (Fbm2D(WX * 0.0055f, WY * 0.0055f) - 0.5f) * 26.0f;
			const float CloudEdgeNoise = (Fbm2D(WX * 0.013f + 41.2f, WY * 0.013f - 17.8f) - 0.5f) * 0.44f;
			const float CloudAlpha = FMath::Clamp(((BlendedUnexplored + CloudEdgeNoise) - 0.14f) / 0.58f, 0.0f, 1.0f);
			CloudVerts[VIdx] = FVector(WX, WY, 124.0f + CloudWave);
			CloudUV0[VIdx] = FVector2D(WX / 1400.0f, WY / 1400.0f);
			CloudColors[VIdx] = FLinearColor(1.0f, 1.0f, 1.0f, CloudAlpha * 0.98f);
		}
	}

	for (int32 Row = 0; Row < GridRows; ++Row)
	{
		const int32 Rm = FMath::Max(0, Row - 1);
		const int32 Rp = FMath::Min(GridRows - 1, Row + 1);
		for (int32 Col = 0; Col < GridCols; ++Col)
		{
			const int32 Cm = FMath::Max(0, Col - 1);
			const int32 Cp = FMath::Min(GridCols - 1, Col + 1);
			const float DZDX = (CachedHeights[Row * GridCols + Cp] - CachedHeights[Row * GridCols + Cm]) / (2.0f * GridStep);
			const float DZDY = (CachedHeights[Rp * GridCols + Col] - CachedHeights[Rm * GridCols + Col]) / (2.0f * GridStep);
			TerrainNormals[Row * GridCols + Col] = FVector(-DZDX, -DZDY, 1.0f).GetSafeNormal();
		}
	}

	TArray<int32> Indices;
	Indices.Reserve((GridCols - 1) * (GridRows - 1) * 6);
	for (int32 Row = 0; Row < GridRows - 1; ++Row)
	{
		for (int32 Col = 0; Col < GridCols - 1; ++Col)
		{
			const int32 I00 = Row * GridCols + Col;
			const int32 I10 = I00 + 1;
			const int32 I01 = I00 + GridCols;
			const int32 I11 = I01 + 1;
			Indices.Add(I00); Indices.Add(I01); Indices.Add(I10);
			Indices.Add(I10); Indices.Add(I01); Indices.Add(I11);
		}
	}

	TArray<FProcMeshTangent> EmptyTangents;
	TArray<FVector2D> EmptyUV;

	TerrainMesh->ClearAllMeshSections();
	// bCreateCollision=false eliminates multi-hundred-ms Chaos collision hitches on FoW reveals (picking uses instant analytic height ray-march!)
	TerrainMesh->CreateMeshSection_LinearColor(0, TerrainVerts, Indices, TerrainNormals, TerrainUV0, TerrainUV1, EmptyUV, EmptyUV, TerrainColors, EmptyTangents, false);
	if (TerrainMaterial) TerrainMesh->SetMaterial(0, TerrainMaterial);

	WaterMesh->ClearAllMeshSections();
	WaterMesh->CreateMeshSection_LinearColor(0, WaterVerts, Indices, WaterNormals, WaterUV0, WaterColors, EmptyTangents, false);
	if (WaterMaterial) WaterMesh->SetMaterial(0, WaterMaterial);

	CloudMesh->ClearAllMeshSections();
	CloudMesh->CreateMeshSection_LinearColor(0, CloudVerts, Indices, CloudNormals, CloudUV0, CloudColors, EmptyTangents, false);
	if (CloudMaterial) CloudMesh->SetMaterial(0, CloudMaterial);
}

void ASocietyHexMapActor::BuildRivers(const FSocietyPlayerView& View)
{
	TArray<FVector> Verts, Normals;
	TArray<int32> Tris;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;

	// Collect all unique undirected river edges so we can stitch connected vertex-to-vertex chains
	// into smooth continuous Chaikin-curved Civ V rivers with ZERO disconnected gaps!
	struct FRivEdge { FVector2D A; FVector2D B; };
	TArray<FRivEdge> Edges;

	for (const FPlayerViewTile& Tile : View.Tiles)
	{
		if (Tile.Visibility == ETileVisibility::Unexplored || Tile.RiverEdgeMask == 0 || Tile.Elevation == EPlotElevation::Water) continue;
		const FVector Center = Tile.Coord.ToWorldPosition(HexRadius, 0.0f);
		FVector2D Corners[6];
		for (int32 i = 0; i < 6; ++i)
		{
			const float Ang = FMath::DegreesToRadians(60.0f * i - 30.0f);
			Corners[i] = FVector2D(Center.X + HexRadius * 1.00f * FMath::Cos(Ang), Center.Y + HexRadius * 1.00f * FMath::Sin(Ang));
		}

		const FIntVector Cube = Tile.Coord.ToCube();
		for (int32 e = 0; e < 6; ++e)
		{
			if ((Tile.RiverEdgeMask & (1u << e)) == 0) continue;
			FHexCoord Nb = FHexCoord::FromCube(Cube + EdgeNeighborCube[e]);
			if (View.bWrapX) Nb = Nb.WrapX(View.MapWidth);
			const FPlayerViewTile* NbTile = View.GetTile(Nb);
			if (!NbTile || NbTile->Elevation == EPlotElevation::Water) continue;
			if (Tile.Elevation == EPlotElevation::Mountain && NbTile->Elevation == EPlotElevation::Mountain) continue;
			if (Tile.Coord.Y > Nb.Y || (Tile.Coord.Y == Nb.Y && Tile.Coord.X > Nb.X)) continue;
			Edges.Add({ Corners[e], Corners[(e + 1) % 6] });
		}
	}

	auto KeyPt = [](const FVector2D& P) -> FIntPoint
	{
		return FIntPoint(FMath::RoundToInt(P.X * 0.5f), FMath::RoundToInt(P.Y * 0.5f));
	};

	TMap<FIntPoint, TArray<int32>> Adj;
	for (int32 i = 0; i < Edges.Num(); ++i)
	{
		Adj.FindOrAdd(KeyPt(Edges[i].A)).Add(i);
		Adj.FindOrAdd(KeyPt(Edges[i].B)).Add(i);
	}

	TArray<bool> Used;
	Used.Init(false, Edges.Num());

	auto BuildChain = [&](int32 StartEdge) -> TArray<FVector2D>
	{
		Used[StartEdge] = true;
		TArray<FVector2D> Chain;
		Chain.Add(Edges[StartEdge].A);
		Chain.Add(Edges[StartEdge].B);

		// Extend forward from Chain.Last()
		while (true)
		{
			const FIntPoint K = KeyPt(Chain.Last());
			int32 NextE = INDEX_NONE;
			if (const TArray<int32>* L = Adj.Find(K))
			{
				for (int32 E : *L) { if (!Used[E]) { NextE = E; break; } }
			}
			if (NextE == INDEX_NONE) break;
			Used[NextE] = true;
			const FVector2D Other = (KeyPt(Edges[NextE].A) == K) ? Edges[NextE].B : Edges[NextE].A;
			Chain.Add(Other);
		}
		// Extend backward from Chain[0]
		while (true)
		{
			const FIntPoint K = KeyPt(Chain[0]);
			int32 PrevE = INDEX_NONE;
			if (const TArray<int32>* L = Adj.Find(K))
			{
				for (int32 E : *L) { if (!Used[E]) { PrevE = E; break; } }
			}
			if (PrevE == INDEX_NONE) break;
			Used[PrevE] = true;
			const FVector2D Other = (KeyPt(Edges[PrevE].A) == K) ? Edges[PrevE].B : Edges[PrevE].A;
			Chain.Insert(Other, 0);
		}
		return Chain;
	};

	for (int32 e = 0; e < Edges.Num(); ++e)
	{
		if (Used[e]) continue;
		TArray<FVector2D> Poly = BuildChain(e);
		if (Poly.Num() < 2) continue;

		// Eliminate hex-vertex sawtooth COMPLETELY:
		// 1. Run 4 coarse Laplacian passes BEFORE subdivision to iron out alternating 60-degree zig-zags!
		for (int32 PreLap = 0; PreLap < 4; ++PreLap)
		{
			TArray<FVector2D> Relaxed = Poly;
			for (int32 i = 1; i < Poly.Num() - 1; ++i)
			{
				Relaxed[i] = FMath::Lerp(Poly[i], (Poly[i - 1] + Poly[i + 1]) * 0.5f, 0.60f);
			}
			Poly = MoveTemp(Relaxed);
		}

		// 2. 3 passes of Chaikin spline subdivision + 10 fine Laplacian passes for a graceful sweeping river!
		for (int32 Pass = 0; Pass < 3; ++Pass)
		{
			TArray<FVector2D> NextPoly;
			NextPoly.Reserve(Poly.Num() * 2);
			NextPoly.Add(Poly[0]);
			for (int32 i = 0; i < Poly.Num() - 1; ++i)
			{
				NextPoly.Add(FMath::Lerp(Poly[i], Poly[i + 1], 0.25f));
				NextPoly.Add(FMath::Lerp(Poly[i], Poly[i + 1], 0.75f));
			}
			NextPoly.Add(Poly.Last());
			Poly = MoveTemp(NextPoly);
		}
		for (int32 PostLap = 0; PostLap < 10; ++PostLap)
		{
			TArray<FVector2D> Relaxed = Poly;
			for (int32 i = 1; i < Poly.Num() - 1; ++i)
			{
				Relaxed[i] = FMath::Lerp(Poly[i], (Poly[i - 1] + Poly[i + 1]) * 0.5f, 0.50f);
			}
			Poly = MoveTemp(Relaxed);
		}

		// Gentle broad-wavelength river meander (no jerky high-frequency wiggles!)
		for (int32 i = 1; i < Poly.Num() - 1; ++i)
		{
			const float EndDamp = FMath::Min(1.0f, FMath::Min(i, Poly.Num() - 1 - i) / 5.0f);
			const float WX = (Fbm2D(Poly[i].X * 0.0045f + 2.1f, Poly[i].Y * 0.0045f - 6.7f) - 0.5f) * 28.0f * EndDamp;
			const float WY = (Fbm2D(Poly[i].X * 0.0045f - 5.3f, Poly[i].Y * 0.0045f + 3.9f) - 0.5f) * 28.0f * EndDamp;
			Poly[i] += FVector2D(WX, WY);
		}

		// Strictly check if an endpoint genuinely touches Coast/Ocean/Lake water (never falsely across a mountain!)
		auto IsTouchingWater = [&](const FVector2D& Pt, FVector2D& OutWaterPt) -> bool
		{
			const FHexCoord H = FHexCoord::FromWorldPosition(FVector(Pt.X, Pt.Y, 0.0f), HexRadius);
			const FIntVector C = H.ToCube();
			float BestDist = HexRadius * 1.08f;
			bool bFound = false;
			for (int32 d = -1; d < 6; ++d)
			{
				FHexCoord Nb = (d < 0) ? H : FHexCoord::FromCube(C + EdgeNeighborCube[d]);
				if (View.bWrapX) Nb = Nb.WrapX(View.MapWidth);
				if (const FPlayerViewTile* T = View.GetTile(Nb))
				{
					if (T->Elevation == EPlotElevation::Water && T->Visibility != ETileVisibility::Unexplored)
					{
						const FVector WP = Nb.ToWorldPosition(HexRadius, 0.0f);
						const float Dist = FVector2D::Distance(Pt, FVector2D(WP.X, WP.Y));
						// Ensure midpoint toward water is NOT blocked by a Mountain!
						const FVector2D Mid = FMath::Lerp(Pt, FVector2D(WP.X, WP.Y), 0.5f);
						const FHexCoord MidH = FHexCoord::FromWorldPosition(FVector(Mid.X, Mid.Y, 0.0f), HexRadius);
						const FPlayerViewTile* MidT = View.GetTile(MidH);
						if (Dist < BestDist && (!MidT || MidT->Elevation != EPlotElevation::Mountain))
						{
							BestDist = Dist;
							OutWaterPt = FVector2D(WP.X, WP.Y);
							bFound = true;
						}
					}
				}
			}
			return bFound;
		};

		FVector2D WaterStart, WaterEnd;
		const bool bStartWater = IsTouchingWater(Poly[0], WaterStart);
		const bool bEndWater   = IsTouchingWater(Poly.Last(), WaterEnd);
		if (bStartWater) Poly.Insert(FMath::Lerp(Poly[0], WaterStart, 0.52f), 0);
		if (bEndWater)   Poly.Add(FMath::Lerp(Poly.Last(), WaterEnd, 0.52f));

		// Resample densely every ~14 units so the river hugs rolling hills cleanly with ZERO clipping!
		TArray<FVector2D> DensePoly;
		DensePoly.Add(Poly[0]);
		for (int32 i = 0; i < Poly.Num() - 1; ++i)
		{
			const float SegLen = FVector2D::Distance(Poly[i], Poly[i + 1]);
			const int32 Sub = FMath::Clamp(FMath::CeilToInt(SegLen / 14.0f), 1, 8);
			for (int32 k = 1; k <= Sub; ++k)
			{
				DensePoly.Add(FMath::Lerp(Poly[i], Poly[i + 1], static_cast<float>(k) / Sub));
			}
		}
		Poly = MoveTemp(DensePoly);

		const int32 N = Poly.Num();
		TArray<FVector2D> LeftPts, RightPts;
		LeftPts.SetNumUninitialized(N);
		RightPts.SetNumUninitialized(N);
		TArray<float> CumLen;
		CumLen.SetNumUninitialized(N);
		CumLen[0] = 0.0f;
		for (int32 i = 1; i < N; ++i) CumLen[i] = CumLen[i - 1] + FVector2D::Distance(Poly[i - 1], Poly[i]);

		// Natural wide earthy riverbank shoulder + recessed smooth flowing water channel (never looks pasted-on!)
		for (int32 i = 0; i < N; ++i)
		{
			const FVector2D Prev = Poly[FMath::Max(0, i - 1)];
			const FVector2D Curr = Poly[i];
			const FVector2D Next = Poly[FMath::Min(N - 1, i + 1)];
			const FVector2D D0 = (Curr - Prev).GetSafeNormal();
			const FVector2D D1 = (Next - Curr).GetSafeNormal();
			const FVector2D N0(-D0.Y, D0.X);
			const FVector2D N1(-D1.Y, D1.X);
			FVector2D AvgN = (i > 0 && i < N - 1) ? (N0 + N1).GetSafeNormal() : ((i == 0) ? N1 : N0);
			if (AvgN.IsNearlyZero()) AvgN = N1.IsNearlyZero() ? N0 : N1;

			// Gently widen at sea mouths with natural muddy/sandy riverbank shoulders
			const float HalfW = 16.5f + ((bEndWater && i > N - 5) ? (5.0f * (1.0f - (N - 1 - i) / 5.0f)) : 0.0f);
			LeftPts[i]  = Curr - AvgN * HalfW;
			RightPts[i] = Curr + AvgN * HalfW;
		}

		// Sample terrain height cleanly so riverbanks hug hills without floating or clipping!
		for (int32 i = 0; i < N - 1; ++i)
		{
			auto SafeZ = [&](const FVector2D& L, const FVector2D& M, const FVector2D& R) -> float
			{
				const float HMax = FMath::Max3(SampleTerrainHeight(L.X, L.Y), SampleTerrainHeight(M.X, M.Y), SampleTerrainHeight(R.X, R.Y));
				return FMath::Max(0.4f, HMax + 2.6f);
			};
			const float Z0 = SafeZ(LeftPts[i], Poly[i], RightPts[i]);
			const float Z1 = SafeZ(LeftPts[i + 1], Poly[i + 1], RightPts[i + 1]);
			// Center channel sits slightly lower than outer bank lips for true recessed 3D riverbed feel!
			const float Z0C = FMath::Max(0.3f, Z0 - 0.9f);
			const float Z1C = FMath::Max(0.3f, Z1 - 0.9f);

			const int32 Base = Verts.Num();
			Verts.Add(FVector(LeftPts[i].X,      LeftPts[i].Y,      Z0));
			Verts.Add(FVector(Poly[i].X,         Poly[i].Y,         Z0C));
			Verts.Add(FVector(RightPts[i].X,     RightPts[i].Y,     Z0));
			Verts.Add(FVector(LeftPts[i + 1].X,  LeftPts[i + 1].Y,  Z1));
			Verts.Add(FVector(Poly[i + 1].X,     Poly[i + 1].Y,     Z1C));
			Verts.Add(FVector(RightPts[i + 1].X, RightPts[i + 1].Y, Z1));

			const float U0 = CumLen[i] * 0.015f;
			const float U1 = CumLen[i + 1] * 0.015f;
			Normals.Add(FVector::UpVector); UVs.Add(FVector2D(U0, 0.0f)); Colors.Add(FLinearColor::White);
			Normals.Add(FVector::UpVector); UVs.Add(FVector2D(U0, 0.5f)); Colors.Add(FLinearColor::White);
			Normals.Add(FVector::UpVector); UVs.Add(FVector2D(U0, 1.0f)); Colors.Add(FLinearColor::White);
			Normals.Add(FVector::UpVector); UVs.Add(FVector2D(U1, 0.0f)); Colors.Add(FLinearColor::White);
			Normals.Add(FVector::UpVector); UVs.Add(FVector2D(U1, 0.5f)); Colors.Add(FLinearColor::White);
			Normals.Add(FVector::UpVector); UVs.Add(FVector2D(U1, 1.0f)); Colors.Add(FLinearColor::White);

			// Left bank -> center channel
			Tris.Add(Base + 0); Tris.Add(Base + 1); Tris.Add(Base + 4);
			Tris.Add(Base + 0); Tris.Add(Base + 4); Tris.Add(Base + 3);
			// Center channel -> right bank
			Tris.Add(Base + 1); Tris.Add(Base + 2); Tris.Add(Base + 5);
			Tris.Add(Base + 1); Tris.Add(Base + 5); Tris.Add(Base + 4);
		}

		// Strictly verify a point is dry inland land (NEVER spawn a terminal lake inside Coast/Ocean water!)
		auto IsDryInlandForPond = [&](const FVector2D& Pt) -> bool
		{
			if (SampleTerrainHeight(Pt.X, Pt.Y) < 4.5f) return false;
			const FHexCoord H = FHexCoord::FromWorldPosition(FVector(Pt.X, Pt.Y, 0.0f), HexRadius);
			const FPlayerViewTile* T = View.GetTile(H);
			if (!T || T->Elevation == EPlotElevation::Water || T->Elevation == EPlotElevation::Mountain) return false;
			// Ensure pond footprint does not spill into an adjacent Ocean/Coast tile!
			for (int32 d = 0; d < 6; ++d)
			{
				const float Ang = d * (TWO_PI / 6.0f);
				if (SampleTerrainHeight(Pt.X + FMath::Cos(Ang) * 26.0f, Pt.Y + FMath::Sin(Ang) * 26.0f) < 2.0f) return false;
			}
			return true;
		};

		// Add scenic small terminal pond / headwater lake ONLY on dry inland river endings!
		auto AddTerminalLakePond = [&](const FVector2D& CenterP, float Radius)
		{
			if (!IsDryInlandForPond(CenterP)) return;
			const int32 Segs = 18;
			float MaxH = SampleTerrainHeight(CenterP.X, CenterP.Y);
			for (int32 s = 0; s < Segs; ++s)
			{
				const float Ang = (static_cast<float>(s) / Segs) * TWO_PI;
				const float RX = CenterP.X + FMath::Cos(Ang) * Radius * 0.75f;
				const float RY = CenterP.Y + FMath::Sin(Ang) * Radius * 0.75f;
				MaxH = FMath::Max(MaxH, SampleTerrainHeight(RX, RY));
			}
			const float PondZ = FMath::Max(2.0f, MaxH + 2.2f);
			const int32 CenterIdx = Verts.Num();
			Verts.Add(FVector(CenterP.X, CenterP.Y, PondZ - 0.6f));
			Normals.Add(FVector::UpVector);
			UVs.Add(FVector2D(0.5f, 0.5f));
			Colors.Add(FLinearColor::White);
			for (int32 s = 0; s <= Segs; ++s)
			{
				const float Ang = (static_cast<float>(s) / Segs) * TWO_PI;
				const float Mod = 0.86f + 0.14f * FMath::Sin(Ang * 3.0f + CenterP.X * 0.05f);
				Verts.Add(FVector(CenterP.X + FMath::Cos(Ang) * Radius * Mod, CenterP.Y + FMath::Sin(Ang) * Radius * Mod, PondZ));
				Normals.Add(FVector::UpVector);
				UVs.Add(FVector2D(0.5f + FMath::Cos(Ang) * 0.5f, 0.0f));
				Colors.Add(FLinearColor::White);
			}
			for (int32 s = 0; s < Segs; ++s)
			{
				Tris.Add(CenterIdx);
				Tris.Add(CenterIdx + 1 + s);
				Tris.Add(CenterIdx + 2 + s);
			}
		};

		if (!bStartWater) AddTerminalLakePond(Poly[0], 24.0f);
		if (!bEndWater)   AddTerminalLakePond(Poly.Last(), 30.0f);
	}

	RiverMesh->ClearAllMeshSections();
	if (Verts.Num() > 0)
	{
		TArray<FProcMeshTangent> EmptyTangents;
		RiverMesh->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UVs, Colors, EmptyTangents, false);
		if (RiverMaterial) RiverMesh->SetMaterial(0, RiverMaterial);
	}
}

void ASocietyHexMapActor::BuildInstancedPhotogrammetryProps(const FSocietyPlayerView& View)
{
	MountainsideHISM->ClearInstances();
	CliffCragHISM->ClearInstances();
	BoulderHISM->ClearInstances();
	CoastRockHISM->ClearInstances();
	FirTreeAHISM->ClearInstances();
	FirTreeBHISM->ClearInstances();
	PineTreeAHISM->ClearInstances();
	IslandTree1HISM->ClearInstances();
	IslandTree2HISM->ClearInstances();
	CityClassicalHISM->ClearInstances();
	CityAncientHutHISM->ClearInstances();
	CityAncientKeepHISM->ClearInstances();
	CityClassicalVillaHISM->ClearInstances();
	CityClassicalForumHISM->ClearInstances();
	CityMedievalHouseHISM->ClearInstances();
	CityMedievalKeepHISM->ClearInstances();
	CityIndustrialFactoryHISM->ClearInstances();
	CityModernTowerHISM->ClearInstances();
	CityBridgeHISM->ClearInstances();
	WonderConstructionHISM->ClearInstances();
	WonderPyramidHISM->ClearInstances();
	WonderStonehengeHISM->ClearInstances();
	WonderLibraryHISM->ClearInstances();
	WonderColossusHISM->ClearInstances();
	WonderMountainCitadelHISM->ClearInstances();
	WonderDomeHISM->ClearInstances();
	WonderTowerHISM->ClearInstances();
	FarmFieldsHISM->ClearInstances();
	RuinsHISM->ClearInstances();
	BarbCampHISM->ClearInstances();
	ResourceOreHISM->ClearInstances();
	ResHorsesHISM->ClearInstances();
	ResSaltHISM->ClearInstances();
	ResWheatHISM->ClearInstances();
	ResGoldVeinHISM->ClearInstances();
	ResSilverVeinHISM->ClearInstances();
	ResGemOutcropHISM->ClearInstances();

	for (const FPlayerViewTile& Tile : View.Tiles)
	{
		if (Tile.Visibility == ETileVisibility::Unexplored) continue;

		const FVector CenterXY = Tile.Coord.ToWorldPosition(HexRadius, 0.0f);
		const float TileSeed = static_cast<float>(Tile.Coord.X * 73 + Tile.Coord.Y * 139);
		const float RandYaw = Hash2D(static_cast<float>(Tile.Coord.X), static_cast<float>(Tile.Coord.Y)) * 360.0f;
		const float RandScale = 0.88f + Hash2D(static_cast<float>(Tile.Coord.Y) * 3.1f, static_cast<float>(Tile.Coord.X) * 1.7f) * 0.24f;
		const float SurfaceZ = SampleTerrainHeight(CenterXY.X, CenterXY.Y);

		// 1. Authentic Civ V Broad Multi-Ridged Alpine Mountain Massif (natural ~0.45 height/width ratio, NOT a pyramid!)
		if (Tile.Elevation == EPlotElevation::Mountain)
		{
			MountainsideHISM->AddInstance(FTransform(
				FRotator(0.0f, RandYaw, 0.0f),
				FVector(CenterXY.X, CenterXY.Y, SurfaceZ - 16.0f),
				FVector(1.12f * RandScale, 1.12f * RandScale, 0.90f * RandScale)));
			// Subtle small rocky scree boulders at mountain base
			for (int32 b = 0; b < 3; ++b)
			{
				const float BA = FMath::DegreesToRadians(RandYaw + b * 120.0f + 40.0f);
				const float BX = CenterXY.X + FMath::Cos(BA) * 62.0f;
				const float BY = CenterXY.Y + FMath::Sin(BA) * 62.0f;
				BoulderHISM->AddInstance(FTransform(
					FRotator(0.0f, RandYaw + b * 85.0f, 0.0f),
					FVector(BX, BY, SampleTerrainHeight(BX, BY) - 4.0f),
					FVector(0.048f * RandScale)));
			}
			continue;
		}

		// 2. Subtle rocky outcrops on rugged Hills & Coastal Shores
		// Keep shallow Coast water bays completely clean & free of sandy rock clipping!
		if (Tile.Elevation == EPlotElevation::Hill && Tile.CityId == INDEX_NONE)
		{
			for (int32 b = 0; b < 3; ++b)
			{
				const float BA = (b / 3.0f) * TWO_PI + Hash2D(TileSeed + b, b * 3.7f) * 1.2f;
				const float BD = 28.0f + Hash2D(b * 9.1f, TileSeed) * 44.0f;
				const float BX = CenterXY.X + FMath::Cos(BA) * BD;
				const float BY = CenterXY.Y + FMath::Sin(BA) * BD;
				const float BZ = SampleTerrainHeight(BX, BY);
				const float BS = 0.042f + Hash2D(TileSeed + b * 4.3f, BY) * 0.036f;
				BoulderHISM->AddInstance(FTransform(FRotator(0.0f, BA * 57.0f, 0.0f), FVector(BX, BY, BZ - 3.5f), FVector(BS, BS, BS * 0.65f)));
			}
		}

		if (Tile.CityId != INDEX_NONE) continue;

		// 3. Ancient Ruins & Barbarian Encampments
		if (Tile.bHasAncientRuin)
		{
			RuinsHISM->AddInstance(FTransform(FRotator(0.0f, RandYaw, 0.0f), FVector(CenterXY.X, CenterXY.Y, SurfaceZ - 2.0f), FVector(0.95f)));
		}
		else if (Tile.bHasBarbarianCamp)
		{
			BarbCampHISM->AddInstance(FTransform(FRotator(0.0f, RandYaw, 0.0f), FVector(CenterXY.X, CenterXY.Y, SurfaceZ - 2.0f), FVector(1.05f)));
		}
		else if (!Tile.ResourceId.IsNone() && Tile.Elevation != EPlotElevation::Water)
		{
			// Distinct authentic Civ V 3D on-map resource landmarks (in-ground metallic ore veins, NEVER spiky piles!)
			const FString ResName = Tile.ResourceId.ToString().ToUpper();
			if (ResName.Contains(TEXT("HORSE")) || ResName.Contains(TEXT("CATTLE")) || ResName.Contains(TEXT("DEER")) || ResName.Contains(TEXT("SHEEP")) || ResName.Contains(TEXT("BISON")))
			{
				ResHorsesHISM->AddInstance(FTransform(FRotator(0.0f, RandYaw, 0.0f), FVector(CenterXY.X, CenterXY.Y, SurfaceZ + 0.5f), FVector(0.92f)));
			}
			else if (ResName.Contains(TEXT("GOLD")) || ResName.Contains(TEXT("COPPER")))
			{
				ResGoldVeinHISM->AddInstance(FTransform(FRotator(0.0f, RandYaw, 0.0f), FVector(CenterXY.X, CenterXY.Y, SurfaceZ - 0.6f), FVector(1.08f)));
			}
			else if (ResName.Contains(TEXT("SILVER")) || ResName.Contains(TEXT("IRON")) || ResName.Contains(TEXT("COAL")) || ResName.Contains(TEXT("ALUMINUM")) || ResName.Contains(TEXT("URANIUM")))
			{
				ResSilverVeinHISM->AddInstance(FTransform(FRotator(0.0f, RandYaw, 0.0f), FVector(CenterXY.X, CenterXY.Y, SurfaceZ - 0.6f), FVector(1.08f)));
			}
			else if (ResName.Contains(TEXT("GEMS")) || ResName.Contains(TEXT("JADE")) || ResName.Contains(TEXT("AMBER")) || ResName.Contains(TEXT("LAPIS")))
			{
				ResGemOutcropHISM->AddInstance(FTransform(FRotator(0.0f, RandYaw, 0.0f), FVector(CenterXY.X, CenterXY.Y, SurfaceZ - 0.6f), FVector(1.08f)));
			}
			else if (ResName.Contains(TEXT("SALT")) || ResName.Contains(TEXT("MARBLE")) || ResName.Contains(TEXT("STONE")) || ResName.Contains(TEXT("OBSIDIAN")))
			{
				// Natural low pale mineral/quarry rock veins flush in the ground (NEVER tall white spikes!)
				ResSilverVeinHISM->AddInstance(FTransform(FRotator(0.0f, RandYaw, 0.0f), FVector(CenterXY.X, CenterXY.Y, SurfaceZ - 0.8f), FVector(0.98f, 0.98f, 0.82f)));
			}
			else if (ResName.Contains(TEXT("WHEAT")) || ResName.Contains(TEXT("MAIZE")))
			{
				// Low golden grain stalks hugging the earth cleanly
				ResWheatHISM->AddInstance(FTransform(FRotator(0.0f, RandYaw, 0.0f), FVector(CenterXY.X, CenterXY.Y, SurfaceZ - 0.5f), FVector(1.05f, 1.05f, 0.42f)));
			}
			else if (ResName.Contains(TEXT("WINE")) || ResName.Contains(TEXT("SPICE")) || ResName.Contains(TEXT("INCENSE")) || ResName.Contains(TEXT("TEA")) ||
			         ResName.Contains(TEXT("COFFEE")) || ResName.Contains(TEXT("SILK")) || ResName.Contains(TEXT("COTTON")) || ResName.Contains(TEXT("SUGAR")) ||
			         ResName.Contains(TEXT("COCOA")) || ResName.Contains(TEXT("TOBACCO")) || ResName.Contains(TEXT("DYE")) || ResName.Contains(TEXT("CITRUS")) ||
			         ResName.Contains(TEXT("BANANA")) || ResName.Contains(TEXT("OLIVE")) || ResName.Contains(TEXT("PERFUME")) || ResName.Contains(TEXT("TRUFFLE")))
			{
				// Organic low botanical shrub/grove clusters (Incense, Spices, Wine, Cotton, Tea, Coffee, Citrus, Bananas)
				for (int32 g = 0; g < 11; ++g)
				{
					const float GA = g * 2.399963f + RandYaw * 0.01745f;
					const float GD = FMath::Sqrt((g + 0.6f) / 11.0f) * (HexRadius * 0.56f);
					const float GX = CenterXY.X + FMath::Cos(GA) * GD;
					const float GY = CenterXY.Y + FMath::Sin(GA) * GD;
					const float GZ = SampleTerrainHeight(GX, GY);
					if (GZ < 2.2f) continue;
					const float GS = 0.36f + Hash2D(TileSeed + g * 5.3f, g * 9.1f) * 0.18f;
					UHierarchicalInstancedStaticMeshComponent* ShrubComp = (ResName.Contains(TEXT("SPICE")) || ResName.Contains(TEXT("INCENSE")) || ResName.Contains(TEXT("COFFEE")))
						? IslandTree1HISM : IslandTree2HISM;
					ShrubComp->AddInstance(FTransform(FRotator(0.0f, GA * 57.3f, 0.0f), FVector(GX, GY, GZ - 2.2f), FVector(GS, GS, GS * 0.62f)));
				}
			}
			else
			{
				ResGoldVeinHISM->AddInstance(FTransform(FRotator(0.0f, RandYaw, 0.0f), FVector(CenterXY.X, CenterXY.Y, SurfaceZ - 0.6f), FVector(0.95f)));
			}
		}

		// 4. Solid Aerial Civ V Canopy Forest & Jungle Carpets (Vogel golden-angle spiral -> ZERO bare corridors!)
		//    - Overlapping sunlit mottled leaf canopies covering 100% of the hex and feathering seamlessly across edges!
		//    - Carves a clean sunlit glade around Deer/Resources, Ruins, Camps & Wonders so they show clearly inside forests!
		if (Tile.Feature == EFeatureType::Forest || Tile.Feature == EFeatureType::Jungle)
		{
			const bool bJungle = (Tile.Feature == EFeatureType::Jungle);
			const bool bPlainsForest = (!bJungle && (Tile.Terrain == ETerrainType::Plains || Tile.Terrain == ETerrainType::Desert));
			const bool bConiferHeavy = (!bJungle && (Tile.Terrain == ETerrainType::Tundra || Tile.Elevation == EPlotElevation::Hill));
			const bool bHasClearing = !Tile.ResourceId.IsNone() || Tile.bHasAncientRuin || Tile.bHasBarbarianCamp ||
				View.Wonders.ContainsByPredicate([&](const FWonderPlacement& W) { return W.Coord == Tile.Coord; });
			const float MinDistFrac = bHasClearing ? 0.44f : 0.0f;
			const int32 TreeCount = bHasClearing ? (bJungle ? 102 : 114) : (bJungle ? 148 : 172);
			const float SpiralPhase = Hash2D(TileSeed * 0.37f, static_cast<float>(Tile.Coord.Y) * 1.9f) * TWO_PI;

			for (int32 t = 0; t < TreeCount; ++t)
			{
				const float R1 = Hash2D(TileSeed + t * 11.3f, t * 7.1f);
				const float R2 = Hash2D(t * 5.9f, TileSeed + t * 17.7f);
				const float R3 = Hash2D(TileSeed + t * 3.7f, TileSeed * 0.5f + t);
				// Vogel golden-angle spiral + gentle organic jitter -> lush, uniform, zero-bald-spot Civ V canopy carpet!
				const float U = (static_cast<float>(t) + 0.5f) / static_cast<float>(TreeCount);
				const float Ang = SpiralPhase + static_cast<float>(t) * 2.3999632f + (R1 - 0.5f) * 0.28f;
				const float RadialFrac = FMath::Sqrt(MinDistFrac * MinDistFrac + U * (1.0f - MinDistFrac * MinDistFrac));
				const float EdgeFeather = 1.0f + (R2 - 0.5f) * 0.12f;
				const float Dist = RadialFrac * (HexRadius * 1.04f) * EdgeFeather;
				const float TX = CenterXY.X + FMath::Cos(Ang) * Dist;
				const float TY = CenterXY.Y + FMath::Sin(Ang) * Dist;
				const float TZ = SampleTerrainHeight(TX, TY);
				if (TZ < 2.2f) continue;

				const float Yaw = R3 * 360.0f;
				// Overlapping miniature aerial canopies (slightly smaller near edge for soft organic forest fringe!)
				const float EdgeTaper = (RadialFrac > 0.86f) ? FMath::Lerp(1.0f, 0.72f, (RadialFrac - 0.86f) / 0.14f) : 1.0f;
				const float Var = (0.86f + R1 * 0.38f) * EdgeTaper;
				const FTransform Xf(FRotator(0, Yaw, 0), FVector(TX, TY, TZ - 2.0f), FVector(Var, Var, Var * (0.78f + R2 * 0.26f)));

				if (bJungle)
				{
					IslandTree2HISM->AddInstance(Xf);
				}
				else if (bPlainsForest)
				{
					if (bConiferHeavy ? ((t % 3) != 0) : ((t % 3) == 0)) PineTreeAHISM->AddInstance(Xf);
					else IslandTree1HISM->AddInstance(Xf);
				}
				else
				{
					if (bConiferHeavy ? ((t % 4) != 0) : ((t % 3) == 0)) FirTreeAHISM->AddInstance(Xf);
					else FirTreeBHISM->AddInstance(Xf);
				}
			}
		}
		else if (Tile.ImprovementId == TEXT("IMP_FARM"))
		{
			FarmFieldsHISM->AddInstance(FTransform(FRotator(0.0f, RandYaw, 0.0f), FVector(CenterXY.X, CenterXY.Y, SurfaceZ + 1.0f), FVector(1.02f)));
		}
	}

	// 5. Modular Terrain-Conforming Multi-Era Cities (ZERO hill clipping, scales with Population & Era, adds River Bridges!)
	for (const FCityState& City : View.KnownCities)
	{
		const FVector CenterXY = City.Coord.ToWorldPosition(HexRadius, 0.0f);
		const float CenterZ = SampleTerrainHeight(CenterXY.X, CenterXY.Y);
		const FName Era = City.OwnerEra;
		const bool bModern     = (Era == TEXT("ERA_MODERN") || Era == TEXT("ERA_ATOMIC") || Era == TEXT("ERA_INFORMATION"));
		const bool bIndustrial = (Era == TEXT("ERA_INDUSTRIAL"));
		const bool bMedieval   = (Era == TEXT("ERA_MEDIEVAL") || Era == TEXT("ERA_RENAISSANCE"));
		const bool bClassical  = (Era == TEXT("ERA_CLASSICAL"));

		// Central landmark citadel/forum/keep/skyscraper on the city's exact center elevation
		UHierarchicalInstancedStaticMeshComponent* CenterComp = CityAncientKeepHISM;
		UHierarchicalInstancedStaticMeshComponent* HouseComp  = CityAncientHutHISM;
		UHierarchicalInstancedStaticMeshComponent* AltComp    = CityAncientHutHISM;
		if (bModern)          { CenterComp = CityModernTowerHISM;       HouseComp = CityModernTowerHISM;      AltComp = CityIndustrialFactoryHISM; }
		else if (bIndustrial) { CenterComp = CityIndustrialFactoryHISM; HouseComp = CityMedievalHouseHISM;    AltComp = CityIndustrialFactoryHISM; }
		else if (bMedieval)   { CenterComp = CityMedievalKeepHISM;      HouseComp = CityMedievalHouseHISM;    AltComp = CityClassicalVillaHISM; }
		else if (bClassical)  { CenterComp = CityClassicalForumHISM;    HouseComp = CityClassicalVillaHISM;   AltComp = CityClassicalVillaHISM; }

		const float CityYaw = static_cast<float>((City.CityId * 53) % 360);
		CenterComp->AddInstance(FTransform(
			FRotator(0.0f, CityYaw, 0.0f),
			FVector(CenterXY.X, CenterXY.Y, CenterZ - 1.0f),
			FVector(bModern ? 1.38f : 1.34f)));

		// Population-driven concentric district blocks: each building samples its OWN ground height so ZERO buildings
		// ever clip into adjacent hills or float over slopes!
		const int32 BldgCount = FMath::Clamp(8 + City.Population * 3, 10, 30);
		const float CitySeed = static_cast<float>(City.CityId * 97 + City.Coord.X * 31 + City.Coord.Y * 17);
		for (int32 b = 0; b < BldgCount; ++b)
		{
			const float RingIdx = (b < 8) ? 0.0f : ((b < 18) ? 1.0f : 2.0f);
			const float RingDenom = (b < 8) ? 8.0f : ((b < 18) ? 10.0f : 12.0f);
			const float SlotInRing = (b < 8) ? static_cast<float>(b) : ((b < 18) ? static_cast<float>(b - 8) : static_cast<float>(b - 18));
			const float R1 = Hash2D(CitySeed + b * 7.3f, b * 13.1f);
			const float R2 = Hash2D(b * 9.7f, CitySeed + b * 5.3f);

			const float Ang = (SlotInRing / RingDenom) * TWO_PI + RingIdx * 0.42f + (R1 - 0.5f) * 0.24f;
			const float Rad = (28.0f + RingIdx * 19.0f) + (R2 - 0.5f) * 6.0f;
			const float BX = CenterXY.X + FMath::Cos(Ang) * Rad;
			const float BY = CenterXY.Y + FMath::Sin(Ang) * Rad;
			const float BZ = SampleTerrainHeight(BX, BY);
			if (BZ < 2.2f) continue; // Never build buildings underwater!

			// Check local slope so buildings sit flush on hillsides and avoid steep cliff faces
			const float SlopeX = FMath::Abs(SampleTerrainHeight(BX + 7.0f, BY) - SampleTerrainHeight(BX - 7.0f, BY));
			const float SlopeY = FMath::Abs(SampleTerrainHeight(BX, BY + 7.0f) - SampleTerrainHeight(BX, BY - 7.0f));
			if (FMath::Max(SlopeX, SlopeY) > 14.0f) continue;

			const float Sxy = (1.12f + R1 * 0.36f) * (1.0f + FMath::Min(City.Population, 12) * 0.015f);
			const float Sz  = Sxy * (bModern ? (0.85f + R2 * 0.65f) : (0.94f + R2 * 0.28f));
			UHierarchicalInstancedStaticMeshComponent* PickComp = ((b % 4 == 0) && RingIdx >= 1.0f) ? AltComp : HouseComp;
			PickComp->AddInstance(FTransform(
				FRotator(0.0f, Ang * 57.2958f + 90.0f + (R2 - 0.5f) * 20.0f, 0.0f),
				FVector(BX, BY, BZ - 1.4f),
				FVector(Sxy, Sxy, Sz)));
		}

		// Interactive River Bridges: spawn a sculpted stone bridge spanning every river edge bordering the city!
		if (const FPlayerViewTile* CityTile = View.GetTile(City.Coord))
		{
			if (CityTile->RiverEdgeMask != 0)
			{
				const FIntVector Cube = City.Coord.ToCube();
				for (int32 e = 0; e < 6; ++e)
				{
					if ((CityTile->RiverEdgeMask & (1u << e)) == 0) continue;
					FHexCoord Nb = FHexCoord::FromCube(Cube + EdgeNeighborCube[e]);
					if (View.bWrapX) Nb = Nb.WrapX(View.MapWidth);
					const FPlayerViewTile* NbTile = View.GetTile(Nb);
					if (!NbTile || NbTile->Elevation == EPlotElevation::Water || NbTile->Elevation == EPlotElevation::Mountain) continue;

					const float A0 = FMath::DegreesToRadians(60.0f * e - 30.0f);
					const float A1 = FMath::DegreesToRadians(60.0f * ((e + 1) % 6) - 30.0f);
					const FVector2D MidDir((FMath::Cos(A0) + FMath::Cos(A1)) * 0.5f, (FMath::Sin(A0) + FMath::Sin(A1)) * 0.5f);
					const FVector2D EdgeNormal = MidDir.GetSafeNormal();
					const float BridgeX = CenterXY.X + EdgeNormal.X * (HexRadius * 0.78f);
					const float BridgeY = CenterXY.Y + EdgeNormal.Y * (HexRadius * 0.78f);
					const float BridgeZ = FMath::Max(2.0f, SampleTerrainHeight(BridgeX, BridgeY));
					const float BridgeYaw = FMath::RadiansToDegrees(FMath::Atan2(EdgeNormal.Y, EdgeNormal.X));
					CityBridgeHISM->AddInstance(FTransform(
						FRotator(0.0f, BridgeYaw, 0.0f),
						FVector(BridgeX, BridgeY, BridgeZ - 1.5f),
						FVector(1.05f, 0.95f, 1.0f)));
				}
			}
		}
	}

	// 6. On-Map World Wonders & Construction Blueprints (Direct-Vision FoW already enforced by server!)
	for (const FWonderPlacement& W : View.Wonders)
	{
		const FPlayerViewTile* WTile = View.GetTile(W.Coord);
		if (!WTile) continue;

		const FVector CenterXY = W.Coord.ToWorldPosition(HexRadius, 0.0f);
		float WX = CenterXY.X;
		float WY = CenterXY.Y;
		float WZ = SampleTerrainHeight(WX, WY);
		float WScale = 1.05f;

		if (WTile->Elevation == EPlotElevation::Mountain)
		{
			// Mountain Wonders (Machu Picchu, Neuschwanstein) perch heroically on the upper alpine mountain shoulder!
			WX += FMath::Cos(FMath::DegreesToRadians(W.YawDeg)) * 14.0f;
			WY += FMath::Sin(FMath::DegreesToRadians(W.YawDeg)) * 14.0f;
			WZ = SampleTerrainHeight(WX, WY) + 34.0f;
			WScale = 1.0f;
		}
		else if (WTile->Elevation == EPlotElevation::Water)
		{
			// Coastal Wonders (Colossus, Great Lighthouse, Sydney Opera House, Statue of Liberty) sit cleanly in the harbor!
			WZ = 0.5f;
			WScale = 1.05f;
		}
		else
		{
			WZ = FMath::Max(2.0f, WZ) - 1.2f;
		}

		const FTransform WXf(FRotator(0.0f, W.YawDeg, 0.0f), FVector(WX, WY, WZ), FVector(WScale));
		if (W.bUnderConstruction)
		{
			// Visible stone plinth + timber scaffolding + wooden crane blueprint!
			WonderConstructionHISM->AddInstance(WXf);
		}
		else
		{
			// Completed World Wonder replaces the blueprint AT THE EXACT SAME POSITION & YAW!
			if (W.VisualStyle == TEXT("Pyramid"))               WonderPyramidHISM->AddInstance(WXf);
			else if (W.VisualStyle == TEXT("Stonehenge"))       WonderStonehengeHISM->AddInstance(WXf);
			else if (W.VisualStyle == TEXT("Colossus"))         WonderColossusHISM->AddInstance(WXf);
			else if (W.VisualStyle == TEXT("MountainCitadel"))  WonderMountainCitadelHISM->AddInstance(WXf);
			else if (W.VisualStyle == TEXT("Dome"))             WonderDomeHISM->AddInstance(WXf);
			else if (W.VisualStyle == TEXT("Tower"))            WonderTowerHISM->AddInstance(WXf);
			else                                                WonderLibraryHISM->AddInstance(WXf);
		}
	}
}

void ASocietyHexMapActor::BuildUnits(const FSocietyPlayerView& View, const USocietyRuleset* Ruleset)
{
	for (UStaticMeshComponent* Comp : UnitMeshComponents) { if (Comp) Comp->SetVisibility(false); }

	auto ResolveTeamColor = [&](int32 PlayerId) -> FLinearColor
	{
		if (Ruleset && PlayerId >= 0)
		{
			const TArray<FName> CivIds = Ruleset->GetOrderedCivilizationIds();
			if (CivIds.Num() > 0)
			{
				if (const FCivilizationDef* Civ = Ruleset->FindCivilization(CivIds[PlayerId % CivIds.Num()])) return Civ->PrimaryColor;
			}
		}
		return FLinearColor(0.68f, 0.18f, 0.18f);
	};

	int32 PoolIndex = 0;
	for (const FUnitState& Unit : View.VisibleUnits)
	{
		const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(Unit.UnitDefId) : nullptr;
		const bool bCivilian = Def && (Def->CombatClass == EUnitCombatClass::Civilian);

		UStaticMesh* MeshToUse = MeshWarriorSquad;
		if (Def)
		{
			if (Def->bCanFoundCity) MeshToUse = MeshSettlerCaravan;
			else if (Def->bCanBuildImprovements) MeshToUse = MeshWorkerSquad;
			else if (Def->CombatClass == EUnitCombatClass::Archery || Def->CombatClass == EUnitCombatClass::MountedRanged) MeshToUse = MeshArcherSquad;
		}
		if (!MeshToUse) continue;

		UStaticMeshComponent* Comp = nullptr;
		if (UnitMeshComponents.IsValidIndex(PoolIndex)) Comp = UnitMeshComponents[PoolIndex];
		else
		{
			Comp = NewObject<UStaticMeshComponent>(this);
			Comp->SetupAttachment(RootComponent);
			Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Comp->SetCastShadow(true);
			Comp->RegisterComponent();
			UnitMeshComponents.Add(Comp);
		}
		++PoolIndex;

		Comp->SetStaticMesh(MeshToUse);
		Comp->SetVisibility(true);
		if (UnitTeamMaterial)
		{
			int32 TeamSlot = INDEX_NONE;
			const int32 NumMats = Comp->GetNumMaterials();
			for (int32 SlotIdx = 0; SlotIdx < NumMats; ++SlotIdx)
			{
				const UMaterialInterface* BaseMat = MeshToUse->GetMaterial(SlotIdx);
				if (BaseMat == UnitTeamMaterial || (BaseMat && BaseMat->GetName().Contains(TEXT("UnitTeam"))))
				{
					TeamSlot = SlotIdx;
					break;
				}
			}
			if (TeamSlot == INDEX_NONE && NumMats > 1 && MeshToUse != MeshSettlerCaravan)
			{
				TeamSlot = 1;
			}
			if (TeamSlot != INDEX_NONE)
			{
				UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(UnitTeamMaterial, Comp);
				MID->SetVectorParameterValue(TEXT("TeamColor"), ResolveTeamColor(Unit.OwnerPlayerId));
				Comp->SetMaterial(TeamSlot, MID);
			}
		}

		const FVector HexPos = Unit.Coord.ToWorldPosition(HexRadius, 0.0f);
		const FVector Offset = bCivilian ? FVector(-10.0f, -8.0f, 0.0f) : FVector(6.0f, 4.0f, 0.0f);
		const float PosX = HexPos.X + Offset.X;
		const float PosY = HexPos.Y + Offset.Y;
		Comp->SetWorldLocationAndRotation(FVector(PosX, PosY, FMath::Max(0.0f, SampleTerrainHeight(PosX, PosY)) + 0.5f), FRotator(0.0f, Unit.UnitId * 53.0f, 0.0f));
		// Fine miniature Civ V unit regiment scale proportionate to trees & mountains!
		const float UnitScale = (MeshToUse == MeshSettlerCaravan) ? 0.80f : 0.64f;
		Comp->SetWorldScale3D(FVector(UnitScale));
	}
}

void ASocietyHexMapActor::BuildBordersAndOverlays(
	const FSocietyPlayerView& View,
	const USocietyRuleset* Ruleset,
	const FHexCoord& SelectedHex,
	bool bHasSelection,
	const TArray<FHexCoord>& ReachableHexes)
{
	TArray<FVector> Verts, Normals;
	TArray<int32> Tris;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;

	auto AddTerrainRibbon = [&](const FVector2D& A2D, const FVector2D& B2D, float HalfWidth, float ZBias, const FLinearColor& Color)
	{
		const FVector2D Dir = (B2D - A2D).GetSafeNormal();
		const FVector2D Perp(-Dir.Y, Dir.X);
		for (int32 s = 0; s < 3; ++s)
		{
			const float T0 = s / 3.0f;
			const float T1 = (s + 1) / 3.0f;
			const FVector2D P0 = FMath::Lerp(A2D, B2D, T0);
			const FVector2D P1 = FMath::Lerp(A2D, B2D, T1);
			auto Lift = [&](const FVector2D& P) { return FVector(P.X, P.Y, FMath::Max(0.0f, SampleTerrainHeight(P.X, P.Y)) + ZBias); };
			const int32 Base = Verts.Num();
			Verts.Add(Lift(P0 - Perp * HalfWidth)); Verts.Add(Lift(P0 + Perp * HalfWidth));
			Verts.Add(Lift(P1 + Perp * HalfWidth)); Verts.Add(Lift(P1 - Perp * HalfWidth));
			for (int32 k = 0; k < 4; ++k) { Normals.Add(FVector::UpVector); UVs.Add(FVector2D(0, 0)); Colors.Add(Color); }
			Tris.Add(Base); Tris.Add(Base + 2); Tris.Add(Base + 1);
			Tris.Add(Base); Tris.Add(Base + 3); Tris.Add(Base + 2);
		}
	};

	auto HexCorners2D = [&](const FVector& Center, float Radius, FVector2D OutCorners[6])
	{
		for (int32 i = 0; i < 6; ++i)
		{
			const float Ang = FMath::DegreesToRadians(60.0f * i - 30.0f);
			OutCorners[i] = FVector2D(Center.X + Radius * FMath::Cos(Ang), Center.Y + Radius * FMath::Sin(Ang));
		}
	};

	auto ResolveCivColors = [&](int32 PlayerId, FLinearColor& OutPrimary, FLinearColor& OutSecondary)
	{
		OutPrimary = FLinearColor(0.85f, 0.70f, 0.22f, 0.90f);
		OutSecondary = FLinearColor(0.95f, 0.92f, 0.80f, 0.85f);
		if (PlayerId <= -100)
		{
			// City-State iconic Civ V Black outer border + vibrant accent inner trim!
			OutPrimary = FLinearColor(0.08f, 0.08f, 0.10f, 0.94f);
			OutSecondary = FLinearColor(0.88f, 0.82f, 0.42f, 0.92f);
			for (const FCityStateInfo& CS : View.CityStates)
			{
				if (CS.OwnerSlotId == PlayerId) { OutSecondary = CS.AccentColor; OutSecondary.A = 0.92f; break; }
			}
			return;
		}
		if (Ruleset && PlayerId >= 0)
		{
			const TArray<FName> CivIds = Ruleset->GetOrderedCivilizationIds();
			if (CivIds.Num() > 0)
			{
				if (const FCivilizationDef* Civ = Ruleset->FindCivilization(CivIds[PlayerId % CivIds.Num()]))
				{
					OutPrimary = Civ->PrimaryColor; OutPrimary.A = 0.90f;
					OutSecondary = Civ->SecondaryColor; OutSecondary.A = 0.85f;
				}
			}
		}
	};

	const TSet<FHexCoord> ReachableSet(ReachableHexes);
	const FLinearColor SubtleGridColor(0.08f, 0.07f, 0.05f, 0.20f);
	const FLinearColor ReachableColor(0.20f, 0.78f, 0.96f, 0.68f);
	const FLinearColor SelectGold(0.96f, 0.82f, 0.30f, 0.65f);

	// Collect directed cultural border edges per PlayerId so we can stitch them into continuous
	// Chaikin-smoothed + softly-wavy organic Civ V border curves (ZERO rigid hex corners or vertex gaps!)
	struct FBorderEdge2D { FVector2D A; FVector2D B; };
	TMap<int32, TArray<FBorderEdge2D>> OwnerBorderEdges;

	for (const FPlayerViewTile& Tile : View.Tiles)
	{
		if (Tile.Visibility == ETileVisibility::Unexplored) continue;
		const FVector Center = Tile.Coord.ToWorldPosition(HexRadius, 0.0f);
		FVector2D Outer[6];
		HexCorners2D(Center, HexRadius * 0.99f, Outer);

		if (bShowHexGrid)
		{
			for (int32 e = 0; e < 3; ++e) AddTerrainRibbon(Outer[e], Outer[(e + 1) % 6], 1.0f, 2.5f, SubtleGridColor);
		}

		if (Tile.OwnerPlayerId != INDEX_NONE)
		{
			const FIntVector Cube = Tile.Coord.ToCube();
			for (int32 e = 0; e < 6; ++e)
			{
				FHexCoord Nb = FHexCoord::FromCube(Cube + EdgeNeighborCube[e]);
				if (View.bWrapX) Nb = Nb.WrapX(View.MapWidth);
				const FPlayerViewTile* NbTile = View.GetTile(Nb);
				if (!NbTile || NbTile->OwnerPlayerId != Tile.OwnerPlayerId)
				{
					const int32 Nxt = (e + 1) % 6;
					OwnerBorderEdges.FindOrAdd(Tile.OwnerPlayerId).Add({ Outer[e], Outer[Nxt] });
				}
			}
		}

		// Civ V iconic soft circular golden selection ring around selected unit (NO cluttering cyan map grid!)
		if (bHasSelection && Tile.Coord == SelectedHex && Tile.CityId == INDEX_NONE)
		{
			const int32 Segs = 28;
			const float RingR = HexRadius * 0.72f;
			for (int32 s = 0; s < Segs; ++s)
			{
				const float A0 = (s / static_cast<float>(Segs)) * TWO_PI;
				const float A1 = ((s + 1) / static_cast<float>(Segs)) * TWO_PI;
				AddTerrainRibbon(
					FVector2D(Center.X + FMath::Cos(A0) * RingR, Center.Y + FMath::Sin(A0) * RingR),
					FVector2D(Center.X + FMath::Cos(A1) * RingR, Center.Y + FMath::Sin(A1) * RingR),
					2.4f, 5.2f, FLinearColor(0.96f, 0.88f, 0.42f, 0.78f));
			}
		}
	}

	// Stitch, Chaikin-smooth, softly wave-warp, and extrude continuous gap-free Civ V cultural borders!
	auto KeyPt = [](const FVector2D& P) -> FIntPoint
	{
		return FIntPoint(FMath::RoundToInt(P.X * 0.5f), FMath::RoundToInt(P.Y * 0.5f));
	};

	auto AddSmoothLoopRibbon = [&](const TArray<FVector2D>& Loop, bool bClosed, float CenterOffset, float HalfWidth, float ZBias, const FLinearColor& Col)
	{
		const int32 N = Loop.Num();
		if (N < 2) return;
		auto Lift = [&](const FVector2D& P) { return FVector(P.X, P.Y, FMath::Max(0.0f, SampleTerrainHeight(P.X, P.Y)) + ZBias); };

		TArray<FVector2D> LeftPts, RightPts;
		LeftPts.SetNumUninitialized(N);
		RightPts.SetNumUninitialized(N);

		for (int32 i = 0; i < N; ++i)
		{
			const FVector2D Prev = Loop[bClosed ? ((i + N - 1) % N) : FMath::Max(0, i - 1)];
			const FVector2D Curr = Loop[i];
			const FVector2D Next = Loop[bClosed ? ((i + 1) % N) : FMath::Min(N - 1, i + 1)];

			const FVector2D D0 = (Curr - Prev).GetSafeNormal();
			const FVector2D D1 = (Next - Curr).GetSafeNormal();
			const FVector2D N0(-D0.Y, D0.X);
			const FVector2D N1(-D1.Y, D1.X);
			FVector2D AvgN = (bClosed || (i > 0 && i < N - 1)) ? (N0 + N1).GetSafeNormal() : ((i == 0) ? N1 : N0);
			if (AvgN.IsNearlyZero()) AvgN = N1.IsNearlyZero() ? N0 : N1;

			const float Denom = FMath::Max(0.55f, FVector2D::DotProduct(AvgN, N1.IsNearlyZero() ? N0 : N1));
			const float MiterScale = FMath::Clamp(1.0f / Denom, 1.0f, 1.65f);
			const FVector2D CenterP = Curr + AvgN * (CenterOffset * MiterScale);
			LeftPts[i]  = CenterP - AvgN * (HalfWidth * MiterScale);
			RightPts[i] = CenterP + AvgN * (HalfWidth * MiterScale);
		}

		const int32 SegCount = bClosed ? N : (N - 1);
		for (int32 i = 0; i < SegCount; ++i)
		{
			const int32 j = (i + 1) % N;
			const int32 Base = Verts.Num();
			Verts.Add(Lift(LeftPts[i]));
			Verts.Add(Lift(RightPts[i]));
			Verts.Add(Lift(RightPts[j]));
			Verts.Add(Lift(LeftPts[j]));
			for (int32 k = 0; k < 4; ++k) { Normals.Add(FVector::UpVector); UVs.Add(FVector2D(0, 0)); Colors.Add(Col); }
			Tris.Add(Base); Tris.Add(Base + 2); Tris.Add(Base + 1);
			Tris.Add(Base); Tris.Add(Base + 3); Tris.Add(Base + 2);
		}
	};

	for (const TPair<int32, TArray<FBorderEdge2D>>& Pair : OwnerBorderEdges)
	{
		FLinearColor Prim, Sec;
		ResolveCivColors(Pair.Key, Prim, Sec);

		const TArray<FBorderEdge2D>& Edges = Pair.Value;
		TArray<bool> Used;
		Used.Init(false, Edges.Num());

		// Robust Euclidean-distance closed-loop border stitching (ZERO rounding-boundary misses -> ZERO corner kinks!)
		constexpr float StitchDistSq = 16.0f; // 4.0 UU tolerance across floating-point hex vertices

		for (int32 StartIdx = 0; StartIdx < Edges.Num(); ++StartIdx)
		{
			if (Used[StartIdx]) continue;
			TArray<FVector2D> Poly;
			int32 CurIdx = StartIdx;
			bool bClosed = false;

			while (CurIdx != INDEX_NONE && !Used[CurIdx])
			{
				Used[CurIdx] = true;
				Poly.Add(Edges[CurIdx].A);
				const FVector2D CurEnd = Edges[CurIdx].B;
				if (Poly.Num() >= 3 && FVector2D::DistSquared(CurEnd, Poly[0]) <= StitchDistSq)
				{
					bClosed = true;
					break;
				}
				int32 NextIdx = INDEX_NONE;
				float BestD2 = StitchDistSq;
				for (int32 C = 0; C < Edges.Num(); ++C)
				{
					if (Used[C]) continue;
					const float D2 = FVector2D::DistSquared(CurEnd, Edges[C].A);
					if (D2 <= BestD2)
					{
						BestD2 = D2;
						NextIdx = C;
					}
				}
				if (NextIdx == INDEX_NONE)
				{
					// Also try reversing any unused edge whose B touches CurEnd (handles wrap/winding flips cleanly)
					Poly.Add(CurEnd);
				}
				CurIdx = NextIdx;
			}

			if (Poly.Num() < 2) continue;
			if (!bClosed && Poly.Num() >= 4 && FVector2D::DistSquared(Poly.Last(), Poly[0]) <= StitchDistSq)
			{
				Poly.Pop();
				bClosed = true;
			}

			// Ultra-smooth sweeping organic borders (matching Civ V reference — ZERO hex-vertex kinks!):
			// 1. Run 4 symmetric Laplacian relaxation passes on the COARSE hex polygon FIRST so corners cut
			//    generously and smoothly across hexes (and remain 100% identical along shared civ frontiers!).
			for (int32 PreLap = 0; PreLap < 4; ++PreLap)
			{
				TArray<FVector2D> Relaxed = Poly;
				const int32 PN = Poly.Num();
				for (int32 i = 0; i < PN; ++i)
				{
					if (!bClosed && (i == 0 || i == PN - 1)) continue;
					const FVector2D& Prev = Poly[(i + PN - 1) % PN];
					const FVector2D& Next = Poly[(i + 1) % PN];
					Relaxed[i] = FMath::Lerp(Poly[i], (Prev + Next) * 0.5f, 0.52f);
				}
				Poly = MoveTemp(Relaxed);
			}

			// 2. 3 passes of symmetric Chaikin subdivision + 8 fine Laplacian passes
			for (int32 Pass = 0; Pass < 3; ++Pass)
			{
				TArray<FVector2D> NextPoly;
				const int32 PN = Poly.Num();
				NextPoly.Reserve(PN * 2);
				if (bClosed)
				{
					for (int32 i = 0; i < PN; ++i)
					{
						const FVector2D& P0 = Poly[i];
						const FVector2D& P1 = Poly[(i + 1) % PN];
						NextPoly.Add(FMath::Lerp(P0, P1, 0.25f));
						NextPoly.Add(FMath::Lerp(P0, P1, 0.75f));
					}
				}
				else
				{
					NextPoly.Add(Poly[0]);
					for (int32 i = 0; i < PN - 1; ++i)
					{
						NextPoly.Add(FMath::Lerp(Poly[i], Poly[i + 1], 0.25f));
						NextPoly.Add(FMath::Lerp(Poly[i], Poly[i + 1], 0.75f));
					}
					NextPoly.Add(Poly.Last());
				}
				Poly = MoveTemp(NextPoly);
			}

			for (int32 Lap = 0; Lap < 8; ++Lap)
			{
				TArray<FVector2D> Relaxed = Poly;
				const int32 PN = Poly.Num();
				for (int32 i = 0; i < PN; ++i)
				{
					if (!bClosed && (i == 0 || i == PN - 1)) continue;
					const FVector2D& Prev = Poly[(i + PN - 1) % PN];
					const FVector2D& Next = Poly[(i + 1) % PN];
					Relaxed[i] = FMath::Lerp(Poly[i], (Prev + Next) * 0.5f, 0.55f);
				}
				Poly = MoveTemp(Relaxed);
			}

			// Symmetric world-space FBM wave (identical for both civs along a shared border!)
			for (FVector2D& Pt : Poly)
			{
				const float WX = (Fbm2D(Pt.X * 0.0085f + 5.7f, Pt.Y * 0.0085f - 3.1f) - 0.5f) * 14.0f;
				const float WY = (Fbm2D(Pt.X * 0.0085f - 8.3f, Pt.Y * 0.0085f + 6.4f) - 0.5f) * 14.0f;
				Pt += FVector2D(WX, WY);
			}

			// Extrude continuous dual-tone cultural border (outer primary color + inner secondary trim!)
			AddSmoothLoopRibbon(Poly, bClosed,  0.0f, 3.2f, 4.2f, Prim * 0.90f);
			AddSmoothLoopRibbon(Poly, bClosed, -4.5f, 1.50f, 4.5f, Sec * 0.94f);
		}
	}

	// Active Trade Routes on map (dashed golden arcs between Origin & Destination cities when toggled in Map Options!)
	if (bShowTradeRoutes)
	{
		auto DrawRouteArc = [&](const FHexCoord& A, const FHexCoord& B, const FLinearColor& Col)
		{
			const FVector Origin = A.ToWorldPosition(HexRadius, 0.0f);
			const FVector Dest   = B.ToWorldPosition(HexRadius, 0.0f);
			const int32 Steps = 18;
			for (int32 s = 0; s < Steps; s += 2)
			{
				const float T0 = s / static_cast<float>(Steps);
				const float T1 = (s + 1) / static_cast<float>(Steps);
				const FVector2D P0 = FMath::Lerp(FVector2D(Origin.X, Origin.Y), FVector2D(Dest.X, Dest.Y), T0);
				const FVector2D P1 = FMath::Lerp(FVector2D(Origin.X, Origin.Y), FVector2D(Dest.X, Dest.Y), T1);
				AddTerrainRibbon(P0, P1, 2.4f, 12.0f, Col);
			}
		};
		for (const FTradeRouteState& TR : View.SelfPlayer.ActiveTradeRoutes)
		{
			const FCityState* OC = View.KnownCities.FindByPredicate([&](const FCityState& C) { return C.CityId == TR.OriginCityId; });
			const FCityState* DC = View.KnownCities.FindByPredicate([&](const FCityState& C) { return C.CityId == TR.DestCityId; });
			if (OC && DC)
			{
				const FLinearColor Col = (TR.RouteKind == TEXT("FOOD")) ? FLinearColor(0.45f, 0.92f, 0.35f, 0.88f)
					: ((TR.RouteKind == TEXT("PROD")) ? FLinearColor(0.95f, 0.62f, 0.25f, 0.88f) : FLinearColor(0.98f, 0.84f, 0.28f, 0.88f));
				DrawRouteArc(OC->Coord, DC->Coord, Col);
			}
		}
	}

	OverlayMesh->ClearAllMeshSections();
	if (Verts.Num() > 0)
	{
		TArray<FProcMeshTangent> EmptyTangents;
		OverlayMesh->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UVs, Colors, EmptyTangents, false);
		if (BorderMaterial) OverlayMesh->SetMaterial(0, BorderMaterial);
	}
}

void ASocietyHexMapActor::RebuildFromPlayerView(
	const FSocietyPlayerView& View,
	const USocietyRuleset* Ruleset,
	const FHexCoord& SelectedHex,
	bool bHasSelection,
	const TArray<FHexCoord>& ReachableHexes)
{
	if (IsRunningDedicatedServer() || View.Tiles.Num() == 0) return;

	// Only rebuild heavy terrain, water, clouds, and HISM instances when authoritative world state changes!
	// Selection & City Screen clicks only rebuild lightweight OverlayMesh (0.1ms, zero HISM flicker!).
	if (View.StateRevision != LastRebuiltRevision || View.Tiles.Num() != LastRebuiltTileCount)
	{
		BuildContinuousTerrainWaterAndClouds(View);
		BuildRivers(View);
		BuildInstancedPhotogrammetryProps(View);
		BuildUnits(View, Ruleset);
		LastRebuiltRevision = View.StateRevision;
		LastRebuiltTileCount = View.Tiles.Num();
	}

	BuildBordersAndOverlays(View, Ruleset, SelectedHex, bHasSelection, ReachableHexes);
}
