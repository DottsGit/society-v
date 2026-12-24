#include "Rendering/SocietyHexMapActor.h"
#include "Ruleset/SocietyRuleset.h"
#include "ProceduralMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"

namespace
{
	struct FMeshBuilder
	{
		TArray<FVector> Vertices;
		TArray<int32> Triangles;
		TArray<FVector> Normals;
		TArray<FVector2D> UVs;
		TArray<FLinearColor> Colors;

		void AddTri(const FVector& A, const FVector& B, const FVector& C, const FLinearColor& Color)
		{
			const FVector N = FVector::CrossProduct(C - A, B - A).GetSafeNormal();
			const int32 Base = Vertices.Num();
			Vertices.Add(A);
			Vertices.Add(B);
			Vertices.Add(C);
			Normals.Add(N);
			Normals.Add(N);
			Normals.Add(N);
			UVs.Add(FVector2D(0.0f, 0.0f));
			UVs.Add(FVector2D(1.0f, 0.0f));
			UVs.Add(FVector2D(0.5f, 1.0f));
			Colors.Add(Color);
			Colors.Add(Color);
			Colors.Add(Color);
			Triangles.Add(Base);
			Triangles.Add(Base + 1);
			Triangles.Add(Base + 2);
		}

		void AddQuad(const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FLinearColor& Color)
		{
			AddTri(A, B, C, Color);
			AddTri(A, C, D, Color);
		}

		void AddBeveledHexPrism(const FVector& Center, float OuterRadius, float BottomZ, float TopZ, const FLinearColor& TopColor, const FLinearColor& SideColor)
		{
			const float InnerRadius = OuterRadius * 0.94f;
			FVector OuterPts[6];
			FVector InnerPts[6];
			FVector BottomPts[6];

			for (int32 i = 0; i < 6; ++i)
			{
				const float AngleRad = FMath::DegreesToRadians(60.0f * i - 30.0f);
				const float CosA = FMath::Cos(AngleRad);
				const float SinA = FMath::Sin(AngleRad);
				OuterPts[i] = FVector(Center.X + OuterRadius * CosA, Center.Y + OuterRadius * SinA, TopZ - 3.0f);
				InnerPts[i] = FVector(Center.X + InnerRadius * CosA, Center.Y + InnerRadius * SinA, TopZ);
				BottomPts[i] = FVector(Center.X + OuterRadius * CosA, Center.Y + OuterRadius * SinA, BottomZ);
			}

			const FVector TopCenter(Center.X, Center.Y, TopZ);
			for (int32 i = 0; i < 6; ++i)
			{
				const int32 Next = (i + 1) % 6;
				// Flat top cap
				AddTri(TopCenter, InnerPts[i], InnerPts[Next], TopColor);
				// Subtle bevel rim for crisp hex readability under Lumen lighting
				AddQuad(InnerPts[i], OuterPts[i], OuterPts[Next], InnerPts[Next], TopColor * 0.90f);
				// Vertical side wall
				AddQuad(OuterPts[i], BottomPts[i], BottomPts[Next], OuterPts[Next], SideColor);
			}
		}

		void AddPyramid(const FVector& BaseCenter, float Radius, float Height, const FLinearColor& BaseColor, const FLinearColor& PeakColor)
		{
			const FVector Peak = BaseCenter + FVector(0.0f, 0.0f, Height);
			FVector Ring[6];
			for (int32 i = 0; i < 6; ++i)
			{
				const float Ang = FMath::DegreesToRadians(60.0f * i);
				Ring[i] = BaseCenter + FVector(FMath::Cos(Ang) * Radius, FMath::Sin(Ang) * Radius, 0.0f);
			}
			for (int32 i = 0; i < 6; ++i)
			{
				const int32 Next = (i + 1) % 6;
				AddTri(Ring[i], Ring[Next], Peak, (i % 2 == 0) ? PeakColor : BaseColor);
			}
		}

		void AddBox(const FVector& BaseCenter, float HalfX, float HalfY, float Height, const FLinearColor& Color)
		{
			const FVector B0 = BaseCenter + FVector(-HalfX, -HalfY, 0.0f);
			const FVector B1 = BaseCenter + FVector( HalfX, -HalfY, 0.0f);
			const FVector B2 = BaseCenter + FVector( HalfX,  HalfY, 0.0f);
			const FVector B3 = BaseCenter + FVector(-HalfX,  HalfY, 0.0f);
			const FVector T0 = B0 + FVector(0.0f, 0.0f, Height);
			const FVector T1 = B1 + FVector(0.0f, 0.0f, Height);
			const FVector T2 = B2 + FVector(0.0f, 0.0f, Height);
			const FVector T3 = B3 + FVector(0.0f, 0.0f, Height);

			AddQuad(T0, T1, T2, T3, Color);
			AddQuad(B0, B1, T1, T0, Color * 0.85f);
			AddQuad(B1, B2, T2, T1, Color * 0.78f);
			AddQuad(B2, B3, T3, T2, Color * 0.85f);
			AddQuad(B3, B0, T0, T3, Color * 0.78f);
		}

		void AddHexRing(const FVector& Center, float InnerR, float OuterR, float Z, const FLinearColor& Color)
		{
			FVector In[6], Out[6];
			for (int32 i = 0; i < 6; ++i)
			{
				const float Ang = FMath::DegreesToRadians(60.0f * i - 30.0f);
				const float C = FMath::Cos(Ang);
				const float S = FMath::Sin(Ang);
				In[i] = FVector(Center.X + InnerR * C, Center.Y + InnerR * S, Z);
				Out[i] = FVector(Center.X + OuterR * C, Center.Y + OuterR * S, Z);
			}
			for (int32 i = 0; i < 6; ++i)
			{
				const int32 Next = (i + 1) % 6;
				AddQuad(In[i], Out[i], Out[Next], In[Next], Color);
			}
		}

		void CommitTo(UProceduralMeshComponent* Comp, int32 SectionIndex, bool bEnableCollision)
		{
			Comp->ClearMeshSection(SectionIndex);
			if (Vertices.Num() > 0)
			{
				TArray<FProcMeshTangent> EmptyTangents;
				Comp->CreateMeshSection_LinearColor(SectionIndex, Vertices, Triangles, Normals, UVs, Colors, EmptyTangents, bEnableCollision);
			}
		}
	};
}

ASocietyHexMapActor::ASocietyHexMapActor()
{
	PrimaryActorTick.bCanEverTick = false;

	TerrainMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("TerrainMesh"));
	RootComponent = TerrainMesh;
	TerrainMesh->SetCastShadow(true);

	OverlayMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("OverlayMesh"));
	OverlayMesh->SetupAttachment(RootComponent);
	OverlayMesh->SetCastShadow(false);

	EntitiesMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("EntitiesMesh"));
	EntitiesMesh->SetupAttachment(RootComponent);
	EntitiesMesh->SetCastShadow(true);
}

void ASocietyHexMapActor::BeginPlay()
{
	Super::BeginPlay();

	// Load built-in vertex-color material so procedural colors render cleanly under Lumen
	VertexColorMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineDebugMaterials/VertexColorMaterial.VertexColorMaterial"));
	if (!VertexColorMaterial)
	{
		VertexColorMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
	if (VertexColorMaterial)
	{
		TerrainMesh->SetMaterial(0, VertexColorMaterial);
		OverlayMesh->SetMaterial(0, VertexColorMaterial);
		EntitiesMesh->SetMaterial(0, VertexColorMaterial);
	}

	EnsureDefaultLighting();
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
		// Warm Civ V golden-hour directional sunlight + ambient sky bounce
		ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-48.0f, -35.0f, 0.0f));
		if (Sun && Sun->GetLightComponent())
		{
			Sun->GetLightComponent()->SetIntensity(6.5f);
			Sun->GetLightComponent()->SetLightColor(FLinearColor(1.0f, 0.96f, 0.88f));
		}
		ASkyLight* Sky = World->SpawnActor<ASkyLight>(FVector::ZeroVector, FRotator::ZeroRotator);
		if (Sky && Sky->GetLightComponent())
		{
			Sky->GetLightComponent()->SetIntensity(1.2f);
		}
	}
}

float ASocietyHexMapActor::GetTileSurfaceZ(const FPlayerViewTile& Tile)
{
	if (Tile.Visibility == ETileVisibility::Unexplored)
	{
		return 35.0f; // Elevated Civ V cloud cover layer
	}
	switch (Tile.Elevation)
	{
	case EPlotElevation::Water:    return -10.0f;
	case EPlotElevation::Flat:     return 8.0f;
	case EPlotElevation::Hill:     return 34.0f;
	case EPlotElevation::Mountain: return 36.0f;
	default:                       return 8.0f;
	}
}

FLinearColor ASocietyHexMapActor::GetTileColor(const FPlayerViewTile& Tile) const
{
	if (Tile.Visibility == ETileVisibility::Unexplored)
	{
		return FLinearColor(0.82f, 0.80f, 0.74f); // Warm Civ V parchment cloud fog
	}

	FLinearColor Base(0.24f, 0.48f, 0.18f);
	if (Tile.Elevation == EPlotElevation::Water)
	{
		if (Tile.bIsLake)
		{
			Base = FLinearColor(0.14f, 0.46f, 0.62f);
		}
		else if (Tile.Terrain == ETerrainType::Coast)
		{
			Base = FLinearColor(0.10f, 0.36f, 0.56f);
		}
		else
		{
			Base = FLinearColor(0.04f, 0.14f, 0.34f);
		}
	}
	else
	{
		switch (Tile.Terrain)
		{
		case ETerrainType::Grassland: Base = FLinearColor(0.22f, 0.46f, 0.16f); break;
		case ETerrainType::Plains:    Base = FLinearColor(0.52f, 0.48f, 0.24f); break;
		case ETerrainType::Desert:    Base = FLinearColor(0.76f, 0.64f, 0.38f); break;
		case ETerrainType::Tundra:    Base = FLinearColor(0.42f, 0.46f, 0.42f); break;
		case ETerrainType::Snow:      Base = FLinearColor(0.86f, 0.90f, 0.93f); break;
		default: break;
		}
		if (Tile.Elevation == EPlotElevation::Hill)
		{
			Base = FLinearColor::LerpUsingHSV(Base, FLinearColor(0.38f, 0.34f, 0.25f), 0.25f);
		}
		else if (Tile.Elevation == EPlotElevation::Mountain)
		{
			Base = FLinearColor(0.34f, 0.33f, 0.32f);
		}
		if (Tile.Feature == EFeatureType::Oasis)
		{
			Base = FLinearColor(0.18f, 0.56f, 0.46f);
		}
		else if (Tile.Feature == EFeatureType::Marsh)
		{
			Base = FLinearColor(0.20f, 0.34f, 0.22f);
		}
	}

	// Explored (shroud) desaturation & sepia dimming faithful to Civ V
	if (Tile.Visibility == ETileVisibility::Explored)
	{
		const float Lum = Base.R * 0.299f + Base.G * 0.587f + Base.B * 0.114f;
		Base = FLinearColor(Lum * 0.55f + 0.08f, Lum * 0.50f + 0.06f, Lum * 0.42f + 0.04f);
	}
	return Base;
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

	FMeshBuilder TerrainBuilder;
	FMeshBuilder OverlayBuilder;
	FMeshBuilder EntitiesBuilder;

	auto ResolvePlayerColor = [&](int32 PlayerId) -> FLinearColor
	{
		if (Ruleset && PlayerId >= 0)
		{
			const TArray<FName> CivIds = Ruleset->GetOrderedCivilizationIds();
			if (CivIds.IsValidIndex(PlayerId % FMath::Max(1, CivIds.Num())))
			{
				if (const FCivilizationDef* Civ = Ruleset->FindCivilization(CivIds[PlayerId % CivIds.Num()]))
				{
					return Civ->PrimaryColor;
				}
			}
		}
		return FLinearColor(0.85f, 0.70f, 0.20f);
	};

	const TSet<FHexCoord> ReachableSet(ReachableHexes);

	// 1. Hex terrain, hills, mountains, forests, borders, and highlights
	for (const FPlayerViewTile& Tile : View.Tiles)
	{
		const float TopZ = GetTileSurfaceZ(Tile);
		const FVector Center = Tile.Coord.ToWorldPosition(HexRadius, 0.0f);
		const FLinearColor TileColor = GetTileColor(Tile);
		const FLinearColor SideColor = TileColor * 0.55f;

		TerrainBuilder.AddBeveledHexPrism(Center, HexRadius * 0.99f, -30.0f, TopZ, TileColor, SideColor);

		if (Tile.Visibility != ETileVisibility::Unexplored)
		{
			// Sculpted alpine mountain peak with snow cap
			if (Tile.Elevation == EPlotElevation::Mountain)
			{
				const FLinearColor Rock = (Tile.Visibility == ETileVisibility::Visible) ? FLinearColor(0.36f, 0.34f, 0.33f) : FLinearColor(0.22f, 0.20f, 0.19f);
				const FLinearColor Snow = (Tile.Visibility == ETileVisibility::Visible) ? FLinearColor(0.92f, 0.94f, 0.96f) : FLinearColor(0.52f, 0.50f, 0.48f);
				TerrainBuilder.AddPyramid(FVector(Center.X, Center.Y, TopZ), HexRadius * 0.72f, 95.0f, Rock, Snow);
			}
			// Multi-tree forest / jungle cluster
			else if (Tile.Feature == EFeatureType::Forest || Tile.Feature == EFeatureType::Jungle)
			{
				const bool bJungle = (Tile.Feature == EFeatureType::Jungle);
				FLinearColor Foliage = bJungle ? FLinearColor(0.08f, 0.34f, 0.12f) : FLinearColor(0.11f, 0.28f, 0.11f);
				if (Tile.Visibility == ETileVisibility::Explored) Foliage *= 0.5f;
				const FVector Offsets[3] = { FVector(-26.0f, -18.0f, 0.0f), FVector(28.0f, -12.0f, 0.0f), FVector(2.0f, 26.0f, 0.0f) };
				for (const FVector& Off : Offsets)
				{
					TerrainBuilder.AddPyramid(FVector(Center.X + Off.X, Center.Y + Off.Y, TopZ), 22.0f, 44.0f, Foliage * 0.8f, Foliage * 1.15f);
				}
			}

			// Cultural territory border ring
			if (Tile.OwnerPlayerId != INDEX_NONE)
			{
				const FLinearColor BorderColor = ResolvePlayerColor(Tile.OwnerPlayerId);
				OverlayBuilder.AddHexRing(Center, HexRadius * 0.84f, HexRadius * 0.94f, TopZ + 2.5f, BorderColor);
			}

			// Reachable movement highlight
			if (ReachableSet.Contains(Tile.Coord))
			{
				OverlayBuilder.AddHexRing(Center, HexRadius * 0.70f, HexRadius * 0.82f, TopZ + 4.0f, FLinearColor(0.20f, 0.78f, 0.95f));
			}
		}

		// Selected hex gold highlight
		if (bHasSelection && Tile.Coord == SelectedHex)
		{
			OverlayBuilder.AddHexRing(Center, HexRadius * 0.76f, HexRadius * 0.90f, TopZ + 6.0f, FLinearColor(1.0f, 0.85f, 0.20f));
		}
	}

	// 2. Cities (ancient stone keep + central citadel tower)
	for (const FCityState& City : View.KnownCities)
	{
		const FPlayerViewTile* Tile = View.GetTile(City.Coord);
		const float Z = Tile ? GetTileSurfaceZ(*Tile) : 8.0f;
		const FVector Center = City.Coord.ToWorldPosition(HexRadius, Z);
		const FLinearColor CivColor = ResolvePlayerColor(City.OwnerPlayerId);
		const FLinearColor Stone(0.76f, 0.72f, 0.64f);

		EntitiesBuilder.AddBox(Center, 44.0f, 44.0f, 26.0f, Stone);
		EntitiesBuilder.AddBox(Center + FVector(0.0f, 0.0f, 26.0f), 24.0f, 24.0f, 34.0f, CivColor);
		EntitiesBuilder.AddPyramid(Center + FVector(0.0f, 0.0f, 60.0f), 26.0f, 22.0f, CivColor * 0.8f, FLinearColor(0.92f, 0.78f, 0.24f));
	}

	// 3. Visible Units (distinct military vs civilian miniature silhouettes)
	for (const FUnitState& Unit : View.VisibleUnits)
	{
		const FPlayerViewTile* Tile = View.GetTile(Unit.Coord);
		const float Z = Tile ? GetTileSurfaceZ(*Tile) : 8.0f;
		const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(Unit.UnitDefId) : nullptr;
		const bool bCivilian = Def && (Def->CombatClass == EUnitCombatClass::Civilian);
		const FVector Offset = bCivilian ? FVector(-22.0f, -14.0f, 0.0f) : FVector(18.0f, 12.0f, 0.0f);
		const FVector Center = Unit.Coord.ToWorldPosition(HexRadius, Z) + Offset;
		const FLinearColor CivColor = ResolvePlayerColor(Unit.OwnerPlayerId);

		// Base plinth + figure silhouette
		EntitiesBuilder.AddBox(Center, 18.0f, 18.0f, 8.0f, CivColor * 0.65f);
		if (bCivilian)
		{
			// Settler / Worker covered-wagon silhouette
			EntitiesBuilder.AddBox(Center + FVector(0.0f, 0.0f, 8.0f), 14.0f, 10.0f, 20.0f, FLinearColor(0.92f, 0.88f, 0.78f));
			EntitiesBuilder.AddPyramid(Center + FVector(0.0f, 0.0f, 28.0f), 14.0f, 12.0f, CivColor, CivColor * 1.2f);
		}
		else
		{
			// Military unit banner + formation block
			EntitiesBuilder.AddBox(Center + FVector(0.0f, 0.0f, 8.0f), 12.0f, 12.0f, 30.0f, CivColor);
			EntitiesBuilder.AddPyramid(Center + FVector(0.0f, 0.0f, 38.0f), 13.0f, 16.0f, FLinearColor(0.88f, 0.84f, 0.72f), FLinearColor(1.0f, 0.90f, 0.35f));
		}
	}

	TerrainBuilder.CommitTo(TerrainMesh, 0, true);
	OverlayBuilder.CommitTo(OverlayMesh, 0, false);
	EntitiesBuilder.CommitTo(EntitiesMesh, 0, false);
}
