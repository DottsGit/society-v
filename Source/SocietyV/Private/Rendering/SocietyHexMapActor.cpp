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

	float Fbm2D(float X, float Y)
	{
		return ValueNoise2D(X, Y) * 0.62f
			+ ValueNoise2D(X * 2.13f + 13.7f, Y * 2.13f - 5.4f) * 0.28f
			+ ValueNoise2D(X * 4.31f - 7.1f, Y * 4.31f + 9.2f) * 0.10f;
	}

	float TileBaseHeight(const FPlayerViewTile& Tile)
	{
		if (Tile.Visibility == ETileVisibility::Unexplored)
		{
			return -10.0f;
		}
		switch (Tile.Elevation)
		{
		case EPlotElevation::Water:
			return (Tile.bIsLake || Tile.Terrain == ETerrainType::Coast) ? -18.0f : -52.0f;
		case EPlotElevation::Flat:
			return 12.0f;
		case EPlotElevation::Hill:
			return 58.0f;
		case EPlotElevation::Mountain:
			return 48.0f;
		default:
			return 12.0f;
		}
	}

	void TileBiomeWeights(const FPlayerViewTile& Tile, float& OutGrass, float& OutPlains, float& OutDesert, float& OutTundra)
	{
		OutGrass = OutPlains = OutDesert = OutTundra = 0.0f;
		if (Tile.Visibility == ETileVisibility::Unexplored)
		{
			OutPlains = 1.0f;
			return;
		}
		if (Tile.Elevation == EPlotElevation::Water)
		{
			OutDesert = 1.0f;
			return;
		}
		switch (Tile.Terrain)
		{
		case ETerrainType::Grassland: OutGrass = 1.0f; break;
		case ETerrainType::Plains:    OutPlains = 1.0f; break;
		case ETerrainType::Desert:    OutDesert = 1.0f; break;
		case ETerrainType::Tundra:    OutTundra = 1.0f; break;
		case ETerrainType::Snow:      OutTundra = 1.0f; break;
		default:                      OutGrass = 1.0f; break;
		}
		if (Tile.Feature == EFeatureType::Oasis)
		{
			OutGrass = 0.85f;
			OutDesert = 0.15f;
		}
	}

	const FIntVector BorderCubeDirs[6] = {
		FIntVector( 1,  0, -1),
		FIntVector( 1, -1,  0),
		FIntVector( 0, -1,  1),
		FIntVector(-1,  0,  1),
		FIntVector(-1,  1,  0),
		FIntVector( 0,  1, -1)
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
	FirTreeAHISM = MakeHISM(TEXT("FirTreeAHISM"), true);
	FirTreeBHISM = MakeHISM(TEXT("FirTreeBHISM"), true);
	PineTreeAHISM = MakeHISM(TEXT("PineTreeAHISM"), true);
	IslandTree1HISM = MakeHISM(TEXT("IslandTree1HISM"), true);
	IslandTree2HISM = MakeHISM(TEXT("IslandTree2HISM"), true);
	CityClassicalHISM = MakeHISM(TEXT("CityClassicalHISM"), true);
	FarmFieldsHISM = MakeHISM(TEXT("FarmFieldsHISM"), true);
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
	CloudMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SocietyCloudFog.M_SocietyCloudFog"));
	BorderMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SocietyBorder.M_SocietyBorder"));
	UnitTeamMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SocietyUnitTeam.M_SocietyUnitTeam"));

	if (TerrainMaterial) TerrainMesh->SetMaterial(0, TerrainMaterial);
	if (WaterMaterial) WaterMesh->SetMaterial(0, WaterMaterial);
	if (CloudMaterial) CloudMesh->SetMaterial(0, CloudMaterial);
	if (BorderMaterial) OverlayMesh->SetMaterial(0, BorderMaterial);

	auto LoadMesh = [](const TCHAR* Path) -> UStaticMesh*
	{
		return LoadObject<UStaticMesh>(nullptr, Path);
	};

	// 360-degree sculpted Alpine Mountain massif textured with 2K Poly Haven CliffRock & Snow + Photogrammetry cliff foothills
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Mountain_Peak_A.SM_Mountain_Peak_A")))
		MountainsideHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/Photogrammetry/namaqualand_cliff_01/namaqualand_cliff_01_2k/StaticMeshes/namaqualand_cliff_01_2k.namaqualand_cliff_01_2k")))
		CliffCragHISM->SetStaticMesh(M);

	// Real CC0 Photogrammetry Trees (disable Nanite on HISM so masked alpha leaf/needle cards render crisply!)
	auto SetupTreeHISM = [&](UHierarchicalInstancedStaticMeshComponent* Comp, const TCHAR* Path)
	{
		Comp->bDisallowNanite = true;
		if (UStaticMesh* M = LoadMesh(Path)) Comp->SetStaticMesh(M);
	};
	SetupTreeHISM(FirTreeAHISM, TEXT("/Game/Meshes/Photogrammetry/fir_tree_01/fir_tree_01_2k/StaticMeshes/fir_tree_01_a_LOD0.fir_tree_01_a_LOD0"));
	SetupTreeHISM(FirTreeBHISM, TEXT("/Game/Meshes/Photogrammetry/fir_tree_01/fir_tree_01_2k/StaticMeshes/fir_tree_01_b_LOD0.fir_tree_01_b_LOD0"));
	SetupTreeHISM(PineTreeAHISM, TEXT("/Game/Meshes/Photogrammetry/pine_tree_01/pine_tree_01_2k/StaticMeshes/pine_tree_01_a_LOD0.pine_tree_01_a_LOD0"));
	SetupTreeHISM(IslandTree1HISM, TEXT("/Game/Meshes/Photogrammetry/island_tree_01/island_tree_01_2k/StaticMeshes/island_tree_01_2k.island_tree_01_2k"));
	SetupTreeHISM(IslandTree2HISM, TEXT("/Game/Meshes/Photogrammetry/island_tree_02/island_tree_02_2k/StaticMeshes/island_tree_02_2k.island_tree_02_2k"));

	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_City_Classical.SM_City_Classical")))
		CityClassicalHISM->SetStaticMesh(M);
	if (UStaticMesh* M = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Imp_Farm_Fields.SM_Imp_Farm_Fields")))
		FarmFieldsHISM->SetStaticMesh(M);

	MeshWarriorSquad = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Unit_Warrior_Squad.SM_Unit_Warrior_Squad"));
	MeshArcherSquad = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Unit_Archer_Squad.SM_Unit_Archer_Squad"));
	MeshSettlerCaravan = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Unit_Settler_Caravan.SM_Unit_Settler_Caravan"));
	MeshWorkerSquad = LoadMesh(TEXT("/Game/Meshes/HighPoly/SM_Unit_Worker_Squad.SM_Unit_Worker_Squad"));
}

void ASocietyHexMapActor::EnsureDefaultLighting()
{
	UWorld* World = GetWorld();
	if (!World || IsRunningDedicatedServer())
	{
		return;
	}

	bool bHasDirLight = false;
	for (TActorIterator<ADirectionalLight> It(World); It; ++It)
	{
		bHasDirLight = true;
		break;
	}
	if (!bHasDirLight)
	{
		ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector(0, 0, 1000), FRotator(-44.0f, -36.0f, 0.0f));
		if (Sun && Sun->GetLightComponent())
		{
			Sun->GetLightComponent()->SetIntensity(9.0f);
			Sun->GetLightComponent()->SetLightColor(FLinearColor(1.0f, 0.94f, 0.84f));
		}
		ASkyLight* Sky = World->SpawnActor<ASkyLight>(FVector(0, 0, 500), FRotator::ZeroRotator);
		if (Sky && Sky->GetLightComponent())
		{
			Sky->GetLightComponent()->SetIntensity(1.25f);
		}
	}
}

float ASocietyHexMapActor::SampleTerrainHeight(float WorldX, float WorldY) const
{
	if (CachedHeights.Num() == 0 || GridCols < 2 || GridRows < 2)
	{
		return 12.0f;
	}
	const float GX = FMath::Clamp((WorldX - GridOriginX) / GridStep, 0.0f, static_cast<float>(GridCols - 1) - 0.001f);
	const float GY = FMath::Clamp((WorldY - GridOriginY) / GridStep, 0.0f, static_cast<float>(GridRows - 1) - 0.001f);

	const int32 X0 = FMath::FloorToInt(GX);
	const int32 Y0 = FMath::FloorToInt(GY);
	const float FX = GX - X0;
	const float FY = GY - Y0;

	const float H00 = CachedHeights[Y0 * GridCols + X0];
	const float H10 = CachedHeights[Y0 * GridCols + (X0 + 1)];
	const float H01 = CachedHeights[(Y0 + 1) * GridCols + X0];
	const float H11 = CachedHeights[(Y0 + 1) * GridCols + (X0 + 1)];

	return FMath::Lerp(FMath::Lerp(H00, H10, FX), FMath::Lerp(H01, H11, FX), FY);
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
	GridStep = HexRadius * 0.32f;
	GridCols = FMath::Clamp(FMath::CeilToInt((MapWorldW + HexRadius * 2.0f) / GridStep) + 1, 16, 420);
	GridRows = FMath::Clamp(FMath::CeilToInt((MapWorldH + HexRadius * 2.0f) / GridStep) + 1, 16, 300);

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

	// Continuous Painterly Civ V Cloud Canopy (floating smoothly over unexplored regions with soft feathered edges)
	TArray<FVector> CloudVerts, CloudNormals;
	TArray<FVector2D> CloudUV0;
	TArray<FLinearColor> CloudColors;
	CloudVerts.SetNumUninitialized(NumVerts);
	CloudNormals.Init(FVector::UpVector, NumVerts);
	CloudUV0.SetNumUninitialized(NumVerts);
	CloudColors.SetNumUninitialized(NumVerts);

	const float BlendRadius = HexRadius * 1.35f;

	for (int32 Row = 0; Row < GridRows; ++Row)
	{
		const float WY = GridOriginY + Row * GridStep;
		for (int32 Col = 0; Col < GridCols; ++Col)
		{
			const float WX = GridOriginX + Col * GridStep;
			const int32 VIdx = Row * GridCols + Col;

			const FHexCoord NearestHex = FHexCoord::FromWorldPosition(FVector(WX, WY, 0.0f), HexRadius);
			TArray<FHexCoord, TInlineAllocator<7>> SampleHexes;
			SampleHexes.Add(NearestHex);
			const FIntVector CenterCube = NearestHex.ToCube();
			for (int32 Dir = 0; Dir < 6; ++Dir)
			{
				SampleHexes.Add(FHexCoord::FromCube(CenterCube + BorderCubeDirs[Dir]));
			}

			float WeightSum = 0.0f;
			float BlendedZ = 0.0f;
			float WGrass = 0.0f, WPlains = 0.0f, WDesert = 0.0f, WTundra = 0.0f;
			float BlendedShroud = 0.0f;
			float BlendedUnexplored = 0.0f;
			float BlendedWaterDepth = 0.0f;
			float HillFactor = 0.0f;

			for (const FHexCoord& RawHex : SampleHexes)
			{
				const FVector HexWorld = RawHex.ToWorldPosition(HexRadius, 0.0f);
				const float Dist = FVector2D::Distance(FVector2D(WX, WY), FVector2D(HexWorld.X, HexWorld.Y));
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

				float BG, BP, BD, BT;
				TileBiomeWeights(*Tile, BG, BP, BD, BT);
				WGrass += BG * W;
				WPlains += BP * W;
				WDesert += BD * W;
				WTundra += BT * W;

				if (Tile->Visibility == ETileVisibility::Explored) BlendedShroud += W;
				if (Tile->Visibility == ETileVisibility::Unexplored) BlendedUnexplored += W;

				const float Depth = (Tile->Elevation == EPlotElevation::Water)
					? ((Tile->Terrain == ETerrainType::Ocean && !Tile->bIsLake) ? 1.0f : 0.22f)
					: 0.0f;
				BlendedWaterDepth += Depth * W;

				if (Tile->Elevation == EPlotElevation::Hill || Tile->Elevation == EPlotElevation::Mountain)
				{
					HillFactor += W;
				}
			}

			if (WeightSum > 1e-4f)
			{
				BlendedZ /= WeightSum;
				WGrass /= WeightSum;
				WPlains /= WeightSum;
				WDesert /= WeightSum;
				WTundra /= WeightSum;
				BlendedShroud /= WeightSum;
				BlendedUnexplored /= WeightSum;
				BlendedWaterDepth /= WeightSum;
				HillFactor /= WeightSum;
			}

			// Organic Civ V rolling hills & gentle plains micro-relief
			const float NoiseVal = Fbm2D(WX * 0.0082f, WY * 0.0082f) - 0.5f;
			const float RidgeNoise = Fbm2D(WX * 0.018f + 41.2f, WY * 0.018f - 17.8f) - 0.5f;
			if (BlendedZ > -4.0f)
			{
				BlendedZ += NoiseVal * (12.0f + HillFactor * 36.0f) + RidgeNoise * (HillFactor * 18.0f);
			}

			// Coastal sand beach blending near waterline
			if (BlendedZ > -14.0f && BlendedZ < 9.0f)
			{
				const float BeachT = FMath::Clamp(1.0f - FMath::Abs((BlendedZ - 1.5f) / 10.5f), 0.0f, 1.0f);
				WDesert += BeachT * 0.60f;
			}

			const float BiomeSum = FMath::Max(0.001f, WGrass + WPlains + WDesert + WTundra);
			WGrass /= BiomeSum;
			WPlains /= BiomeSum;
			WDesert /= BiomeSum;
			WTundra /= BiomeSum;

			CachedHeights[VIdx] = BlendedZ;
			TerrainVerts[VIdx] = FVector(WX, WY, BlendedZ);
			TerrainUV0[VIdx] = FVector2D(WX / (HexRadius * 3.0f), WY / (HexRadius * 3.0f));
			TerrainUV1[VIdx] = FVector2D(BlendedShroud, 0.0f);
			TerrainColors[VIdx] = FLinearColor(WGrass, WPlains, WDesert, WTundra);

			// White shoreline foam right where sculpted coastline meets Z = 0
			const float Foam = (BlendedZ < 2.0f && BlendedZ > -12.0f)
				? FMath::Clamp(1.0f - FMath::Abs(BlendedZ + 1.0f) / 7.5f, 0.0f, 1.0f) * 0.65f
				: 0.0f;
			WaterVerts[VIdx] = FVector(WX, WY, 0.0f);
			WaterUV0[VIdx] = FVector2D(WX / 400.0f, WY / 400.0f);
			WaterColors[VIdx] = FLinearColor(FMath::Clamp(BlendedWaterDepth, 0.0f, 1.0f), Foam, BlendedShroud, 1.0f);

			// Painterly Civ V Cumulus Cloud Blanket: smooth feathered cloud edge at explored frontier
			const float CloudWave = (Fbm2D(WX * 0.005f, WY * 0.005f) - 0.5f) * 24.0f;
			const float CloudAlpha = FMath::Clamp((BlendedUnexplored - 0.14f) / 0.52f, 0.0f, 1.0f);
			CloudVerts[VIdx] = FVector(WX, WY, 118.0f + CloudWave);
			CloudUV0[VIdx] = FVector2D(WX / 1400.0f, WY / 1400.0f);
			CloudColors[VIdx] = FLinearColor(1.0f, 1.0f, 1.0f, CloudAlpha * 0.96f);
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
	TerrainMesh->CreateMeshSection_LinearColor(
		0, TerrainVerts, Indices, TerrainNormals,
		TerrainUV0, TerrainUV1, EmptyUV, EmptyUV,
		TerrainColors, EmptyTangents, true);
	if (TerrainMaterial) TerrainMesh->SetMaterial(0, TerrainMaterial);

	WaterMesh->ClearAllMeshSections();
	WaterMesh->CreateMeshSection_LinearColor(
		0, WaterVerts, Indices, WaterNormals,
		WaterUV0, WaterColors, EmptyTangents, false);
	if (WaterMaterial) WaterMesh->SetMaterial(0, WaterMaterial);

	CloudMesh->ClearAllMeshSections();
	CloudMesh->CreateMeshSection_LinearColor(
		0, CloudVerts, Indices, CloudNormals,
		CloudUV0, CloudColors, EmptyTangents, false);
	if (CloudMaterial) CloudMesh->SetMaterial(0, CloudMaterial);
}

void ASocietyHexMapActor::BuildInstancedPhotogrammetryProps(const FSocietyPlayerView& View)
{
	MountainsideHISM->ClearInstances();
	CliffCragHISM->ClearInstances();
	FirTreeAHISM->ClearInstances();
	FirTreeBHISM->ClearInstances();
	PineTreeAHISM->ClearInstances();
	IslandTree1HISM->ClearInstances();
	IslandTree2HISM->ClearInstances();
	CityClassicalHISM->ClearInstances();
	FarmFieldsHISM->ClearInstances();

	for (const FPlayerViewTile& Tile : View.Tiles)
	{
		if (Tile.Visibility == ETileVisibility::Unexplored)
		{
			continue;
		}

		const FVector CenterXY = Tile.Coord.ToWorldPosition(HexRadius, 0.0f);
		const float TileSeed = static_cast<float>(Tile.Coord.X * 73 + Tile.Coord.Y * 139);
		const float RandYaw = Hash2D(static_cast<float>(Tile.Coord.X), static_cast<float>(Tile.Coord.Y)) * 360.0f;
		const float RandScale = 0.88f + Hash2D(static_cast<float>(Tile.Coord.Y) * 3.1f, static_cast<float>(Tile.Coord.X) * 1.7f) * 0.24f;
		const float SurfaceZ = SampleTerrainHeight(CenterXY.X, CenterXY.Y);

		// 1. 360-degree Alpine Mountain Massif (2K CliffRock + Snow) + Photogrammetry Foothill Crags
		if (Tile.Elevation == EPlotElevation::Mountain)
		{
			MountainsideHISM->AddInstance(FTransform(
				FRotator(0.0f, RandYaw, 0.0f),
				FVector(CenterXY.X, CenterXY.Y, SurfaceZ - 16.0f),
				FVector(1.12f * RandScale, 1.12f * RandScale, 1.18f * RandScale)));
			const float FlankAng = FMath::DegreesToRadians(RandYaw + 130.0f);
			const float FX = CenterXY.X + FMath::Cos(FlankAng) * 44.0f;
			const float FY = CenterXY.Y + FMath::Sin(FlankAng) * 44.0f;
			CliffCragHISM->AddInstance(FTransform(
				FRotator(0.0f, RandYaw + 115.0f, 0.0f),
				FVector(FX, FY, SampleTerrainHeight(FX, FY) - 18.0f),
				FVector(0.11f * RandScale, 0.11f * RandScale, 0.12f * RandScale)));
		}
		// 2. Dense Scattered Real Photogrammetry Forests & Jungles (alpha-masked leaf/needle cards!)
		else if (Tile.CityId == INDEX_NONE)
		{
			if (Tile.Feature == EFeatureType::Forest || Tile.Feature == EFeatureType::Jungle)
			{
				const bool bJungle = (Tile.Feature == EFeatureType::Jungle);
				const bool bConiferOnly = (!bJungle && (Tile.Terrain == ETerrainType::Tundra || Tile.Elevation == EPlotElevation::Hill));
				const int32 TreeCount = bJungle ? 14 : 13;

				for (int32 t = 0; t < TreeCount; ++t)
				{
					const float R1 = Hash2D(TileSeed + t * 11.3f, t * 7.1f);
					const float R2 = Hash2D(t * 5.9f, TileSeed + t * 17.7f);
					const float R3 = Hash2D(TileSeed + t * 3.7f, TileSeed * 0.5f + t);

					const float Ang = (static_cast<float>(t) / TreeCount) * TWO_PI + (R1 - 0.5f) * 0.55f;
					const float Dist = FMath::Sqrt(0.05f + R2 * 0.90f) * (HexRadius * 0.80f);
					const float TX = CenterXY.X + FMath::Cos(Ang) * Dist;
					const float TY = CenterXY.Y + FMath::Sin(Ang) * Dist;
					const float TZ = SampleTerrainHeight(TX, TY);
					if (TZ < 2.0f) continue;

					const float Yaw = R3 * 360.0f;
					const float Var = 0.82f + R1 * 0.42f;

					if (bJungle)
					{
						if ((t & 1) == 0)
							IslandTree1HISM->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), FVector(TX, TY, TZ - 2.0f), FVector(0.135f * Var)));
						else
							IslandTree2HISM->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), FVector(TX, TY, TZ - 2.0f), FVector(0.165f * Var)));
					}
					else if (bConiferOnly)
					{
						const int32 Choice = t % 3;
						const FTransform Xf(FRotator(0.0f, Yaw, 0.0f), FVector(TX, TY, TZ - 2.0f), FVector(0.036f * Var));
						if (Choice == 0) FirTreeAHISM->AddInstance(Xf);
						else if (Choice == 1) FirTreeBHISM->AddInstance(Xf);
						else PineTreeAHISM->AddInstance(Xf);
					}
					else
					{
						const int32 Choice = t % 4;
						if (Choice == 0)
							IslandTree1HISM->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), FVector(TX, TY, TZ - 2.0f), FVector(0.125f * Var)));
						else if (Choice == 1)
							IslandTree2HISM->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), FVector(TX, TY, TZ - 2.0f), FVector(0.155f * Var)));
						else if (Choice == 2)
							FirTreeAHISM->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), FVector(TX, TY, TZ - 2.0f), FVector(0.035f * Var)));
						else
							PineTreeAHISM->AddInstance(FTransform(FRotator(0.0f, Yaw, 0.0f), FVector(TX, TY, TZ - 2.0f), FVector(0.033f * Var)));
					}
				}
			}
			else if (Tile.ImprovementId == TEXT("IMP_FARM"))
			{
				FarmFieldsHISM->AddInstance(FTransform(
					FRotator(0.0f, RandYaw, 0.0f),
					FVector(CenterXY.X, CenterXY.Y, SurfaceZ + 1.0f),
					FVector(1.02f)));
			}
		}
	}

	// Cities (Classical stone/terracotta miniature diorama textured with 2K Poly Haven Byzantine stone & clay roof tiles)
	for (const FCityState& City : View.KnownCities)
	{
		const FVector CenterXY = City.Coord.ToWorldPosition(HexRadius, 0.0f);
		const float SurfaceZ = SampleTerrainHeight(CenterXY.X, CenterXY.Y);
		const float CityScale = FMath::Clamp(0.95f + City.Population * 0.04f, 0.95f, 1.35f);
		CityClassicalHISM->AddInstance(FTransform(
			FRotator(0.0f, City.CityId * 47.0f, 0.0f),
			FVector(CenterXY.X, CenterXY.Y, SurfaceZ - 2.0f),
			FVector(CityScale)));
	}
}

void ASocietyHexMapActor::BuildUnits(const FSocietyPlayerView& View, const USocietyRuleset* Ruleset)
{
	for (UStaticMeshComponent* Comp : UnitMeshComponents)
	{
		if (Comp) Comp->SetVisibility(false);
	}

	auto ResolveTeamColor = [&](int32 PlayerId) -> FLinearColor
	{
		if (Ruleset && PlayerId >= 0)
		{
			const TArray<FName> CivIds = Ruleset->GetOrderedCivilizationIds();
			if (CivIds.Num() > 0)
			{
				if (const FCivilizationDef* Civ = Ruleset->FindCivilization(CivIds[PlayerId % CivIds.Num()]))
				{
					return Civ->PrimaryColor;
				}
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
			else if (Def->CombatClass == EUnitCombatClass::Archery || Def->CombatClass == EUnitCombatClass::MountedRanged)
				MeshToUse = MeshArcherSquad;
		}
		if (!MeshToUse) continue;

		UStaticMeshComponent* Comp = nullptr;
		if (UnitMeshComponents.IsValidIndex(PoolIndex))
		{
			Comp = UnitMeshComponents[PoolIndex];
		}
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

		if (UnitTeamMaterial && Comp->GetNumMaterials() > 1)
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(UnitTeamMaterial, Comp);
			MID->SetVectorParameterValue(TEXT("TeamColor"), ResolveTeamColor(Unit.OwnerPlayerId));
			Comp->SetMaterial(1, MID);
		}

		const FVector HexPos = Unit.Coord.ToWorldPosition(HexRadius, 0.0f);
		const FVector Offset = bCivilian ? FVector(-14.0f, -12.0f, 0.0f) : FVector(12.0f, 10.0f, 0.0f);
		const float PosX = HexPos.X + Offset.X;
		const float PosY = HexPos.Y + Offset.Y;
		const float Z = FMath::Max(0.0f, SampleTerrainHeight(PosX, PosY));
		Comp->SetWorldLocationAndRotation(FVector(PosX, PosY, Z + 1.0f), FRotator(0.0f, Unit.UnitId * 53.0f, 0.0f));
		Comp->SetWorldScale3D(FVector(1.30f));
	}
}

void ASocietyHexMapActor::BuildBordersAndOverlays(
	const FSocietyPlayerView& View,
	const USocietyRuleset* Ruleset,
	const FHexCoord& SelectedHex,
	bool bHasSelection,
	const TArray<FHexCoord>& ReachableHexes)
{
	TArray<FVector> Verts;
	TArray<int32> Tris;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;

	auto AddTerrainRibbon = [&](const FVector2D& A2D, const FVector2D& B2D, float HalfWidth, float ZBias, const FLinearColor& Color)
	{
		const FVector2D Dir = (B2D - A2D).GetSafeNormal();
		const FVector2D Perp(-Dir.Y, Dir.X);
		const int32 Steps = 3;
		for (int32 s = 0; s < Steps; ++s)
		{
			const float T0 = static_cast<float>(s) / Steps;
			const float T1 = static_cast<float>(s + 1) / Steps;
			const FVector2D P0 = FMath::Lerp(A2D, B2D, T0);
			const FVector2D P1 = FMath::Lerp(A2D, B2D, T1);

			const FVector2D Q0 = P0 - Perp * HalfWidth;
			const FVector2D Q1 = P0 + Perp * HalfWidth;
			const FVector2D Q2 = P1 + Perp * HalfWidth;
			const FVector2D Q3 = P1 - Perp * HalfWidth;

			auto Lift = [&](const FVector2D& P) -> FVector
			{
				return FVector(P.X, P.Y, FMath::Max(0.0f, SampleTerrainHeight(P.X, P.Y)) + ZBias);
			};

			const int32 Base = Verts.Num();
			Verts.Add(Lift(Q0)); Verts.Add(Lift(Q1)); Verts.Add(Lift(Q2)); Verts.Add(Lift(Q3));
			for (int32 k = 0; k < 4; ++k)
			{
				Normals.Add(FVector::UpVector);
				UVs.Add(FVector2D(0.0f, 0.0f));
				Colors.Add(Color);
			}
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
		OutPrimary = FLinearColor(0.85f, 0.70f, 0.22f, 0.92f);
		OutSecondary = FLinearColor(0.95f, 0.92f, 0.80f, 0.92f);
		if (Ruleset && PlayerId >= 0)
		{
			const TArray<FName> CivIds = Ruleset->GetOrderedCivilizationIds();
			if (CivIds.Num() > 0)
			{
				if (const FCivilizationDef* Civ = Ruleset->FindCivilization(CivIds[PlayerId % CivIds.Num()]))
				{
					OutPrimary = Civ->PrimaryColor; OutPrimary.A = 0.92f;
					OutSecondary = Civ->SecondaryColor; OutSecondary.A = 0.88f;
				}
			}
		}
	};

	const TSet<FHexCoord> ReachableSet(ReachableHexes);
	const FLinearColor SubtleGridColor(0.10f, 0.09f, 0.06f, 0.22f);
	const FLinearColor ReachableColor(0.18f, 0.80f, 0.98f, 0.82f);
	const FLinearColor SelectGold(1.0f, 0.84f, 0.22f, 0.95f);

	const FIntVector EdgeNeighborCube[6] = {
		FIntVector( 1,  0, -1),
		FIntVector( 0,  1, -1),
		FIntVector(-1,  1,  0),
		FIntVector(-1,  0,  1),
		FIntVector( 0, -1,  1),
		FIntVector( 1, -1,  0)
	};

	for (const FPlayerViewTile& Tile : View.Tiles)
	{
		if (Tile.Visibility == ETileVisibility::Unexplored) continue;

		const FVector Center = Tile.Coord.ToWorldPosition(HexRadius, 0.0f);
		FVector2D Outer[6], Inner[6];
		HexCorners2D(Center, HexRadius * 0.99f, Outer);
		HexCorners2D(Center, HexRadius * 0.88f, Inner);

		if (bShowHexGrid)
		{
			for (int32 e = 0; e < 3; ++e)
			{
				AddTerrainRibbon(Outer[e], Outer[(e + 1) % 6], 1.1f, 3.0f, SubtleGridColor);
			}
		}

		if (Tile.OwnerPlayerId != INDEX_NONE)
		{
			FLinearColor Prim, Sec;
			ResolveCivColors(Tile.OwnerPlayerId, Prim, Sec);
			const FIntVector Cube = Tile.Coord.ToCube();
			for (int32 e = 0; e < 6; ++e)
			{
				FHexCoord Nb = FHexCoord::FromCube(Cube + EdgeNeighborCube[e]);
				if (View.bWrapX) Nb = Nb.WrapX(View.MapWidth);
				const FPlayerViewTile* NbTile = View.GetTile(Nb);
				if (!NbTile || NbTile->OwnerPlayerId != Tile.OwnerPlayerId)
				{
					const int32 Nxt = (e + 1) % 6;
					AddTerrainRibbon(Outer[e], Outer[Nxt], 4.8f, 5.0f, Prim);
					AddTerrainRibbon(Inner[e], Inner[Nxt], 2.4f, 5.2f, Sec);
				}
			}
		}

		if (ReachableSet.Contains(Tile.Coord))
		{
			const FIntVector Cube = Tile.Coord.ToCube();
			for (int32 e = 0; e < 6; ++e)
			{
				FHexCoord Nb = FHexCoord::FromCube(Cube + EdgeNeighborCube[e]);
				if (View.bWrapX) Nb = Nb.WrapX(View.MapWidth);
				if (!ReachableSet.Contains(Nb))
				{
					AddTerrainRibbon(Inner[e], Inner[(e + 1) % 6], 4.0f, 6.5f, ReachableColor);
				}
			}
		}

		if (bHasSelection && Tile.Coord == SelectedHex)
		{
			for (int32 e = 0; e < 6; ++e)
			{
				AddTerrainRibbon(Inner[e], Inner[(e + 1) % 6], 5.2f, 8.0f, SelectGold);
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
	if (IsRunningDedicatedServer() || View.Tiles.Num() == 0)
	{
		return;
	}

	BuildContinuousTerrainWaterAndClouds(View);
	BuildInstancedPhotogrammetryProps(View);
	BuildUnits(View, Ruleset);
	BuildBordersAndOverlays(View, Ruleset, SelectedHex, bHasSelection, ReachableHexes);
}
