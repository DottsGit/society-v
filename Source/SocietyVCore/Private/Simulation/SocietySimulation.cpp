#include "Simulation/SocietySimulation.h"
#include "SocietyVCoreModule.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	int32 ComputeCivVCombatDamage(int32 AttackerStr100, int32 DefenderStr100, float RandomFactor)
	{
		const double Att = FMath::Max(100.0, static_cast<double>(AttackerStr100));
		const double Def = FMath::Max(100.0, static_cast<double>(DefenderStr100));
		const double Ratio = Att / Def;
		// Faithful Civ V exponential combat formula: 30 * e^((R - 1)/2) * Rand[0.8..1.2]
		const double Raw = 30.0 * FMath::Exp((Ratio - 1.0) * 0.5) * static_cast<double>(RandomFactor);
		return FMath::Clamp(FMath::RoundToInt(Raw), 1, 100);
	}

	int32 FoodNeededForNextPop(int32 CurrentPop, EGameSpeed Speed = EGameSpeed::Quick)
	{
		// Exact BNW growth curve: floor((15 + 8*(n-1) + (n-1)^1.5) * SpeedMult)
		const double N = static_cast<double>(FMath::Max(1, CurrentPop) - 1);
		const double Base = 15.0 + 8.0 * N + FMath::Pow(N, 1.5);
		const double Mult = (Speed == EGameSpeed::Quick) ? 0.67 : ((Speed == EGameSpeed::Epic) ? 1.5 : ((Speed == EGameSpeed::Marathon) ? 3.0 : 1.0));
		return FMath::Max(10, FMath::FloorToInt(Base * Mult));
	}

	int32 CultureNeededForBorder(int32 CurrentTileCount, EGameSpeed Speed = EGameSpeed::Quick)
	{
		const double Extra = static_cast<double>(FMath::Max(0, CurrentTileCount - 7));
		const double Base = 20.0 + FMath::Pow(10.0 * Extra, 1.1);
		const double Mult = (Speed == EGameSpeed::Quick) ? 0.67 : 1.0;
		return FMath::Max(10, FMath::RoundToInt(Base * Mult));
	}

	FName SpecialistTypeToName(ESpecialistType T)
	{
		switch (T)
		{
		case ESpecialistType::Scientist: return TEXT("Scientist");
		case ESpecialistType::Engineer:  return TEXT("Engineer");
		case ESpecialistType::Merchant:  return TEXT("Merchant");
		case ESpecialistType::Writer:    return TEXT("Writer");
		case ESpecialistType::Artist:    return TEXT("Artist");
		case ESpecialistType::Musician:  return TEXT("Musician");
		default: return NAME_None;
		}
	}

	FName SpecialistNameToGreatPersonUnit(FName SpecName)
	{
		if (SpecName == TEXT("Scientist")) return TEXT("UNIT_GREAT_SCIENTIST");
		if (SpecName == TEXT("Engineer"))  return TEXT("UNIT_GREAT_ENGINEER");
		if (SpecName == TEXT("Merchant"))  return TEXT("UNIT_GREAT_MERCHANT");
		if (SpecName == TEXT("Writer"))    return TEXT("UNIT_GREAT_WRITER");
		if (SpecName == TEXT("Artist"))    return TEXT("UNIT_GREAT_ARTIST");
		if (SpecName == TEXT("Musician"))  return TEXT("UNIT_GREAT_MUSICIAN");
		return TEXT("UNIT_GREAT_SCIENTIST");
	}
}

void USocietySimulation::InitializeMatch(USocietyRuleset* InRuleset, const FMatchInitConfig& Config)
{
	Ruleset = InRuleset;
	if (!Ruleset)
	{
		Ruleset = NewObject<USocietyRuleset>(this);
		Ruleset->LoadBuiltInFallback();
	}

	World = FSocietyWorldState();
	World.MatchSeed = static_cast<uint64>(Config.Seed);
	World.Rng.Seed(World.MatchSeed);
	World.Options = Config.Options;
	World.MapWidth = FMath::Clamp(Config.MapWidth, 16, 160);
	World.MapHeight = FMath::Clamp(Config.MapHeight, 12, 100);
	World.bWrapX = Config.bWrapX;
	World.CurrentTurn = 1;
	World.ActiveSequentialPlayerId = 0;
	World.StateRevision = 1;

	GenerateLekmap(Config);
	ClassifyLakesAndFreshWater();
	GenerateRivers();
	PlaceResources();
	PlaceRuinsAndBarbarianCamps();
	SpawnStartingPlayers(Config);
	SpawnCityStates(Config);
	RecomputeVisibility(INDEX_NONE);
	for (int32 P = 0; P < World.Players.Num(); ++P) CheckCityStateMeetings(P);

	UE_LOG(LogSocietyVCore, Log, TEXT("Initialized match: %dx%d map, %d players, Seed=%llu, Ruleset=%s"),
		World.MapWidth, World.MapHeight, World.Players.Num(), World.MatchSeed, *Ruleset->GetRulesetVersion());
}

void USocietySimulation::GenerateLekmap(const FMatchInitConfig& Config)
{
	const int32 NumTiles = World.MapWidth * World.MapHeight;
	World.Tiles.SetNum(NumTiles);

	// Deterministic multi-octave continent noise centered away from polar edges (Lekmap v6.3 style)
	TArray<float> ElevationField;
	ElevationField.SetNumZeroed(NumTiles);

	// Seed 4-6 continental centers for balanced landmasses
	const int32 NumCenters = FMath::Clamp(FMath::Max(3, Config.NumPlayers / 2 + 1), 3, 8);
	TArray<FVector2D> Centers;
	for (int32 i = 0; i < NumCenters; ++i)
	{
		const float CX = (static_cast<float>(i) + 0.35f + World.Rng.NextFloat01() * 0.3f) / static_cast<float>(NumCenters);
		const float CY = 0.24f + World.Rng.NextFloat01() * 0.52f;
		Centers.Add(FVector2D(CX * World.MapWidth, CY * World.MapHeight));
	}

	// Deterministic value noise grid
	const float Phase1 = World.Rng.NextFloat01() * 100.0f;
	const float Phase2 = World.Rng.NextFloat01() * 100.0f;

	for (int32 Y = 0; Y < World.MapHeight; ++Y)
	{
		const float PolarNorm = FMath::Abs((static_cast<float>(Y) / static_cast<float>(World.MapHeight - 1)) * 2.0f - 1.0f);
		for (int32 X = 0; X < World.MapWidth; ++X)
		{
			const int32 Idx = Y * World.MapWidth + X;
			FTileState& Tile = World.Tiles[Idx];
			Tile.Coord = FHexCoord(X, Y);

			// Distance to nearest continent center (wrapped in X)
			float BestInfluence = 0.0f;
			for (const FVector2D& C : Centers)
			{
				float DX = FMath::Abs(static_cast<float>(X) - C.X);
				if (World.bWrapX)
				{
					DX = FMath::Min(DX, static_cast<float>(World.MapWidth) - DX);
				}
				const float DY = static_cast<float>(Y) - C.Y;
				const float Dist = FMath::Sqrt(DX * DX * 0.7f + DY * DY * 1.15f);
				const float Radius = static_cast<float>(FMath::Min(World.MapWidth, World.MapHeight)) * 0.34f;
				const float Inf = FMath::Clamp(1.0f - Dist / Radius, 0.0f, 1.0f);
				BestInfluence = FMath::Max(BestInfluence, Inf);
			}

			const float AngleX = (static_cast<float>(X) / static_cast<float>(World.MapWidth)) * TWO_PI;
			const float AngleY = (static_cast<float>(Y) / static_cast<float>(World.MapHeight)) * PI;
			const float Wave1 = 0.18f * FMath::Sin(AngleX * 3.0f + Phase1) * FMath::Cos(AngleY * 3.0f + Phase2);
			const float Wave2 = 0.12f * FMath::Sin(AngleX * 7.0f - Phase2) * FMath::Sin(AngleY * 5.0f + Phase1);
			const float Jitter = (World.Rng.NextFloat01() - 0.5f) * 0.18f;

			float Height = BestInfluence + Wave1 + Wave2 + Jitter;
			// Keep top and bottom rows ocean/ice margins like Lekmap
			if (Y == 0 || Y == World.MapHeight - 1)
			{
				Height = 0.0f;
			}
			else if (PolarNorm > 0.88f)
			{
				Height -= 0.35f;
			}

			ElevationField[Idx] = Height;
		}
	}

	// Assign elevation & climate biome
	for (int32 Y = 0; Y < World.MapHeight; ++Y)
	{
		const float Latitude = FMath::Abs((static_cast<float>(Y) / static_cast<float>(World.MapHeight - 1)) * 2.0f - 1.0f);
		for (int32 X = 0; X < World.MapWidth; ++X)
		{
			const int32 Idx = Y * World.MapWidth + X;
			FTileState& Tile = World.Tiles[Idx];
			const float H = ElevationField[Idx];

			if (H < 0.36f)
			{
				Tile.Elevation = EPlotElevation::Water;
				Tile.Terrain = ETerrainType::Ocean;
				continue;
			}

			// Land elevation
			if (H > 0.84f)
			{
				Tile.Elevation = EPlotElevation::Mountain;
			}
			else if (H > 0.64f)
			{
				Tile.Elevation = EPlotElevation::Hill;
			}
			else
			{
				Tile.Elevation = EPlotElevation::Flat;
			}

			// Latitude + moisture biome
			const float Moisture = World.Rng.NextFloat01();
			if (Latitude > 0.82f)
			{
				Tile.Terrain = ETerrainType::Snow;
			}
			else if (Latitude > 0.66f)
			{
				Tile.Terrain = ETerrainType::Tundra;
			}
			else if (Latitude < 0.24f && Moisture < 0.38f)
			{
				Tile.Terrain = ETerrainType::Desert;
			}
			else if (Moisture < 0.54f)
			{
				Tile.Terrain = ETerrainType::Plains;
			}
			else
			{
				Tile.Terrain = ETerrainType::Grassland;
			}

			// Features on non-mountain land
			if (Tile.Elevation != EPlotElevation::Mountain)
			{
				const float FeatRoll = World.Rng.NextFloat01();
				if (Tile.Terrain == ETerrainType::Grassland || Tile.Terrain == ETerrainType::Plains)
				{
					if (Latitude < 0.28f && FeatRoll < 0.28f)
					{
						Tile.Feature = EFeatureType::Jungle;
					}
					else if (FeatRoll < 0.26f)
					{
						Tile.Feature = EFeatureType::Forest;
					}
					else if (Tile.Terrain == ETerrainType::Grassland && Tile.Elevation == EPlotElevation::Flat && FeatRoll > 0.94f)
					{
						Tile.Feature = EFeatureType::Marsh;
					}
				}
				else if (Tile.Terrain == ETerrainType::Tundra && FeatRoll < 0.22f)
				{
					Tile.Feature = EFeatureType::Forest;
				}
				else if (Tile.Terrain == ETerrainType::Desert && Tile.Elevation == EPlotElevation::Flat && FeatRoll > 0.95f)
				{
					Tile.Feature = EFeatureType::Oasis;
					Tile.bHasFreshWater = true;
				}
			}
		}
	}

	// Mark coastal tiles (water adjacent to land) & enforce Lekmap v6.3 "No Coastal Mountains"
	for (int32 i = 0; i < NumTiles; ++i)
	{
		FTileState& Tile = World.Tiles[i];
		const TArray<FHexCoord> Neighbors = Tile.Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX);
		if (Tile.IsWater())
		{
			for (const FHexCoord& N : Neighbors)
			{
				if (const FTileState* NT = World.GetTile(N))
				{
					if (!NT->IsWater())
					{
						Tile.Terrain = ETerrainType::Coast;
						break;
					}
				}
			}
		}
		else if (Tile.IsMountain() && World.Options.bRemoveCoastalMountains)
		{
			for (const FHexCoord& N : Neighbors)
			{
				if (const FTileState* NT = World.GetTile(N))
				{
					if (NT->IsWater())
					{
						Tile.Elevation = EPlotElevation::Hill;
						break;
					}
				}
			}
		}
	}
}

void USocietySimulation::ClassifyLakesAndFreshWater()
{
	// Lekmod rule: water bodies of <= 5 tiles are Lakes (3 Food, Fresh Water); >= 6 tiles are Inland Seas / Ocean.
	const int32 NumTiles = World.Tiles.Num();
	TArray<bool> Visited;
	Visited.SetNumZeroed(NumTiles);

	const int32 MaxLake = Ruleset ? Ruleset->GetMaxLakeTiles() : 5;

	for (int32 i = 0; i < NumTiles; ++i)
	{
		if (Visited[i] || !World.Tiles[i].IsWater())
		{
			continue;
		}

		TArray<int32> Component;
		TArray<int32> Queue;
		Queue.Add(i);
		Visited[i] = true;

		int32 Head = 0;
		while (Head < Queue.Num())
		{
			const int32 Cur = Queue[Head++];
			Component.Add(Cur);
			const TArray<FHexCoord> Neighbors = World.Tiles[Cur].Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX);
			for (const FHexCoord& N : Neighbors)
			{
				const int32 NIdx = World.GetTileIndex(N);
				if (NIdx != INDEX_NONE && !Visited[NIdx] && World.Tiles[NIdx].IsWater())
				{
					Visited[NIdx] = true;
					Queue.Add(NIdx);
				}
			}
		}

		const bool bIsLake = Component.Num() <= MaxLake;
		for (int32 TileIdx : Component)
		{
			World.Tiles[TileIdx].bIsLake = bIsLake;
			if (bIsLake)
			{
				World.Tiles[TileIdx].Terrain = ETerrainType::Coast;
				World.Tiles[TileIdx].bHasFreshWater = true;
				for (const FHexCoord& N : World.Tiles[TileIdx].Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
				{
					if (FTileState* NT = World.GetTile(N))
					{
						if (!NT->IsWater())
						{
							NT->bHasFreshWater = true;
						}
					}
				}
			}
		}
	}
}

void USocietySimulation::GenerateRivers()
{
	// Canonical edge neighbor directions matching SocietyHexMapActor::EdgeNeighborCube[0..5]
	// Edge e of tile T connects Corner[e] -> Corner[(e+1)%6] (angles 60*i - 30 deg).
	static const FIntVector EdgeCubeDirs[6] = {
		FIntVector( 1,  0, -1), FIntVector( 0,  1, -1), FIntVector(-1,  1,  0),
		FIntVector(-1,  0,  1), FIntVector( 0, -1,  1), FIntVector( 1, -1,  0)
	};

	auto StepCube = [&](const FHexCoord& C, int32 Dir, FHexCoord& OutNb) -> bool
	{
		OutNb = FHexCoord::FromCube(C.ToCube() + EdgeCubeDirs[Dir]);
		if (OutNb.Y < 1 || OutNb.Y >= World.MapHeight - 1) return false;
		if (World.bWrapX) OutNb = OutNb.WrapX(World.MapWidth);
		else if (OutNb.X < 0 || OutNb.X >= World.MapWidth) return false;
		return true;
	};

	auto MarkRiverEdge = [&](const FHexCoord& TCoord, int32 EdgeDir)
	{
		if (FTileState* T = World.GetTile(TCoord))
		{
			T->RiverEdgeMask |= (1u << EdgeDir);
			T->bHasFreshWater = true;
		}
		FHexCoord Nb;
		if (StepCube(TCoord, EdgeDir, Nb))
		{
			if (FTileState* NT = World.GetTile(Nb))
			{
				NT->RiverEdgeMask |= (1u << ((EdgeDir + 3) % 6));
				NT->bHasFreshWater = true;
			}
		}
	};

	auto HexCorner2D = [](const FHexCoord& Hex, int32 CornerIdx) -> FVector2D
	{
		const FVector C = Hex.ToWorldPosition(100.0f, 0.0f);
		const float A = FMath::DegreesToRadians(60.0f * ((CornerIdx % 6 + 6) % 6) - 30.0f);
		return FVector2D(C.X + 100.0f * FMath::Cos(A), C.Y + 100.0f * FMath::Sin(A));
	};

	auto VertexKey = [](const FVector2D& P) -> FIntPoint
	{
		return FIntPoint(FMath::RoundToInt(P.X * 0.25f), FMath::RoundToInt(P.Y * 0.25f));
	};

	// Precompute exact undirected hex-corner adjacency graph across all land-land edges!
	// Each edge stores the two adjacent hexes + the local edge index on HexA, plus both endpoint corners.
	struct FGraphEdge
	{
		FHexCoord HexA;
		FHexCoord HexB;
		int32 EdgeOnA;
		FVector2D P0;
		FVector2D P1;
		FIntPoint K0;
		FIntPoint K1;
	};
	TArray<FGraphEdge> AllLandEdges;
	TMap<FIntPoint, TArray<int32>> VertexToEdges;
	TSet<FIntPoint> WaterVertices;

	for (const FTileState& T : World.Tiles)
	{
		if (T.IsWater())
		{
			for (int32 c = 0; c < 6; ++c) WaterVertices.Add(VertexKey(HexCorner2D(T.Coord, c)));
			continue;
		}
		for (int32 e = 0; e < 3; ++e) // Edges 0,1,2 cover every unique undirected interior edge once!
		{
			FHexCoord Nb;
			if (!StepCube(T.Coord, e, Nb)) continue;
			const FTileState* NT = World.GetTile(Nb);
			if (!NT || NT->IsWater()) continue;
			const FVector2D P0 = HexCorner2D(T.Coord, e);
			const FVector2D P1 = HexCorner2D(T.Coord, e + 1);
			const FIntPoint K0 = VertexKey(P0);
			const FIntPoint K1 = VertexKey(P1);
			const int32 EIdx = AllLandEdges.Add({ T.Coord, Nb, e, P0, P1, K0, K1 });
			VertexToEdges.FindOrAdd(K0).Add(EIdx);
			VertexToEdges.FindOrAdd(K1).Add(EIdx);
		}
	}

	TArray<int32> HighlandStarts;
	for (int32 i = 0; i < World.Tiles.Num(); ++i)
	{
		const FTileState& T = World.Tiles[i];
		if (!T.IsWater() && (T.IsMountain() || T.IsHill()) && T.Coord.Y >= 3 && T.Coord.Y < World.MapHeight - 3)
		{
			bool bTouchesWater = false;
			for (const FHexCoord& N : T.Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
			{
				if (const FTileState* NT = World.GetTile(N)) { if (NT->IsWater()) { bTouchesWater = true; break; } }
			}
			if (!bTouchesWater) HighlandStarts.Add(i);
		}
	}
	if (HighlandStarts.Num() < 8)
	{
		for (int32 i = 0; i < World.Tiles.Num(); ++i)
		{
			const FTileState& T = World.Tiles[i];
			if (!T.IsWater() && T.Coord.Y >= 3 && T.Coord.Y < World.MapHeight - 3) HighlandStarts.Add(i);
		}
	}

	// Authentic Civ V river density: 4-7 graceful forward-flowing rivers that NEVER loop,
	// NEVER surround any hex (<= 2 river edges per hex), and NEVER start/end within 2 hexes of each other!
	const int32 DesiredRivers = FMath::Clamp((World.MapWidth * World.MapHeight) / 240, 4, 8);
	TArray<FHexCoord> CommittedRiverTiles;
	int32 CommittedCount = 0;

	for (int32 Attempt = 0; Attempt < DesiredRivers * 24 && CommittedCount < DesiredRivers && HighlandStarts.Num() > 0; ++Attempt)
	{
		const FHexCoord StartCoord = World.Tiles[HighlandStarts[World.Rng.NextRange(0, HighlandStarts.Num() - 1)]].Coord;

		bool bTooClose = false;
		for (const FHexCoord& Existing : CommittedRiverTiles)
		{
			if (FHexCoord::WrappedDistance(StartCoord, Existing, World.MapWidth, World.bWrapX) < 4)
			{
				bTooClose = true;
				break;
			}
		}
		if (bTooClose) continue;

		// Primary downhill/coastward heading toward nearest ocean/coast
		FVector2D GoalDir(1.0f, 0.0f);
		int32 BestWaterDist = 9999;
		const FVector StartW = StartCoord.ToWorldPosition(100.0f, 0.0f);
		for (const FTileState& WT : World.Tiles)
		{
			if (!WT.IsWater()) continue;
			const int32 D = FHexCoord::WrappedDistance(StartCoord, WT.Coord, World.MapWidth, World.bWrapX);
			if (D >= 2 && D < BestWaterDist)
			{
				BestWaterDist = D;
				const FVector WW = WT.Coord.ToWorldPosition(100.0f, 0.0f);
				const FVector2D Delta(WW.X - StartW.X, WW.Y - StartW.Y);
				if (!Delta.IsNearlyZero()) GoalDir = Delta.GetSafeNormal();
			}
		}

		// Start from a valid inland corner on StartCoord
		FVector2D CurP = HexCorner2D(StartCoord, World.Rng.NextRange(0, 5));
		FIntPoint CurK = VertexKey(CurP);
		if (WaterVertices.Contains(CurK)) continue;

		TSet<FIntPoint> VisitedVerts;
		TSet<int32> VisitedEdgeIds;
		TMap<FHexCoord, int32> HexEdgeCounts;
		TArray<int32> PendingEdgeIds;
		FVector2D FlowDir = GoalDir;
		VisitedVerts.Add(CurK);

		for (int32 Step = 0; Step < 20; ++Step)
		{
			const TArray<int32>* Inc = VertexToEdges.Find(CurK);
			if (!Inc || Inc->Num() == 0) break;

			int32 BestEdgeId = INDEX_NONE;
			float BestScore = -1e9f;
			FVector2D BestNextP = CurP;
			FIntPoint BestNextK = CurK;

			for (int32 EId : *Inc)
			{
				if (VisitedEdgeIds.Contains(EId)) continue;
				const FGraphEdge& E = AllLandEdges[EId];
				const bool bFrom0 = (E.K0 == CurK);
				const FVector2D NextP = bFrom0 ? E.P1 : E.P0;
				const FIntPoint NextK = bFrom0 ? E.K1 : E.K0;
				if (VisitedVerts.Contains(NextK)) continue;

				// Strictly prevent any river from wrapping > 2 edges around any single hex!
				if (HexEdgeCounts.FindRef(E.HexA) >= 2 || HexEdgeCounts.FindRef(E.HexB) >= 2) continue;

				const FVector2D StepVec = (NextP - CurP).GetSafeNormal();
				const float FwdDot = FVector2D::DotProduct(StepVec, FlowDir);
				const float GoalDot = FVector2D::DotProduct(StepVec, GoalDir);
				// Never turn backward or curl into a loop!
				if (Step > 0 && (FwdDot < 0.05f || GoalDot < -0.25f)) continue;

				float Sc = GoalDot * 70.0f + FwdDot * 60.0f + World.Rng.NextFloat01() * 26.0f;
				if (const FTileState* TA = World.GetTile(E.HexA))
				{
					if (TA->Elevation == EPlotElevation::Flat) Sc += 14.0f;
					if (TA->IsMountain()) Sc -= 40.0f;
				}
				if (const FTileState* TB = World.GetTile(E.HexB))
				{
					if (TB->Elevation == EPlotElevation::Flat) Sc += 14.0f;
					if (TB->IsMountain()) Sc -= 40.0f;
				}
				if (WaterVertices.Contains(NextK) && Step >= 3) Sc += 45.0f; // Empty cleanly into coast/lake!

				if (Sc > BestScore)
				{
					BestScore = Sc;
					BestEdgeId = EId;
					BestNextP = NextP;
					BestNextK = NextK;
				}
			}

			if (BestEdgeId == INDEX_NONE) break;
			const FGraphEdge& Picked = AllLandEdges[BestEdgeId];
			const FVector2D StepVec = (BestNextP - CurP).GetSafeNormal();
			FlowDir = (FlowDir * 0.60f + StepVec * 0.40f).GetSafeNormal();

			PendingEdgeIds.Add(BestEdgeId);
			VisitedEdgeIds.Add(BestEdgeId);
			VisitedVerts.Add(BestNextK);
			++HexEdgeCounts.FindOrAdd(Picked.HexA);
			++HexEdgeCounts.FindOrAdd(Picked.HexB);

			CurP = BestNextP;
			CurK = BestNextK;
			if (WaterVertices.Contains(CurK)) break; // Reached Coast/Ocean/Lake!
		}

		// Commit only genuine flowing rivers (>= 4 edges long, and start/end separated by >= 3 hexes!)
		if (PendingEdgeIds.Num() >= 4)
		{
			const FHexCoord FirstHex = AllLandEdges[PendingEdgeIds[0]].HexA;
			const FHexCoord LastHex  = AllLandEdges[PendingEdgeIds.Last()].HexA;
			if (FHexCoord::WrappedDistance(FirstHex, LastHex, World.MapWidth, World.bWrapX) >= 3)
			{
				for (int32 EId : PendingEdgeIds)
				{
					const FGraphEdge& E = AllLandEdges[EId];
					MarkRiverEdge(E.HexA, E.EdgeOnA);
					CommittedRiverTiles.AddUnique(E.HexA);
					CommittedRiverTiles.AddUnique(E.HexB);
				}
				++CommittedCount;
			}
		}
	}
}

void USocietySimulation::PlaceRuinsAndBarbarianCamps()
{
	TArray<int32> ValidLand;
	for (int32 i = 0; i < World.Tiles.Num(); ++i)
	{
		const FTileState& T = World.Tiles[i];
		if (!T.IsWater() && !T.IsMountain() && T.Feature != EFeatureType::Oasis && T.Coord.Y >= 2 && T.Coord.Y < World.MapHeight - 2)
		{
			ValidLand.Add(i);
		}
	}
	const int32 NumRuins = FMath::Clamp(ValidLand.Num() / 36, 8, 28);
	const int32 NumCamps = FMath::Clamp(ValidLand.Num() / 55, 6, 20);

	for (int32 i = 0; i < NumRuins && ValidLand.Num() > 0; ++i)
	{
		const int32 Pick = World.Rng.NextRange(0, ValidLand.Num() - 1);
		World.Tiles[ValidLand[Pick]].bHasAncientRuin = true;
		ValidLand.RemoveAtSwap(Pick);
	}
	for (int32 i = 0; i < NumCamps && ValidLand.Num() > 0; ++i)
	{
		const int32 Pick = World.Rng.NextRange(0, ValidLand.Num() - 1);
		World.Tiles[ValidLand[Pick]].bHasBarbarianCamp = true;
		ValidLand.RemoveAtSwap(Pick);
	}
}

FString USocietySimulation::FormatCalendarYear(int32 TurnNumber, EGameSpeed Speed)
{
	const int32 StepYears = (Speed == EGameSpeed::Quick) ? 60 : 40;
	const int32 Year = -4000 + (FMath::Max(1, TurnNumber) - 1) * StepYears;
	return (Year < 0) ? FString::Printf(TEXT("%d BC"), -Year) : FString::Printf(TEXT("%d AD"), Year);
}

void USocietySimulation::PushNotification(int32 PlayerId, const FString& Text)
{
	if (!World.Players.IsValidIndex(PlayerId)) return;
	TArray<FString>& Notes = World.Players[PlayerId].RecentNotifications;
	Notes.Add(Text);
	if (Notes.Num() > 6)
	{
		Notes.RemoveAt(0);
	}
}

void USocietySimulation::PlaceResources()
{
	if (!Ruleset || Ruleset->GetAllResources().Num() == 0)
	{
		return;
	}

	TArray<FName> LandBonus, LandLuxury, LandStrategic, WaterResources;
	for (const TPair<FName, FResourceDef>& Pair : Ruleset->GetAllResources())
	{
		if (Pair.Value.bWaterOnly)
		{
			WaterResources.Add(Pair.Key);
		}
		else if (Pair.Value.Category == EResourceCategory::Bonus)
		{
			LandBonus.Add(Pair.Key);
		}
		else if (Pair.Value.Category == EResourceCategory::Luxury)
		{
			LandLuxury.Add(Pair.Key);
		}
		else if (Pair.Value.Category == EResourceCategory::Strategic)
		{
			LandStrategic.Add(Pair.Key);
		}
	}

	for (FTileState& Tile : World.Tiles)
	{
		if (Tile.IsMountain() || Tile.Feature == EFeatureType::Oasis)
		{
			continue;
		}
		const float Roll = World.Rng.NextFloat01();
		if (Tile.IsWater())
		{
			if (Tile.Terrain == ETerrainType::Coast && !Tile.bIsLake && WaterResources.Num() > 0 && Roll < 0.08f)
			{
				Tile.ResourceId = WaterResources[World.Rng.NextRange(0, WaterResources.Num() - 1)];
			}
		}
		else
		{
			if (Roll < 0.045f && LandStrategic.Num() > 0)
			{
				Tile.ResourceId = LandStrategic[World.Rng.NextRange(0, LandStrategic.Num() - 1)];
			}
			else if (Roll < 0.11f && LandLuxury.Num() > 0)
			{
				Tile.ResourceId = LandLuxury[World.Rng.NextRange(0, LandLuxury.Num() - 1)];
			}
			else if (Roll < 0.20f && LandBonus.Num() > 0)
			{
				Tile.ResourceId = LandBonus[World.Rng.NextRange(0, LandBonus.Num() - 1)];
			}
		}
	}
}

void USocietySimulation::SpawnStartingPlayers(const FMatchInitConfig& Config)
{
	const int32 NumPlayers = FMath::Clamp(Config.NumPlayers, 1, 24);
	World.Players.SetNum(NumPlayers);
	World.VisibilityMatrix.Init(ETileVisibility::Unexplored, NumPlayers * World.Tiles.Num());

	const TArray<FName> AvailableCivs = Ruleset->GetOrderedCivilizationIds();

	// Gather viable fertile land spawn candidates
	TArray<FHexCoord> Candidates;
	for (const FTileState& Tile : World.Tiles)
	{
		if (!Tile.IsWater() && !Tile.IsMountain() && Tile.Terrain != ETerrainType::Snow && Tile.Feature != EFeatureType::Oasis)
		{
			if (Tile.Coord.Y >= 3 && Tile.Coord.Y < World.MapHeight - 3)
			{
				Candidates.Add(Tile.Coord);
			}
		}
	}

	TArray<FHexCoord> ChosenStarts;
	for (int32 P = 0; P < NumPlayers; ++P)
	{
		FPlayerStateSim& Player = World.Players[P];
		Player.PlayerId = P;
		Player.DisplayName = Config.PlayerNames.IsValidIndex(P)
			? Config.PlayerNames[P]
			: FString::Printf(TEXT("Player %d"), P + 1);

		if (Config.PlayerCivs.IsValidIndex(P) && !Config.PlayerCivs[P].IsNone())
		{
			Player.CivilizationId = Config.PlayerCivs[P];
		}
		else if (AvailableCivs.Num() > 0)
		{
			Player.CivilizationId = AvailableCivs[P % AvailableCivs.Num()];
		}

		// Everyone starts with Agriculture (+ Civ bonus starting tech like Huns -> Animal Husbandry)
		Player.UnlockedTechs.Add(TEXT("TECH_AGRICULTURE"));
		if (const FCivilizationDef* PCiv = Ruleset->FindCivilization(Player.CivilizationId))
		{
			if (!PCiv->StartingTech.IsNone()) Player.UnlockedTechs.AddUnique(PCiv->StartingTech);
			Player.Happiness += PCiv->ExtraHappiness;
		}
		Player.MaxTradeRoutes = ComputeMaxTradeRoutes(Player);
		Player.NextPolicyCultureCost = ComputeNextPolicyCost(Player);

		// Pick fertile Civ V start (river valley / continental basin with >=4 land neighbors, hills, forests, away from poles)
		FHexCoord BestStart(World.MapWidth / 2, World.MapHeight / 2);
		int32 BestScore = -999999;
		for (int32 Sample = 0; Sample < 220 && Candidates.Num() > 0; ++Sample)
		{
			const FHexCoord Cand = Candidates[World.Rng.NextRange(0, Candidates.Num() - 1)];
			const FTileState* CandTile = World.GetTile(Cand);
			if (!CandTile) continue;

			int32 LandRing1 = 0, HillsRing1 = 0, ForestRing1 = 0, WaterRing1 = 0, MountainRing2 = 0, RiverRing1 = 0;
			for (const FHexCoord& N : Cand.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
			{
				if (const FTileState* NT = World.GetTile(N))
				{
					if (NT->IsWater()) ++WaterRing1;
					else if (!NT->IsMountain())
					{
						++LandRing1;
						if (NT->IsHill()) ++HillsRing1;
						if (NT->Feature == EFeatureType::Forest || NT->Feature == EFeatureType::Jungle) ++ForestRing1;
						if (NT->RiverEdgeMask != 0) ++RiverRing1;
					}
				}
			}
			for (const FHexCoord& R2 : Cand.GetSpiral(2, World.MapWidth, World.MapHeight, World.bWrapX))
			{
				if (const FTileState* RT = World.GetTile(R2))
				{
					if (RT->IsMountain()) ++MountainRing2;
				}
			}

			int32 MinDist = 9999;
			for (const FHexCoord& Existing : ChosenStarts)
			{
				MinDist = FMath::Min(MinDist, FHexCoord::WrappedDistance(Cand, Existing, World.MapWidth, World.bWrapX));
			}
			const FYieldBundle Yld = EvaluateTileYield(*CandTile, P);

			int32 Score = (ChosenStarts.Num() == 0 ? 120 : MinDist * 22) + Yld.TotalScore() * 2;
			Score += LandRing1 * 32; // Strongly favor continental land over 1-tile rock islands!
			if (LandRing1 < 4) Score -= 400;
			if (CandTile->bHasFreshWater || CandTile->RiverEdgeMask != 0 || RiverRing1 > 0) Score += 48;
			if (HillsRing1 >= 1 && HillsRing1 <= 3) Score += 28;
			if (ForestRing1 >= 1 && ForestRing1 <= 3) Score += 24;
			if (WaterRing1 == 1 || WaterRing1 == 2) Score += 26; // Scenic coastal bay without being an island!
			if (MountainRing2 >= 1) Score += 18;
			if (CandTile->Terrain == ETerrainType::Grassland || CandTile->Terrain == ETerrainType::Plains) Score += 20;
			if (Cand.Y >= 5 && Cand.Y < World.MapHeight - 5) Score += 18;

			if (Score > BestScore)
			{
				BestScore = Score;
				BestStart = Cand;
			}
		}
		ChosenStarts.Add(BestStart);

		// Spawn starting Settler + Warrior (standard Civ V start)
		SpawnUnit(P, TEXT("UNIT_SETTLER"), BestStart);
		bool bSpawnedWarrior = false;
		for (const FHexCoord& N : BestStart.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
		{
			if (const FTileState* NT = World.GetTile(N))
			{
				if (!NT->IsWater() && !NT->IsMountain() && NT->MilitaryUnitId == INDEX_NONE)
				{
					SpawnUnit(P, TEXT("UNIT_WARRIOR"), N);
					bSpawnedWarrior = true;
					break;
				}
			}
		}
		if (!bSpawnedWarrior)
		{
			SpawnUnit(P, TEXT("UNIT_WARRIOR"), BestStart);
		}
	}
}

int32 USocietySimulation::SpawnUnit(int32 PlayerId, FName UnitDefId, const FHexCoord& Coord)
{
	if (!World.Players.IsValidIndex(PlayerId) || !Ruleset)
	{
		return INDEX_NONE;
	}
	const FUnitDef* Def = Ruleset->FindUnit(UnitDefId);
	if (!Def)
	{
		Def = Ruleset->ResolveUnitForCiv(UnitDefId, World.Players[PlayerId].CivilizationId);
	}
	if (!Def)
	{
		return INDEX_NONE;
	}
	FTileState* Tile = World.GetTile(Coord);
	if (!Tile)
	{
		return INDEX_NONE;
	}

	const bool bIsCivilian = (Def->CombatClass == EUnitCombatClass::Civilian);
	if (bIsCivilian && Tile->CivilianUnitId != INDEX_NONE)
	{
		return INDEX_NONE;
	}
	if (!bIsCivilian && Tile->MilitaryUnitId != INDEX_NONE)
	{
		return INDEX_NONE;
	}

	FUnitState NewUnit;
	NewUnit.UnitId = World.NextUnitId++;
	NewUnit.OwnerPlayerId = PlayerId;
	NewUnit.UnitDefId = Def->Id;
	NewUnit.Coord = Tile->Coord;
	NewUnit.Health = 100;
	const int32 Denom = Ruleset->GetMovementDenominator();
	NewUnit.MaxMoves60 = Def->MaxMoves * Denom;
	NewUnit.MovesRemaining60 = NewUnit.MaxMoves60;

	World.Units.Add(NewUnit.UnitId, NewUnit);
	if (bIsCivilian)
	{
		Tile->CivilianUnitId = NewUnit.UnitId;
	}
	else
	{
		Tile->MilitaryUnitId = NewUnit.UnitId;
	}
	return NewUnit.UnitId;
}

bool USocietySimulation::HasLineOfSight(const FHexCoord& From, const FHexCoord& To, int32 SightRange) const
{
	const int32 Dist = FHexCoord::WrappedDistance(From, To, World.MapWidth, World.bWrapX);
	if (Dist > SightRange)
	{
		return false;
	}
	if (Dist <= 1)
	{
		return true;
	}

	const FTileState* FromTile = World.GetTile(From);
	const FTileState* ToTile = World.GetTile(To);
	if (!FromTile || !ToTile)
	{
		return false;
	}

	const int32 ObserverHeight = FromTile->IsHill() ? 2 : (FromTile->IsWater() ? 0 : 1);
	const int32 TargetHeight = ToTile->IsMountain() ? 3 : (ToTile->IsHill() ? 2 : 1);

	const TArray<FHexCoord> Line = FHexCoord::GetLine(From, To, World.MapWidth, World.bWrapX);
	for (int32 i = 1; i < Line.Num() - 1; ++i)
	{
		const FTileState* Mid = World.GetTile(Line[i]);
		if (!Mid)
		{
			continue;
		}
		if (Mid->IsMountain())
		{
			return false;
		}
		const bool bDenseCover = (Mid->Feature == EFeatureType::Forest || Mid->Feature == EFeatureType::Jungle);
		const int32 BlockerHeight = (Mid->IsHill() ? 2 : 1) + (bDenseCover ? 1 : 0);
		if (BlockerHeight >= ObserverHeight && BlockerHeight >= TargetHeight)
		{
			return false;
		}
	}
	return true;
}

void USocietySimulation::RecomputeVisibility(int32 SpecificPlayerId)
{
	const int32 NumTiles = World.Tiles.Num();
	const int32 StartP = (SpecificPlayerId == INDEX_NONE) ? 0 : SpecificPlayerId;
	const int32 EndP = (SpecificPlayerId == INDEX_NONE) ? World.Players.Num() - 1 : SpecificPlayerId;

	for (int32 P = StartP; P <= EndP; ++P)
	{
		if (!World.Players.IsValidIndex(P))
		{
			continue;
		}

		// Demote previously Visible tiles to Explored
		for (int32 T = 0; T < NumTiles; ++T)
		{
			if (World.GetVisibility(P, T) == ETileVisibility::Visible)
			{
				World.SetVisibility(P, T, ETileVisibility::Explored);
			}
		}

		auto RevealFrom = [&](const FHexCoord& Origin, int32 BaseSight)
		{
			const FTileState* OriginTile = World.GetTile(Origin);
			const int32 EffectiveSight = BaseSight + ((OriginTile && OriginTile->IsHill()) ? 1 : 0);
			const TArray<FHexCoord> Candidates = Origin.GetSpiral(EffectiveSight, World.MapWidth, World.MapHeight, World.bWrapX);
			for (const FHexCoord& Hex : Candidates)
			{
				if (HasLineOfSight(Origin, Hex, EffectiveSight))
				{
					const int32 Idx = World.GetTileIndex(Hex);
					if (Idx != INDEX_NONE)
					{
						World.SetVisibility(P, Idx, ETileVisibility::Visible);
					}
				}
			}
		};

		// Reveal around units (+ Civ extra sight like America +1!)
		const FCivilizationDef* PCivSight = Ruleset ? Ruleset->FindCivilization(World.Players[P].CivilizationId) : nullptr;
		const int32 CivSightBonus = PCivSight ? PCivSight->ExtraSight : 0;
		for (const TPair<int32, FUnitState>& Pair : World.Units)
		{
			if (Pair.Value.OwnerPlayerId == P)
			{
				const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(Pair.Value.UnitDefId) : nullptr;
				RevealFrom(Pair.Value.Coord, (Def ? Def->SightRange : 2) + CivSightBonus);
			}
		}

		// Reveal around cities & owned territory
		for (const TPair<int32, FCityState>& Pair : World.Cities)
		{
			if (Pair.Value.OwnerPlayerId == P)
			{
				RevealFrom(Pair.Value.Coord, 2);
			}
		}
		for (int32 T = 0; T < NumTiles; ++T)
		{
			if (World.Tiles[T].OwnerPlayerId == P)
			{
				World.SetVisibility(P, T, ETileVisibility::Visible);
				for (const FHexCoord& N : World.Tiles[T].Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
				{
					const int32 NIdx = World.GetTileIndex(N);
					if (NIdx != INDEX_NONE)
					{
						World.SetVisibility(P, NIdx, ETileVisibility::Visible);
					}
				}
			}
		}
	}
}

FYieldBundle USocietySimulation::EvaluateTileYield(const FTileState& Tile, int32 ViewingPlayerId) const
{
	FYieldBundle Y;
	const int32 EarlyOwnerId = (ViewingPlayerId != INDEX_NONE) ? ViewingPlayerId : Tile.OwnerPlayerId;
	const FCivilizationDef* EarlyCiv = (Ruleset && World.Players.IsValidIndex(EarlyOwnerId))
		? Ruleset->FindCivilization(World.Players[EarlyOwnerId].CivilizationId) : nullptr;
	if (Tile.IsMountain())
	{
		// Lekmod UAs granting yields on Mountains (e.g., Armenia +1F/+2P/+1G, Tibet +2 Faith)!
		if (EarlyCiv)
		{
			Y.Food += EarlyCiv->MountainFood;
			Y.Production += EarlyCiv->MountainProd;
			Y.Gold += EarlyCiv->MountainGold;
			Y.Faith += EarlyCiv->MountainFaith;
		}
		return Y;
	}

	if (Tile.IsWater())
	{
		if (Tile.bIsLake)
		{
			// Lekmod: Lakes provide 3 Food
			Y.Food = 3;
		}
		else
		{
			Y.Food = 1;
		}
	}
	else
	{
		switch (Tile.Terrain)
		{
		case ETerrainType::Grassland: Y.Food = 2; break;
		case ETerrainType::Plains:    Y.Food = 1; Y.Production = 1; break;
		case ETerrainType::Tundra:    Y.Food = 1; break;
		default: break;
		}

		if (Tile.IsHill())
		{
			Y.Food = 0;
			Y.Production = 2;
		}

		switch (Tile.Feature)
		{
		case EFeatureType::Forest:      Y.Food = 1; Y.Production = 1; break;
		case EFeatureType::Jungle:      Y.Food = 2; Y.Production = 0; break;
		case EFeatureType::Marsh:       Y.Food = FMath::Max(0, Y.Food - 1); break;
		case EFeatureType::FloodPlains: Y.Food = 2; break;
		case EFeatureType::Oasis:       Y.Food = 3; Y.Gold = 1; break;
		default: break;
		}
	}

	// Resource bonus (only if revealed to ViewingPlayerId or server canonical check)
	if (!Tile.ResourceId.IsNone() && Ruleset)
	{
		const bool bRevealed = (ViewingPlayerId == INDEX_NONE) || IsResourceRevealedForPlayer(Tile.ResourceId, ViewingPlayerId);
		if (bRevealed)
		{
			if (const FResourceDef* Res = Ruleset->FindResource(Tile.ResourceId))
			{
				Y += Res->BaseYield;
				// Settling directly on a resource (or building its required improvement) rolls its yields into the city!
				if (Tile.CityId != INDEX_NONE || (!Tile.ImprovementId.IsNone() && Tile.ImprovementId == Res->RequiredImprovement))
				{
					Y += Res->ImprovedYield;
				}
			}
		}
	}

	// Base improvement bonuses + Tech & Civ passive yield upgrades!
	const int32 YieldOwnerId = (ViewingPlayerId != INDEX_NONE) ? ViewingPlayerId : Tile.OwnerPlayerId;
	const FCivilizationDef* OwnerCiv = (Ruleset && World.Players.IsValidIndex(YieldOwnerId))
		? Ruleset->FindCivilization(World.Players[YieldOwnerId].CivilizationId) : nullptr;

	if (Tile.ImprovementId == TEXT("IMP_FARM"))
	{
		Y.Food += 1;
		if (Tile.bHasFreshWater && HasTech(YieldOwnerId, TEXT("TECH_CIVIL_SERVICE"))) Y.Food += 1;
		else if (!Tile.bHasFreshWater && HasTech(YieldOwnerId, TEXT("TECH_FERTILIZER"))) Y.Food += 1;
	}
	else if (Tile.ImprovementId == TEXT("IMP_MINE") || Tile.ImprovementId == TEXT("IMP_QUARRY"))
	{
		Y.Production += 1;
		if (HasTech(YieldOwnerId, TEXT("TECH_CHEMISTRY"))) Y.Production += 1;
	}
	else if (Tile.ImprovementId == TEXT("IMP_LUMBER_MILL"))
	{
		Y.Production += 1;
		if (HasTech(YieldOwnerId, TEXT("TECH_SCIENTIFIC_THEORY"))) Y.Production += 1;
	}
	else if (Tile.ImprovementId == TEXT("IMP_TRADING_POST"))
	{
		Y.Gold += 1;
		if (HasTech(YieldOwnerId, TEXT("TECH_ECONOMICS"))) Y.Gold += 1;
		if (World.Players.IsValidIndex(YieldOwnerId) && World.Players[YieldOwnerId].AdoptedPolicies.Contains(TEXT("POL_FREE_THOUGHT"))) Y.Science += 1;
	}
	else if (Tile.ImprovementId == TEXT("IMP_PASTURE"))
	{
		Y.Production += 1;
		if (OwnerCiv && OwnerCiv->PastureProdBonus > 0) Y.Production += OwnerCiv->PastureProdBonus;
	}
	else if (Tile.ImprovementId == TEXT("IMP_CAMP") || Tile.ImprovementId == TEXT("IMP_PLANTATION") || Tile.ImprovementId == TEXT("IMP_FISHING_BOATS"))
	{
		Y.Gold += 1;
		if (Tile.ImprovementId == TEXT("IMP_CAMP") && HasTech(YieldOwnerId, TEXT("TECH_ECONOMICS"))) Y.Gold += 1;
	}
	else if (Tile.ImprovementId == TEXT("IMP_ACADEMY"))     { Y.Science += 8; }
	else if (Tile.ImprovementId == TEXT("IMP_MANUFACTORY")) { Y.Production += 5; }
	else if (Tile.ImprovementId == TEXT("IMP_CUSTOMS_HOUSE")) { Y.Gold += 5; }
	else if (Tile.ImprovementId == TEXT("IMP_HOLY_SITE"))   { Y.Faith += 6; }
	else if (!Tile.ImprovementId.IsNone() && Ruleset)
	{
		// Lekmod Unique Improvements (Rock-Hewn Church, Polder, Terrace Farm, Chateau, Kasbah, Moai, etc.)!
		if (const FImprovementDef* ImpDef = Ruleset->FindImprovement(Tile.ImprovementId))
		{
			Y += ImpDef->Yields;
		}
	}

	// All 114 Lekmod Civ passive tile bonuses!
	if (OwnerCiv)
	{
		if (OwnerCiv->StrategicProdBonus > 0 && !Tile.ResourceId.IsNone() && Ruleset)
		{
			if (const FResourceDef* RD = Ruleset->FindResource(Tile.ResourceId))
			{
				if (RD->Category == EResourceCategory::Strategic) Y.Production += OwnerCiv->StrategicProdBonus;
			}
		}
		if (OwnerCiv->ForestProdBonus > 0 && Tile.Feature == EFeatureType::Forest) Y.Production += OwnerCiv->ForestProdBonus;
		if (OwnerCiv->DesertBonusYield > 0 && Tile.Terrain == ETerrainType::Desert) Y.Production += OwnerCiv->DesertBonusYield;
		if (OwnerCiv->TundraBonusYield > 0 && Tile.Terrain == ETerrainType::Tundra) Y.Food += OwnerCiv->TundraBonusYield;
		if (OwnerCiv->RiverBonusYield > 0 && Tile.RiverEdgeMask != 0) Y.Gold += OwnerCiv->RiverBonusYield;
		if (OwnerCiv->CoastBonusYield > 0 && Tile.Terrain == ETerrainType::Coast) Y.Gold += OwnerCiv->CoastBonusYield;
		if (Tile.bIsLake) { Y.Food += OwnerCiv->LakeFood; Y.Gold += OwnerCiv->LakeGold; }
		if (OwnerCiv->FarmBonusYield > 0 && Tile.ImprovementId == TEXT("IMP_FARM")) Y.Food += OwnerCiv->FarmBonusYield;
		if (OwnerCiv->MineBonusYield > 0 && Tile.ImprovementId == TEXT("IMP_MINE")) Y.Production += OwnerCiv->MineBonusYield;
	}

	if (Tile.RiverEdgeMask != 0)
	{
		Y.Gold += 1;
	}

	// Lekmod city center minimums: Flatland = min 3F/1P, Hill = min 2F/2P
	if (Tile.CityId != INDEX_NONE && Ruleset)
	{
		if (Tile.IsHill())
		{
			Y.Food = FMath::Max(Y.Food, Ruleset->GetHillCityMinFood());
			Y.Production = FMath::Max(Y.Production, Ruleset->GetHillCityMinProd());
		}
		else
		{
			Y.Food = FMath::Max(Y.Food, Ruleset->GetFlatlandCityMinFood());
			Y.Production = FMath::Max(Y.Production, Ruleset->GetFlatlandCityMinProd());
		}
	}

	return Y;
}

bool USocietySimulation::HasTech(int32 PlayerId, FName TechId) const
{
	if (TechId.IsNone())
	{
		return true;
	}
	if (!World.Players.IsValidIndex(PlayerId))
	{
		return false;
	}
	return World.Players[PlayerId].UnlockedTechs.Contains(TechId);
}

bool USocietySimulation::IsResourceRevealedForPlayer(FName ResourceId, int32 PlayerId) const
{
	if (!Ruleset)
	{
		return true;
	}
	const FResourceDef* Res = Ruleset->FindResource(ResourceId);
	if (!Res || Res->RevealTech.IsNone())
	{
		return true;
	}
	return HasTech(PlayerId, Res->RevealTech);
}

bool USocietySimulation::AreAtWar(int32 PlayerA, int32 PlayerB) const
{
	if (PlayerA == PlayerB || !World.Players.IsValidIndex(PlayerA))
	{
		return false;
	}
	return World.Players[PlayerA].AtWarWithPlayers.Contains(PlayerB);
}

int32 USocietySimulation::ComputeCityCombatStrength(const FCityState& City) const
{
	int32 Strength = 8 + FMath::RoundToInt(City.Population * 0.6f);
	if (const FTileState* Tile = World.GetTile(City.Coord))
	{
		if (Tile->IsHill())
		{
			Strength += 3;
		}
		if (Tile->MilitaryUnitId != INDEX_NONE)
		{
			if (const FUnitState* Garrison = World.Units.Find(Tile->MilitaryUnitId))
			{
				if (const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(Garrison->UnitDefId) : nullptr)
				{
					Strength += Def->CombatStrength / 5;
				}
			}
		}
	}
	if (Ruleset)
	{
		for (FName BId : City.Buildings)
		{
			if (const FBuildingDef* BDef = Ruleset->FindBuilding(BId))
			{
				Strength += BDef->CityDefenseBonus;
			}
		}
	}
	return Strength;
}

bool USocietySimulation::CanUnitEnterTile(const FUnitState& Unit, const FUnitDef& Def, const FTileState& Tile, bool bIsFinalDestination) const
{
	const FCivilizationDef* Civ = (Ruleset && World.Players.IsValidIndex(Unit.OwnerPlayerId))
		? Ruleset->FindCivilization(World.Players[Unit.OwnerPlayerId].CivilizationId)
		: nullptr;

	if (Tile.IsMountain())
	{
		if (!(Civ && Civ->bCanCrossMountains))
		{
			return false;
		}
	}

	if (Def.Domain == EUnitDomain::Land && Tile.IsWater())
	{
		// Sailing unlocks earliest embarkation (Polynesia embarks from Turn 0!)
		const bool bCanEmbark = (Civ && Civ->bEarlyEmbarkation) || HasTech(Unit.OwnerPlayerId, TEXT("TECH_SAILING"));
		if (!bCanEmbark)
		{
			return false;
		}
	}
	else if (Def.Domain == EUnitDomain::Sea && !Tile.IsWater() && Tile.CityId == INDEX_NONE)
	{
		return false;
	}

	// Cannot enter non-war foreign city or foreign military unit
	if (Tile.CityId != INDEX_NONE)
	{
		if (const FCityState* City = World.Cities.Find(Tile.CityId))
		{
			if (City->OwnerPlayerId != Unit.OwnerPlayerId)
			{
				return false; // Must use AttackHex to capture city
			}
		}
	}

	const bool bIsCivilian = (Def.CombatClass == EUnitCombatClass::Civilian);
	if (Tile.MilitaryUnitId != INDEX_NONE)
	{
		const FUnitState* Occ = World.Units.Find(Tile.MilitaryUnitId);
		if (Occ && Occ->OwnerPlayerId != Unit.OwnerPlayerId)
		{
			return false;
		}
		if (!bIsCivilian && bIsFinalDestination && Occ && Occ->UnitId != Unit.UnitId)
		{
			return false; // 1UPT military
		}
	}
	if (bIsCivilian && bIsFinalDestination && Tile.CivilianUnitId != INDEX_NONE && Tile.CivilianUnitId != Unit.UnitId)
	{
		return false; // 1UPT civilian
	}

	return true;
}

bool USocietySimulation::IsInEnemyZoC(int32 OwnerPlayerId, const FHexCoord& Coord) const
{
	for (const FHexCoord& N : Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
	{
		if (const FTileState* NT = World.GetTile(N))
		{
			if (NT->MilitaryUnitId != INDEX_NONE)
			{
				if (const FUnitState* Other = World.Units.Find(NT->MilitaryUnitId))
				{
					if (AreAtWar(OwnerPlayerId, Other->OwnerPlayerId))
					{
						return true;
					}
				}
			}
		}
	}
	return false;
}

int32 USocietySimulation::GetStepMoveCost60(const FUnitState& Unit, const FUnitDef& Def, const FTileState& From, const FTileState& To) const
{
	const int32 Denom = Ruleset ? Ruleset->GetMovementDenominator() : 60;
	if (From.bHasRoad && To.bHasRoad)
	{
		return Denom / 2;
	}
	if (Def.bIgnoresTerrainCost)
	{
		return Denom;
	}
	if (To.IsWater() && Def.Domain == EUnitDomain::Land && !From.IsWater())
	{
		// Embarking ends movement for the turn
		return FMath::Max(Denom, Unit.MovesRemaining60);
	}
	if (To.IsMountain())
	{
		return Denom * 2;
	}
	if (To.IsRough() || To.Feature == EFeatureType::Marsh)
	{
		const FCivilizationDef* MoveCiv = (Ruleset && World.Players.IsValidIndex(Unit.OwnerPlayerId))
			? Ruleset->FindCivilization(World.Players[Unit.OwnerPlayerId].CivilizationId) : nullptr;
		if (MoveCiv && MoveCiv->bIgnoreHillCost && To.IsHill() && To.Feature == EFeatureType::None)
		{
			return Denom; // Inca Great Andean Road!
		}
		return Denom * 2;
	}
	return Denom;
}

bool USocietySimulation::FindUnitPath(int32 UnitId, const FHexCoord& Goal, TArray<FHexCoord>& OutPath, int32& OutTotalCost60) const
{
	OutPath.Reset();
	OutTotalCost60 = 0;

	const FUnitState* Unit = World.Units.Find(UnitId);
	if (!Unit || !Ruleset)
	{
		return false;
	}
	const FUnitDef* Def = Ruleset->FindUnit(Unit->UnitDefId);
	if (!Def)
	{
		return false;
	}

	const FTileState* GoalTile = World.GetTile(Goal);
	if (!GoalTile || !CanUnitEnterTile(*Unit, *Def, *GoalTile, true))
	{
		return false;
	}

	if (Unit->Coord == GoalTile->Coord)
	{
		OutPath.Add(Unit->Coord);
		return true;
	}

	const int32 Denom = Ruleset->GetMovementDenominator();
	TMap<FHexCoord, int32> GScore;
	TMap<FHexCoord, FHexCoord> CameFrom;
	TArray<TPair<int32, FHexCoord>> Open;

	GScore.Add(Unit->Coord, 0);
	Open.Add(TPair<int32, FHexCoord>(FHexCoord::WrappedDistance(Unit->Coord, GoalTile->Coord, World.MapWidth, World.bWrapX) * Denom, Unit->Coord));

	while (Open.Num() > 0)
	{
		int32 BestIdx = 0;
		for (int32 i = 1; i < Open.Num(); ++i)
		{
			if (Open[i].Key < Open[BestIdx].Key)
			{
				BestIdx = i;
			}
		}
		const FHexCoord Current = Open[BestIdx].Value;
		Open.RemoveAtSwap(BestIdx);

		if (Current == GoalTile->Coord)
		{
			OutTotalCost60 = GScore[Current];
			FHexCoord Cursor = Current;
			while (Cursor != Unit->Coord)
			{
				OutPath.Add(Cursor);
				Cursor = CameFrom[Cursor];
			}
			Algo::Reverse(OutPath);
			return true;
		}

		const FTileState* CurTile = World.GetTile(Current);
		const int32 CurG = GScore[Current];
		const bool bCurInZoC = (Current != Unit->Coord) && IsInEnemyZoC(Unit->OwnerPlayerId, Current);

		for (const FHexCoord& Next : Current.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
		{
			const FTileState* NextTile = World.GetTile(Next);
			if (!NextTile)
			{
				continue;
			}
			const bool bIsGoal = (Next == GoalTile->Coord);
			if (!CanUnitEnterTile(*Unit, *Def, *NextTile, bIsGoal))
			{
				continue;
			}

			int32 StepCost = GetStepMoveCost60(*Unit, *Def, *CurTile, *NextTile);
			// Enemy Zone of Control: moving from one ZoC tile to another consumes all remaining movement
			if (bCurInZoC && IsInEnemyZoC(Unit->OwnerPlayerId, Next))
			{
				StepCost = FMath::Max(StepCost, Unit->MaxMoves60);
			}

			const int32 TentG = CurG + StepCost;
			if (!GScore.Contains(Next) || TentG < GScore[Next])
			{
				GScore.Add(Next, TentG);
				CameFrom.Add(Next, Current);
				const int32 FScore = TentG + FHexCoord::WrappedDistance(Next, GoalTile->Coord, World.MapWidth, World.bWrapX) * Denom;
				Open.Add(TPair<int32, FHexCoord>(FScore, Next));
			}
		}
	}

	return false;
}

bool USocietySimulation::FindPathForPlayerView(
	const FSocietyPlayerView& View,
	const USocietyRuleset* InRuleset,
	const FUnitState& Unit,
	const FHexCoord& Goal,
	TArray<FHexCoord>& OutPath,
	int32& OutTotalCost60)
{
	OutPath.Reset();
	OutTotalCost60 = 0;

	const FUnitDef* Def = InRuleset ? InRuleset->FindUnit(Unit.UnitDefId) : nullptr;
	if (!Def)
	{
		return false;
	}
	const FPlayerViewTile* GoalTile = View.GetTile(Goal);
	if (!GoalTile)
	{
		return false;
	}
	const int32 Denom = InRuleset->GetMovementDenominator();

	// Note: ONLY uses View.Tiles and View.VisibleUnits -> mathematically impossible to radar hidden enemies.
	auto IsBlockedInView = [&](const FPlayerViewTile& Tile, bool bFinal) -> bool
	{
		if (Tile.Visibility == ETileVisibility::Unexplored)
		{
			return false; // Assume passable until scouted (just like Civ V without radaring)
		}
		if (Tile.Elevation == EPlotElevation::Mountain)
		{
			const FCivilizationDef* Civ = InRuleset->FindCivilization(View.SelfPlayer.CivilizationId);
			if (!(Civ && Civ->bCanCrossMountains))
			{
				return true;
			}
		}
		if (Def->Domain == EUnitDomain::Land && Tile.Elevation == EPlotElevation::Water)
		{
			if (!View.SelfPlayer.UnlockedTechs.Contains(TEXT("TECH_SAILING")))
			{
				return true;
			}
		}
		if (Tile.Visibility == ETileVisibility::Visible)
		{
			for (const FUnitState& U : View.VisibleUnits)
			{
				if (U.Coord == Tile.Coord && U.UnitId != Unit.UnitId)
				{
					if (U.OwnerPlayerId != Unit.OwnerPlayerId)
					{
						return true;
					}
					if (bFinal)
					{
						const FUnitDef* UDef = InRuleset->FindUnit(U.UnitDefId);
						const bool bSameLayer = UDef && ((UDef->CombatClass == EUnitCombatClass::Civilian) == (Def->CombatClass == EUnitCombatClass::Civilian));
						if (bSameLayer)
						{
							return true;
						}
					}
				}
			}
		}
		return false;
	};

	if (IsBlockedInView(*GoalTile, true))
	{
		return false;
	}

	TMap<FHexCoord, int32> GScore;
	TMap<FHexCoord, FHexCoord> CameFrom;
	TArray<TPair<int32, FHexCoord>> Open;
	GScore.Add(Unit.Coord, 0);
	Open.Add(TPair<int32, FHexCoord>(FHexCoord::WrappedDistance(Unit.Coord, GoalTile->Coord, View.MapWidth, View.bWrapX) * Denom, Unit.Coord));

	while (Open.Num() > 0)
	{
		int32 BestIdx = 0;
		for (int32 i = 1; i < Open.Num(); ++i)
		{
			if (Open[i].Key < Open[BestIdx].Key)
			{
				BestIdx = i;
			}
		}
		const FHexCoord Cur = Open[BestIdx].Value;
		Open.RemoveAtSwap(BestIdx);

		if (Cur == GoalTile->Coord)
		{
			OutTotalCost60 = GScore[Cur];
			FHexCoord Cursor = Cur;
			while (Cursor != Unit.Coord)
			{
				OutPath.Add(Cursor);
				Cursor = CameFrom[Cursor];
			}
			Algo::Reverse(OutPath);
			return true;
		}

		const int32 CurG = GScore[Cur];
		for (const FHexCoord& N : Cur.GetNeighbors(View.MapWidth, View.MapHeight, View.bWrapX))
		{
			const FPlayerViewTile* NT = View.GetTile(N);
			if (!NT || IsBlockedInView(*NT, N == GoalTile->Coord))
			{
				continue;
			}
			const bool bRough = NT->Visibility != ETileVisibility::Unexplored &&
				(NT->Elevation == EPlotElevation::Hill || NT->Feature == EFeatureType::Forest || NT->Feature == EFeatureType::Jungle || NT->Feature == EFeatureType::Marsh);
			const int32 StepCost = (Def->bIgnoresTerrainCost || !bRough) ? Denom : Denom * 2;
			const int32 TentG = CurG + StepCost;
			if (!GScore.Contains(N) || TentG < GScore[N])
			{
				GScore.Add(N, TentG);
				CameFrom.Add(N, Cur);
				Open.Add(TPair<int32, FHexCoord>(TentG + FHexCoord::WrappedDistance(N, GoalTile->Coord, View.MapWidth, View.bWrapX) * Denom, N));
			}
		}
	}
	return false;
}

TArray<FHexCoord> USocietySimulation::GetReachableHexes(int32 UnitId) const
{
	TArray<FHexCoord> Reachable;
	const FUnitState* Unit = World.Units.Find(UnitId);
	if (!Unit || Unit->MovesRemaining60 <= 0 || !Ruleset)
	{
		return Reachable;
	}
	const FUnitDef* Def = Ruleset->FindUnit(Unit->UnitDefId);
	if (!Def)
	{
		return Reachable;
	}

	// Dijkstra flood fill within remaining movement
	TMap<FHexCoord, int32> BestCost;
	TArray<FHexCoord> Queue;
	BestCost.Add(Unit->Coord, 0);
	Queue.Add(Unit->Coord);

	while (Queue.Num() > 0)
	{
		const FHexCoord Cur = Queue[0];
		Queue.RemoveAtSwap(0);
		const int32 CurCost = BestCost[Cur];
		const FTileState* CurTile = World.GetTile(Cur);

		for (const FHexCoord& N : Cur.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
		{
			const FTileState* NT = World.GetTile(N);
			if (!NT || !CanUnitEnterTile(*Unit, *Def, *NT, false))
			{
				continue;
			}
			// Civ V rule: a unit with >0 movement can always enter an adjacent passable tile even if step cost > remaining MP
			int32 StepCost = GetStepMoveCost60(*Unit, *Def, *CurTile, *NT);
			const int32 NewCost = (CurCost == 0 && Unit->MovesRemaining60 > 0)
				? FMath::Min(StepCost, Unit->MovesRemaining60)
				: CurCost + StepCost;

			if (NewCost <= Unit->MovesRemaining60)
			{
				if (!BestCost.Contains(N) || NewCost < BestCost[N])
				{
					BestCost.Add(N, NewCost);
					Queue.Add(N);
				}
			}
		}
	}

	for (const TPair<FHexCoord, int32>& Pair : BestCost)
	{
		if (Pair.Key != Unit->Coord)
		{
			if (const FTileState* T = World.GetTile(Pair.Key))
			{
				if (CanUnitEnterTile(*Unit, *Def, *T, true))
				{
					Reachable.Add(Pair.Key);
				}
			}
		}
	}
	return Reachable;
}

FCombatPreview USocietySimulation::PreviewCombat(int32 AttackerUnitId, const FHexCoord& TargetHex) const
{
	FCombatPreview Preview;
	const FUnitState* Attacker = World.Units.Find(AttackerUnitId);
	const FTileState* TargetTile = World.GetTile(TargetHex);
	if (!Attacker || !TargetTile || !Ruleset)
	{
		return Preview;
	}
	const FUnitDef* AttDef = Ruleset->FindUnit(Attacker->UnitDefId);
	if (!AttDef || AttDef->CombatClass == EUnitCombatClass::Civilian)
	{
		return Preview;
	}

	const int32 Dist = FHexCoord::WrappedDistance(Attacker->Coord, TargetTile->Coord, World.MapWidth, World.bWrapX);
	const bool bIsRanged = (AttDef->RangedStrength > 0 && AttDef->Range >= Dist && Dist >= 1);
	if (!bIsRanged && Dist != 1)
	{
		return Preview;
	}
	if (bIsRanged && !AttDef->bIndirectFire && !HasLineOfSight(Attacker->Coord, TargetTile->Coord, AttDef->Range))
	{
		return Preview;
	}

	const FCityState* TargetCity = (TargetTile->CityId != INDEX_NONE) ? World.Cities.Find(TargetTile->CityId) : nullptr;
	const FUnitState* Defender = (TargetTile->MilitaryUnitId != INDEX_NONE) ? World.Units.Find(TargetTile->MilitaryUnitId) : nullptr;
	if (!TargetCity && !Defender)
	{
		return Preview;
	}
	const int32 DefOwner = TargetCity ? TargetCity->OwnerPlayerId : Defender->OwnerPlayerId;
	if (DefOwner == Attacker->OwnerPlayerId)
	{
		return Preview;
	}

	Preview.bValid = true;
	Preview.bIsRanged = bIsRanged;

	// Attacker strength
	int32 AttBase = (bIsRanged ? AttDef->RangedStrength : AttDef->CombatStrength) * 100;
	int32 AttBonusPct = 0;

	// Wounded penalty: (100 - HP) / 2 % penalty
	const int32 AttWoundPenalty = (100 - Attacker->Health) / 2;
	if (AttWoundPenalty > 0)
	{
		AttBonusPct -= AttWoundPenalty;
		Preview.Modifiers.Add(FString::Printf(TEXT("Wounded Attacker: -%d%%"), AttWoundPenalty));
	}

	if (TargetCity && AttDef->VsCityBonusPercent != 0)
	{
		AttBonusPct += AttDef->VsCityBonusPercent;
		Preview.Modifiers.Add(FString::Printf(TEXT("Vs City: %+d%%"), AttDef->VsCityBonusPercent));
	}

	if (Defender && !TargetCity)
	{
		const FUnitDef* DefDef = Ruleset->FindUnit(Defender->UnitDefId);
		if (DefDef && (DefDef->CombatClass == EUnitCombatClass::Mounted || DefDef->CombatClass == EUnitCombatClass::MountedRanged) && AttDef->VsMountedBonusPercent > 0)
		{
			AttBonusPct += AttDef->VsMountedBonusPercent;
			Preview.Modifiers.Add(FString::Printf(TEXT("Vs Mounted: +%d%%"), AttDef->VsMountedBonusPercent));
		}
		// Flanking: +10% per additional friendly military unit adjacent to defender (melee only)
		if (!bIsRanged)
		{
			int32 Flankers = 0;
			for (const FHexCoord& N : TargetTile->Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
			{
				if (const FTileState* NT = World.GetTile(N))
				{
					if (NT->MilitaryUnitId != INDEX_NONE && NT->MilitaryUnitId != Attacker->UnitId)
					{
						if (const FUnitState* Ally = World.Units.Find(NT->MilitaryUnitId))
						{
							if (Ally->OwnerPlayerId == Attacker->OwnerPlayerId)
							{
								++Flankers;
							}
						}
					}
				}
			}
			if (Flankers > 0)
			{
				AttBonusPct += Flankers * 10;
				Preview.Modifiers.Add(FString::Printf(TEXT("Flanking: +%d%%"), Flankers * 10));
			}
		}
	}

	// Feared Elephant aura (-10% non-stacking for enemy units adjacent to Carthage's Elephant)
	for (const FHexCoord& N : Attacker->Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
	{
		if (const FTileState* NT = World.GetTile(N))
		{
			if (NT->MilitaryUnitId != INDEX_NONE)
			{
				if (const FUnitState* Adj = World.Units.Find(NT->MilitaryUnitId))
				{
					if (Adj->OwnerPlayerId != Attacker->OwnerPlayerId)
					{
						const FUnitDef* AdjDef = Ruleset->FindUnit(Adj->UnitDefId);
						if (AdjDef && AdjDef->bFearedAura)
						{
							AttBonusPct -= 10;
							Preview.Modifiers.Add(TEXT("Feared Elephant: -10%"));
							break;
						}
					}
				}
			}
		}
	}

	Preview.AttackerEffectiveStrength100 = FMath::Max(100, AttBase * (100 + AttBonusPct) / 100);

	// Defender strength
	int32 DefBase = 100;
	int32 DefBonusPct = 0;
	if (TargetCity)
	{
		DefBase = ComputeCityCombatStrength(*TargetCity) * 100;
	}
	else if (Defender)
	{
		const FUnitDef* DefDef = Ruleset->FindUnit(Defender->UnitDefId);
		DefBase = (DefDef ? DefDef->CombatStrength : 8) * 100;

		const int32 DefWoundPenalty = (100 - Defender->Health) / 2;
		if (DefWoundPenalty > 0)
		{
			DefBonusPct -= DefWoundPenalty;
		}
		if (TargetTile->IsHill())
		{
			DefBonusPct += 25;
			Preview.Modifiers.Add(TEXT("Defender Hill: +25%"));
		}
		if (TargetTile->Feature == EFeatureType::Forest || TargetTile->Feature == EFeatureType::Jungle)
		{
			DefBonusPct += 25;
			Preview.Modifiers.Add(TEXT("Defender Forest/Jungle: +25%"));
		}
		else if (TargetTile->Feature == EFeatureType::Marsh)
		{
			DefBonusPct -= 15;
			Preview.Modifiers.Add(TEXT("Defender Marsh: -15%"));
		}
		// Lekmod v35.4 fix: Fortification bonus applies ONLY to melee combat classes (not Crossbowman/Archery)
		const bool bCanFortifyBonus = DefDef && (DefDef->CombatClass == EUnitCombatClass::Melee || DefDef->CombatClass == EUnitCombatClass::Recon);
		if (bCanFortifyBonus && Defender->FortifyTurns > 0)
		{
			const int32 FortPct = (Defender->FortifyTurns >= 2) ? 40 : 20;
			DefBonusPct += FortPct;
			Preview.Modifiers.Add(FString::Printf(TEXT("Fortified: +%d%%"), FortPct));
		}
	}

	Preview.DefenderEffectiveStrength100 = FMath::Max(100, DefBase * (100 + DefBonusPct) / 100);
	Preview.EstimatedDamageToDefender = ComputeCivVCombatDamage(Preview.AttackerEffectiveStrength100, Preview.DefenderEffectiveStrength100, 1.0f);
	Preview.EstimatedDamageToAttacker = bIsRanged
		? 0
		: ComputeCivVCombatDamage(Preview.DefenderEffectiveStrength100, Preview.AttackerEffectiveStrength100, 1.0f);

	return Preview;
}

bool USocietySimulation::CanPlayerActNow(int32 PlayerId) const
{
	if (!World.Players.IsValidIndex(PlayerId) || !World.Players[PlayerId].bIsAlive)
	{
		return false;
	}
	if (World.Options.TurnMode == ETurnMode::Sequential)
	{
		return World.ActiveSequentialPlayerId == PlayerId;
	}
	return true;
}

ESocietyCommandResult USocietySimulation::ApplyCommand(const FSocietyCommand& Command)
{
	if (!World.Players.IsValidIndex(Command.PlayerId) || !World.Players[Command.PlayerId].bIsAlive)
	{
		return ESocietyCommandResult::InvalidPlayer;
	}
	if (!CanPlayerActNow(Command.PlayerId) && Command.Type != ESocietyCommandType::UnreadyTurn)
	{
		return ESocietyCommandResult::NotYourTurn;
	}

	ESocietyCommandResult Result = ESocietyCommandResult::RulesetError;
	switch (Command.Type)
	{
	case ESocietyCommandType::MoveUnit:          Result = HandleMoveUnit(Command); break;
	case ESocietyCommandType::AttackHex:         Result = HandleAttackHex(Command); break;
	case ESocietyCommandType::FoundCity:         Result = HandleFoundCity(Command); break;
	case ESocietyCommandType::SetCityProduction: Result = HandleSetCityProduction(Command); break;
	case ESocietyCommandType::SetResearch:       Result = HandleSetResearch(Command); break;
	case ESocietyCommandType::BuildImprovement:  Result = HandleBuildImprovement(Command); break;
	case ESocietyCommandType::FortifyUnit:       Result = HandleFortifyUnit(Command); break;
	case ESocietyCommandType::SkipUnit:          Result = HandleSkipUnit(Command); break;
	case ESocietyCommandType::DeclareWar:        Result = HandleDeclareWar(Command); break;
	case ESocietyCommandType::OfferPeace:        Result = HandleOfferPeace(Command); break;
	case ESocietyCommandType::EndTurn:           Result = HandleEndTurn(Command); break;
	case ESocietyCommandType::UnreadyTurn:       Result = HandleUnreadyTurn(Command); break;
	case ESocietyCommandType::PurchaseWithGold:    Result = HandlePurchaseWithGold(Command); break;
	case ESocietyCommandType::CityBombard:         Result = HandleCityBombard(Command); break;
	case ESocietyCommandType::AdoptPolicy:         Result = HandleAdoptPolicy(Command); break;
	case ESocietyCommandType::BuyTile:             Result = HandleBuyTile(Command); break;
	case ESocietyCommandType::ToggleWorkTile:      Result = HandleToggleWorkTile(Command); break;
	case ESocietyCommandType::SetCityFocus:        Result = HandleSetCityFocus(Command); break;
	case ESocietyCommandType::AssignSpecialist:    Result = HandleAssignSpecialist(Command); break;
	case ESocietyCommandType::AdoptIdeology:       Result = HandleAdoptIdeology(Command); break;
	case ESocietyCommandType::ChooseBelief:        Result = HandleChooseBelief(Command); break;
	case ESocietyCommandType::PurchaseWithFaith:   Result = HandlePurchaseWithFaith(Command); break;
	case ESocietyCommandType::EstablishTradeRoute:    Result = HandleEstablishTradeRoute(Command); break;
	case ESocietyCommandType::ActivateGreatPerson:    Result = HandleActivateGreatPerson(Command); break;
	case ESocietyCommandType::GiftCityStateGold:      Result = HandleGiftCityStateGold(Command); break;
	case ESocietyCommandType::DemandCityStateTribute: Result = HandleDemandCityStateTribute(Command); break;
	case ESocietyCommandType::PledgeProtectCityState: Result = HandlePledgeProtectCityState(Command); break;
	default: break;
	}

	if (Result == ESocietyCommandResult::Success)
	{
		++World.StateRevision;
		FCommandLogEntry Entry;
		Entry.Revision = World.StateRevision;
		Entry.Command = Command;
		Entry.Result = Result;
		World.CommandLog.Add(Entry);
	}
	return Result;
}

ESocietyCommandResult USocietySimulation::HandleMoveUnit(const FSocietyCommand& Cmd)
{
	FUnitState* Unit = World.Units.Find(Cmd.ActorId);
	if (!Unit || Unit->OwnerPlayerId != Cmd.PlayerId)
	{
		return ESocietyCommandResult::InvalidUnit;
	}
	if (Unit->MovesRemaining60 <= 0)
	{
		return ESocietyCommandResult::InsufficientMovement;
	}
	const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(Unit->UnitDefId) : nullptr;
	if (!Def)
	{
		return ESocietyCommandResult::RulesetError;
	}

	TArray<FHexCoord> Path;
	int32 TotalCost = 0;
	if (!FindUnitPath(Unit->UnitId, Cmd.TargetHex, Path, TotalCost) || Path.Num() == 0)
	{
		return ESocietyCommandResult::InvalidTarget;
	}

	// Walk along path until remaining movement is exhausted (Civ V multi-hex move behavior)
	const bool bIsCivilian = (Def->CombatClass == EUnitCombatClass::Civilian);
	bool bMovedAny = false;
	for (const FHexCoord& Step : Path)
	{
		if (Unit->MovesRemaining60 <= 0)
		{
			break;
		}
		FTileState* FromTile = World.GetTile(Unit->Coord);
		FTileState* ToTile = World.GetTile(Step);
		if (!FromTile || !ToTile || !CanUnitEnterTile(*Unit, *Def, *ToTile, Step == Path.Last()))
		{
			break;
		}
		const int32 StepCost = GetStepMoveCost60(*Unit, *Def, *FromTile, *ToTile);
		const bool bEnteredZoC = IsInEnemyZoC(Unit->OwnerPlayerId, Unit->Coord) && IsInEnemyZoC(Unit->OwnerPlayerId, Step);

		// Move occupancy pointers
		if (bIsCivilian)
		{
			if (FromTile->CivilianUnitId == Unit->UnitId) FromTile->CivilianUnitId = INDEX_NONE;
			ToTile->CivilianUnitId = Unit->UnitId;
		}
		else
		{
			if (FromTile->MilitaryUnitId == Unit->UnitId) FromTile->MilitaryUnitId = INDEX_NONE;
			ToTile->MilitaryUnitId = Unit->UnitId;
		}

		Unit->Coord = ToTile->Coord;
		Unit->bIsEmbarked = (Def->Domain == EUnitDomain::Land && ToTile->IsWater());
		Unit->FortifyTurns = 0;
		Unit->bHasSkippedTurn = false;
		bMovedAny = true;

		if (bEnteredZoC)
		{
			Unit->MovesRemaining60 = 0;
		}
		else
		{
			Unit->MovesRemaining60 = FMath::Max(0, Unit->MovesRemaining60 - StepCost);
		}

		// Claim Ancient Ruins (Lekmod v35.4 rules) or Clear Barbarian Encampment
		if (ToTile->bHasAncientRuin)
		{
			ClaimAncientRuin(Cmd.PlayerId, *Unit, *ToTile);
		}
		if (ToTile->bHasBarbarianCamp && !bIsCivilian)
		{
			ToTile->bHasBarbarianCamp = false;
			const FCivilizationDef* CampCiv = Ruleset ? Ruleset->FindCivilization(World.Players[Cmd.PlayerId].CivilizationId) : nullptr;
			const int32 Bounty = (CampCiv && CampCiv->bTripleCampGold) ? 75 : 25;
			World.Players[Cmd.PlayerId].Gold += Bounty;
			PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Barbarian Encampment dispersed! (+%d Gold)"), Bounty));
			CheckCityStateQuestCompletion(Cmd.PlayerId, ECityStateQuestType::ClearBarbCamp, NAME_None, ToTile->Coord);
		}

		RecomputeVisibility(Cmd.PlayerId);
		CheckCityStateMeetings(Cmd.PlayerId);
	}

	return bMovedAny ? ESocietyCommandResult::Success : ESocietyCommandResult::InsufficientMovement;
}

ESocietyCommandResult USocietySimulation::HandleAttackHex(const FSocietyCommand& Cmd)
{
	FUnitState* Attacker = World.Units.Find(Cmd.ActorId);
	if (!Attacker || Attacker->OwnerPlayerId != Cmd.PlayerId)
	{
		return ESocietyCommandResult::InvalidUnit;
	}
	if (Attacker->MovesRemaining60 <= 0 || Attacker->bHasAttackedThisTurn)
	{
		return ESocietyCommandResult::InsufficientMovement;
	}
	const FUnitDef* AttDef = Ruleset ? Ruleset->FindUnit(Attacker->UnitDefId) : nullptr;
	if (!AttDef)
	{
		return ESocietyCommandResult::RulesetError;
	}

	const FCombatPreview Preview = PreviewCombat(Attacker->UnitId, Cmd.TargetHex);
	if (!Preview.bValid)
	{
		return ESocietyCommandResult::InvalidTarget;
	}

	FTileState* TargetTile = World.GetTile(Cmd.TargetHex);
	FCityState* TargetCity = (TargetTile->CityId != INDEX_NONE) ? World.Cities.Find(TargetTile->CityId) : nullptr;
	FUnitState* Defender = (TargetTile->MilitaryUnitId != INDEX_NONE) ? World.Units.Find(TargetTile->MilitaryUnitId) : nullptr;
	const int32 DefOwner = TargetCity ? TargetCity->OwnerPlayerId : Defender->OwnerPlayerId;

	// Automatically declare war if not already at war
	if (!AreAtWar(Cmd.PlayerId, DefOwner))
	{
		World.Players[Cmd.PlayerId].AtWarWithPlayers.AddUnique(DefOwner);
		World.Players[DefOwner].AtWarWithPlayers.AddUnique(Cmd.PlayerId);
	}

	const float RandDef = 0.85f + World.Rng.NextFloat01() * 0.30f;
	const float RandAtt = 0.85f + World.Rng.NextFloat01() * 0.30f;
	const int32 DmgToDef = ComputeCivVCombatDamage(Preview.AttackerEffectiveStrength100, Preview.DefenderEffectiveStrength100, RandDef);
	const int32 DmgToAtt = Preview.bIsRanged
		? 0
		: ComputeCivVCombatDamage(Preview.DefenderEffectiveStrength100, Preview.AttackerEffectiveStrength100, RandAtt);

	Attacker->FortifyTurns = 0;
	Attacker->bHasAttackedThisTurn = true;
	Attacker->Experience += Preview.bIsRanged ? 2 : 5;

	// Lekmod bug fix: units that cannot move after attacking lose ALL remaining movement (even if >max MP)
	if (AttDef->bMoveAfterAttack)
	{
		const int32 Denom = Ruleset->GetMovementDenominator();
		const int32 AttackCost = (AttDef->CombatClass == EUnitCombatClass::NavalMelee && TargetCity) ? (3 * Denom) : Denom;
		Attacker->MovesRemaining60 = FMath::Max(0, Attacker->MovesRemaining60 - AttackCost);
	}
	else
	{
		Attacker->MovesRemaining60 = 0;
	}

	if (TargetCity)
	{
		TargetCity->Health = FMath::Max(0, TargetCity->Health - DmgToDef);
		Attacker->Health = FMath::Max(0, Attacker->Health - DmgToAtt);

		if (Attacker->Health <= 0)
		{
			DestroyUnit(Attacker->UnitId);
		}
		else if (TargetCity->Health <= 0 && !Preview.bIsRanged)
		{
			// Melee capture!
			if (TargetTile->MilitaryUnitId != INDEX_NONE)
			{
				DestroyUnit(TargetTile->MilitaryUnitId);
			}
			CaptureCity(*TargetCity, Cmd.PlayerId);

			// Advance victorious melee unit into city
			if (FTileState* FromTile = World.GetTile(Attacker->Coord))
			{
				if (FromTile->MilitaryUnitId == Attacker->UnitId) FromTile->MilitaryUnitId = INDEX_NONE;
			}
			TargetTile->MilitaryUnitId = Attacker->UnitId;
			Attacker->Coord = TargetTile->Coord;
		}
	}
	else if (Defender)
	{
		Defender->Health = FMath::Max(0, Defender->Health - DmgToDef);
		Defender->Experience += Preview.bIsRanged ? 2 : 4;
		Attacker->Health = FMath::Max(0, Attacker->Health - DmgToAtt);

		const int32 DefId = Defender->UnitId;
		const bool bDefenderDied = (Defender->Health <= 0);
		const bool bAttackerDied = (Attacker->Health <= 0);

		if (bDefenderDied)
		{
			DestroyUnit(DefId);
		}
		if (bAttackerDied)
		{
			DestroyUnit(Attacker->UnitId);
		}
		else if (bDefenderDied && !Preview.bIsRanged && TargetTile->MilitaryUnitId == INDEX_NONE)
		{
			// Advance victorious melee unit onto cleared tile
			if (FTileState* FromTile = World.GetTile(Attacker->Coord))
			{
				if (FromTile->MilitaryUnitId == Attacker->UnitId) FromTile->MilitaryUnitId = INDEX_NONE;
			}
			TargetTile->MilitaryUnitId = Attacker->UnitId;
			Attacker->Coord = TargetTile->Coord;
		}
	}

	RecomputeVisibility(INDEX_NONE);
	return ESocietyCommandResult::Success;
}

void USocietySimulation::CaptureCity(FCityState& City, int32 NewOwnerPlayerId)
{
	const int32 OldOwner = City.OwnerPlayerId;
	const bool bIsOriginalRecapture = (NewOwnerPlayerId == City.OriginalFounderPlayerId);

	// Lekmod v35.4 No Destructive Recapture + Recapturing own city rule:
	// - Recapturing own original city: ZERO pop or building loss.
	// - No Destructive Recapture (before Modern Era): pop/building destruction occurs at most once per turn.
	const bool bShouldApplyDestruction = !bIsOriginalRecapture &&
		(!World.Options.bNoDestructiveRecapture || World.bAnyPlayerModernEra || City.LastCaptureDestructionTurn != World.CurrentTurn);

	if (bShouldApplyDestruction)
	{
		if (City.Population > 1)
		{
			City.Population = FMath::Max(1, City.Population / 2);
		}
		// Remove ~34% of non-wonder buildings
		for (int32 i = City.Buildings.Num() - 1; i >= 0; --i)
		{
			const FBuildingDef* BDef = Ruleset ? Ruleset->FindBuilding(City.Buildings[i]) : nullptr;
			if (BDef && !BDef->bIsWorldWonder && World.Rng.NextFloat01() < 0.34f)
			{
				City.Buildings.RemoveAt(i);
			}
		}
		City.LastCaptureDestructionTurn = World.CurrentTurn;
	}

	// Lekmod resistance timer: Quick = 1 + pop/3
	City.ResistanceTurns = bIsOriginalRecapture ? 0 : (1 + City.Population / 3);
	City.OwnerPlayerId = NewOwnerPlayerId;
	City.bIsCapital = false;
	City.Health = FMath::Max(50, City.MaxHealth / 2);

	// Update territory ownership
	for (FTileState& Tile : World.Tiles)
	{
		if (Tile.OwnerCityId == City.CityId)
		{
			Tile.OwnerPlayerId = NewOwnerPlayerId;
		}
	}

	// Lekmod Spoils of War (once per enemy city)
	if (!City.bSpoilsOfWarClaimed && OldOwner != NewOwnerPlayerId)
	{
		GrantSpoilsOfWar(NewOwnerPlayerId, OldOwner, City);
	}

	ReassignCityCitizens(City);
}

void USocietySimulation::GrantSpoilsOfWar(int32 ConquerorId, int32 DefeatedId, FCityState& City)
{
	if (!World.Players.IsValidIndex(ConquerorId) || !World.Players.IsValidIndex(DefeatedId))
	{
		return;
	}
	FPlayerStateSim& Conqueror = World.Players[ConquerorId];
	const FPlayerStateSim& Defeated = World.Players[DefeatedId];

	for (FName TechId : Defeated.UnlockedTechs)
	{
		if (!Conqueror.UnlockedTechs.Contains(TechId))
		{
			Conqueror.UnlockedTechs.Add(TechId);
			City.bSpoilsOfWarClaimed = true;
			UE_LOG(LogSocietyVCore, Log, TEXT("Spoils of War: Player %d stole tech %s from capturing %s"),
				ConquerorId, *TechId.ToString(), *City.Name);
			return;
		}
	}
}

void USocietySimulation::DestroyUnit(int32 UnitId)
{
	const FUnitState* Unit = World.Units.Find(UnitId);
	if (!Unit)
	{
		return;
	}
	if (FTileState* Tile = World.GetTile(Unit->Coord))
	{
		if (Tile->MilitaryUnitId == UnitId) Tile->MilitaryUnitId = INDEX_NONE;
		if (Tile->CivilianUnitId == UnitId) Tile->CivilianUnitId = INDEX_NONE;
	}
	World.Units.Remove(UnitId);
}

ESocietyCommandResult USocietySimulation::HandleFoundCity(const FSocietyCommand& Cmd)
{
	FUnitState* Settler = World.Units.Find(Cmd.ActorId);
	if (!Settler || Settler->OwnerPlayerId != Cmd.PlayerId)
	{
		return ESocietyCommandResult::InvalidUnit;
	}
	const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(Settler->UnitDefId) : nullptr;
	if (!Def || !Def->bCanFoundCity)
	{
		return ESocietyCommandResult::InvalidUnit;
	}

	FTileState* Tile = World.GetTile(Settler->Coord);
	if (!Tile || Tile->IsWater() || Tile->IsMountain() || Tile->CityId != INDEX_NONE)
	{
		return ESocietyCommandResult::InvalidTarget;
	}

	// Civ V min city spacing: 4 hexes (3 empty tiles between cities)
	const int32 MinSpacing = Ruleset ? Ruleset->GetMinCitySpacing() : 4;
	for (const TPair<int32, FCityState>& Pair : World.Cities)
	{
		if (FHexCoord::WrappedDistance(Tile->Coord, Pair.Value.Coord, World.MapWidth, World.bWrapX) < MinSpacing)
		{
			return ESocietyCommandResult::TooCloseToCity;
		}
	}

	FPlayerStateSim& Player = World.Players[Cmd.PlayerId];
	const FCivilizationDef* Civ = Ruleset ? Ruleset->FindCivilization(Player.CivilizationId) : nullptr;

	FCityState NewCity;
	NewCity.CityId = World.NextCityId++;
	NewCity.OwnerPlayerId = Cmd.PlayerId;
	NewCity.OriginalFounderPlayerId = Cmd.PlayerId;
	NewCity.Coord = Tile->Coord;
	NewCity.Population = 1;
	NewCity.MaxHealth = 200;
	NewCity.Health = 200;
	NewCity.bIsCapital = (Player.CitiesFoundedCount == 0);

	if (!Cmd.CustomText.IsEmpty())
	{
		NewCity.Name = Cmd.CustomText;
	}
	else if (Civ && Civ->CityNames.IsValidIndex(Player.CitiesFoundedCount))
	{
		NewCity.Name = Civ->CityNames[Player.CitiesFoundedCount];
	}
	else
	{
		NewCity.Name = FString::Printf(TEXT("%s %d"), Civ ? *Civ->DisplayName : TEXT("City"), Player.CitiesFoundedCount + 1);
	}
	++Player.CitiesFoundedCount;

	// Capital Palace
	if (NewCity.bIsCapital)
	{
		NewCity.Buildings.Add(TEXT("BLDG_PALACE"));
	}

	// Carthage UA (Lekmod): Coastal cities receive a free Harbor
	if (Civ && Civ->bFreeHarborCoastal)
	{
		for (const FHexCoord& N : Tile->Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
		{
			if (const FTileState* NT = World.GetTile(N))
			{
				if (NT->IsWater() && !NT->bIsLake)
				{
					NewCity.Buildings.AddUnique(TEXT("BLDG_HARBOR"));
					break;
				}
			}
		}
	}

	// Claim center + ring 1 unowned tiles
	Tile->CityId = NewCity.CityId;
	Tile->OwnerPlayerId = Cmd.PlayerId;
	Tile->OwnerCityId = NewCity.CityId;
	if (Tile->Feature == EFeatureType::Forest || Tile->Feature == EFeatureType::Jungle || Tile->Feature == EFeatureType::Marsh)
	{
		Tile->Feature = EFeatureType::None;
	}

	for (const FHexCoord& N : Tile->Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
	{
		if (FTileState* NT = World.GetTile(N))
		{
			if (NT->OwnerPlayerId == INDEX_NONE)
			{
				NT->OwnerPlayerId = Cmd.PlayerId;
				NT->OwnerCityId = NewCity.CityId;
			}
		}
	}
	// Shoshone Great Expanse UA: claim up to 5 extra ring-2 tiles on founding!
	if (Civ && Civ->bExtraTerritoryOnFound)
	{
		int32 ExtraClaimed = 0;
		for (const FHexCoord& R2 : Tile->Coord.GetRing(2, World.MapWidth, World.MapHeight, World.bWrapX))
		{
			if (ExtraClaimed >= 5) break;
			if (FTileState* RT = World.GetTile(R2))
			{
				if (RT->OwnerPlayerId == INDEX_NONE && !RT->IsMountain())
				{
					RT->OwnerPlayerId = Cmd.PlayerId;
					RT->OwnerCityId = NewCity.CityId;
					++ExtraClaimed;
				}
			}
		}
	}

	// Default initial production: Monument
	NewCity.CurrentProductionKind = EProductionKind::Building;
	NewCity.CurrentProductionId = TEXT("BLDG_MONUMENT");

	FCityState& AddedCity = World.Cities.Add(NewCity.CityId, NewCity);
	DestroyUnit(Settler->UnitId);
	ReassignCityCitizens(AddedCity);
	RecomputeEmpireHappinessAndYields(Cmd.PlayerId);
	PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Founded %s!"), *AddedCity.Name));

	RecomputeVisibility(Cmd.PlayerId);

	return ESocietyCommandResult::Success;
}

int32 USocietySimulation::ComputeTileBuyCost(const FCityState& City, const FHexCoord& Hex) const
{
	const FTileState* T = World.GetTile(Hex);
	if (!T) return 9999;
	const int32 Dist = FHexCoord::WrappedDistance(City.Coord, Hex, World.MapWidth, World.bWrapX);
	int32 Base = 50 + City.TilesBoughtCount * 5;
	if (Dist == 2) Base += 20;
	else if (Dist >= 3) Base += 45;
	if (T->IsHill() || T->Feature == EFeatureType::Forest || T->Feature == EFeatureType::Jungle) Base += 10;
	if (!T->ResourceId.IsNone()) Base += 15;
	if (Ruleset && World.Players.IsValidIndex(City.OwnerPlayerId))
	{
		if (const FCivilizationDef* Civ = Ruleset->FindCivilization(World.Players[City.OwnerPlayerId].CivilizationId))
		{
			if (Civ->TilePurchaseDiscountPercent > 0)
			{
				Base = (Base * (100 - Civ->TilePurchaseDiscountPercent)) / 100;
			}
		}
	}
	return FMath::Max(25, ((Base + 2) / 5) * 5);
}

int32 USocietySimulation::ComputeNextPolicyCost(const FPlayerStateSim& Player) const
{
	const double K = static_cast<double>(Player.AdoptedPolicies.Num());
	int32 CitiesCount = 0;
	for (const TPair<int32, FCityState>& Pair : World.Cities)
	{
		if (Pair.Value.OwnerPlayerId == Player.PlayerId) ++CitiesCount;
	}
	const double CityPen = Player.AdoptedPolicies.Contains(TEXT("POL_REPRESENTATION")) ? 0.067 : 0.10;
	const double SpeedMult = (World.Options.GameSpeed == EGameSpeed::Quick) ? 0.67 : 1.0;
	const double Raw = (25.0 + FMath::Pow(3.0 * K, 2.01)) * SpeedMult * (1.0 + CityPen * FMath::Max(0, CitiesCount - 1));
	return FMath::Max(15, FMath::RoundToInt(Raw / 5.0) * 5);
}

int32 USocietySimulation::ComputeMaxTradeRoutes(const FPlayerStateSim& Player) const
{
	int32 Routes = 1;
	const TCHAR* TradeTechs[] = {
		TEXT("TECH_ANIMAL_HUSBANDRY"), TEXT("TECH_SAILING"), TEXT("TECH_ENGINEERING"),
		TEXT("TECH_COMPASS"), TEXT("TECH_BANKING"), TEXT("TECH_BIOLOGY"),
		TEXT("TECH_RAILROAD"), TEXT("TECH_PENICILLIN")
	};
	for (const TCHAR* T : TradeTechs)
	{
		if (Player.UnlockedTechs.Contains(FName(T))) ++Routes;
	}
	for (const TPair<int32, FCityState>& Pair : World.Cities)
	{
		if (Pair.Value.OwnerPlayerId == Player.PlayerId)
		{
			if (Pair.Value.Buildings.Contains(TEXT("WONDER_PETRA"))) ++Routes;
			if (Pair.Value.Buildings.Contains(TEXT("WONDER_COLOSSUS"))) ++Routes;
		}
	}
	if (Ruleset)
	{
		if (const FCivilizationDef* Civ = Ruleset->FindCivilization(Player.CivilizationId))
		{
			Routes += Civ->ExtraTradeRoutes;
		}
	}
	return Routes;
}

bool USocietySimulation::ComputeNextBorderGrowthTile(const FCityState& City, FHexCoord& OutHex) const
{
	int32 BestScore = -999999;
	bool bFound = false;
	for (const FHexCoord& Hex : City.Coord.GetSpiral(3, World.MapWidth, World.MapHeight, World.bWrapX))
	{
		const FTileState* T = World.GetTile(Hex);
		if (!T || T->OwnerPlayerId != INDEX_NONE || T->IsMountain()) continue;
		bool bTouchesOwn = false;
		for (const FHexCoord& N : Hex.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
		{
			if (const FTileState* NT = World.GetTile(N))
			{
				if (NT->OwnerCityId == City.CityId) { bTouchesOwn = true; break; }
			}
		}
		if (!bTouchesOwn) continue;
		const int32 Dist = FHexCoord::WrappedDistance(City.Coord, Hex, World.MapWidth, World.bWrapX);
		int32 Score = EvaluateTileYield(*T, City.OwnerPlayerId).TotalScore() * 3 - Dist * 10;
		if (!T->ResourceId.IsNone()) Score += 16;
		if (Score > BestScore)
		{
			BestScore = Score;
			OutHex = Hex;
			bFound = true;
		}
	}
	return bFound;
}

void USocietySimulation::RecomputeEmpireHappinessAndYields(int32 PlayerId)
{
	if (!World.Players.IsValidIndex(PlayerId)) return;
	FPlayerStateSim& Player = World.Players[PlayerId];
	const FCivilizationDef* Civ = Ruleset ? Ruleset->FindCivilization(Player.CivilizationId) : nullptr;

	FYieldBundle Empire;
	int32 CityCount = 0;
	int32 TotalPop = 0;
	int32 BuildingMaintenance = 0;
	int32 HappyFromBuildings = 0;

	for (const TPair<int32, FCityState>& Pair : World.Cities)
	{
		if (Pair.Value.OwnerPlayerId != PlayerId) continue;
		++CityCount;
		TotalPop += Pair.Value.Population;
		Empire += Pair.Value.CachedYields;
		HappyFromBuildings += Pair.Value.CachedYields.Happiness;
		if (Ruleset)
		{
			for (FName BId : Pair.Value.Buildings)
			{
				if (const FBuildingDef* BD = Ruleset->FindBuilding(BId))
				{
					BuildingMaintenance += BD->GoldMaintenance;
				}
			}
		}
	}

	// Active Trade Routes income
	for (const FTradeRouteState& TR : Player.ActiveTradeRoutes)
	{
		Empire.Gold += TR.GoldPerTurn;
		Empire.Science += TR.SciencePerTurn;
	}

	// Count unique owned improved/city Luxury resources (+4 Happiness each!)
	TSet<FName> UniqueLuxuries;
	for (const FTileState& T : World.Tiles)
	{
		if (T.OwnerPlayerId == PlayerId && !T.ResourceId.IsNone() && Ruleset)
		{
			if (const FResourceDef* RD = Ruleset->FindResource(T.ResourceId))
			{
				if (RD->Category == EResourceCategory::Luxury && (!T.ImprovementId.IsNone() || T.CityId != INDEX_NONE))
				{
					UniqueLuxuries.Add(RD->Id);
				}
			}
		}
	}

	int32 PolicyHappy = 0;
	int32 BeliefHappy = 0;
	if (Ruleset)
	{
		for (FName PId : Player.AdoptedPolicies)
		{
			if (const FPolicyDef* PD = Ruleset->FindPolicy(PId))
			{
				PolicyHappy += PD->Happiness + PD->HappinessPerCity * CityCount;
			}
		}
		if (!Player.PantheonBelief.IsNone())
		{
			if (const FBeliefDef* BD = Ruleset->FindBelief(Player.PantheonBelief)) BeliefHappy += BD->Happiness;
		}
		for (FName BId : Player.ReligionBeliefs)
		{
			if (const FBeliefDef* BD = Ruleset->FindBelief(BId)) BeliefHappy += BD->Happiness;
		}
	}

	// City-State Friend & Ally Empire Bonuses (with Siam +50%!)
	int32 CSHappy = 0;
	const float SiamMult = (Player.CivilizationId == TEXT("CIV_SIAM")) ? 1.5f : 1.0f;
	for (const FCityStateInfo& CS : World.CityStates)
	{
		const int32 Inf = CS.PlayerInfluence.FindRef(PlayerId);
		const bool bAlly = (CS.AllyPlayerId == PlayerId);
		const bool bFriend = (Inf >= 30 || bAlly);
		if (!bFriend) continue;

		if (CS.Type == ECityStateType::Cultured)
		{
			Empire.Culture += FMath::RoundToInt((bAlly ? 6.0f : 3.0f) * SiamMult);
		}
		else if (CS.Type == ECityStateType::Religious)
		{
			Empire.Faith += FMath::RoundToInt((bAlly ? 8.0f : 4.0f) * SiamMult);
		}
		else if (CS.Type == ECityStateType::Maritime)
		{
			Empire.Food += FMath::RoundToInt((bAlly ? (3.0f + FMath::Max(0, CityCount - 1)) : 2.0f) * SiamMult);
		}
		else if (CS.Type == ECityStateType::Mercantile)
		{
			CSHappy += FMath::RoundToInt((bAlly ? 6.0f : 3.0f) * SiamMult);
			if (bAlly && !CS.LuxuryResourceId.IsNone()) UniqueLuxuries.Add(CS.LuxuryResourceId);
		}
		else if (bAlly && !CS.LuxuryResourceId.IsNone())
		{
			UniqueLuxuries.Add(CS.LuxuryResourceId);
		}
	}

	const int32 BaseHappy = 9 + (Civ ? Civ->ExtraHappiness : 0) + UniqueLuxuries.Num() * 4 + HappyFromBuildings + PolicyHappy + BeliefHappy + CSHappy;
	const int32 PopUnhappy = (Player.CivilizationId == TEXT("CIV_INDIA")) ? (TotalPop / 2) : TotalPop;
	const int32 CityUnhappy = CityCount * 3;
	Player.Happiness = BaseHappy - CityUnhappy - PopUnhappy;

	// Unit maintenance (free for first 3 units, -Civ discount)
	int32 UnitCount = 0;
	for (const TPair<int32, FUnitState>& Pair : World.Units)
	{
		if (Pair.Value.OwnerPlayerId == PlayerId) ++UnitCount;
	}
	int32 UnitMaint = FMath::Max(0, UnitCount - 3);
	if (Civ && Civ->UnitMaintenanceDiscountPercent > 0)
	{
		UnitMaint = (UnitMaint * (100 - Civ->UnitMaintenanceDiscountPercent)) / 100;
	}
	Empire.Gold = Empire.Gold - BuildingMaintenance - UnitMaint + (Civ ? Civ->ExtraGoldPerTurn : 0);

	Player.MaxTradeRoutes = ComputeMaxTradeRoutes(Player);
	Player.NextPolicyCultureCost = ComputeNextPolicyCost(Player);
	Player.LastTurnYields = Empire;
}

void USocietySimulation::ReassignCityCitizens(FCityState& City)
{
	City.WorkedTiles.Reset();
	City.WorkedTiles.Add(City.Coord);

	// 1. Clamp assigned specialists to building slots and total city population
	int32 TotalSpecialists = 0;
	if (Ruleset)
	{
		for (auto It = City.AssignedSpecialists.CreateIterator(); It; ++It)
		{
			const FBuildingDef* BDef = Ruleset->FindBuilding(It.Key());
			if (!BDef || !City.Buildings.Contains(It.Key()) || BDef->SpecialistSlots <= 0)
			{
				It.RemoveCurrent();
				continue;
			}
			const int32 MaxCanAssign = FMath::Min(BDef->SpecialistSlots, FMath::Max(0, City.Population - TotalSpecialists));
			It.Value() = FMath::Clamp(It.Value(), 0, MaxCanAssign);
			TotalSpecialists += It.Value();
		}
	}
	const int32 AvailableTileCitizens = FMath::Max(0, City.Population - TotalSpecialists);

	// 2. Keep valid player-locked tiles first (never exceeding AvailableTileCitizens)
	TArray<FHexCoord> ValidLocked;
	for (const FHexCoord& LHex : City.LockedTiles)
	{
		if (LHex == City.Coord || ValidLocked.Num() >= AvailableTileCitizens) continue;
		const FTileState* T = World.GetTile(LHex);
		if (T && T->OwnerPlayerId == City.OwnerPlayerId && !T->IsMountain() &&
			FHexCoord::WrappedDistance(City.Coord, LHex, World.MapWidth, World.bWrapX) <= 3)
		{
			ValidLocked.AddUnique(LHex);
			City.WorkedTiles.Add(LHex);
		}
	}
	City.LockedTiles = ValidLocked;

	// 3. Auto-assign remaining unlocked citizens weighted by City.Focus!
	auto ScoreTileForFocus = [&](const FYieldBundle& Y) -> int32
	{
		switch (City.Focus)
		{
		case ECityFocus::Food:       return Y.Food * 12 + Y.Production * 3 + Y.Gold * 1 + Y.Science * 2 + Y.Culture * 2;
		case ECityFocus::Production: return Y.Production * 12 + Y.Food * 3 + Y.Gold * 1 + Y.Science * 2;
		case ECityFocus::Gold:       return Y.Gold * 12 + Y.Food * 3 + Y.Production * 3;
		case ECityFocus::Science:    return Y.Science * 12 + Y.Food * 4 + Y.Production * 3;
		case ECityFocus::Culture:    return Y.Culture * 12 + Y.Food * 3 + Y.Production * 3;
		case ECityFocus::Faith:      return Y.Faith * 12 + Y.Food * 3 + Y.Production * 3;
		default:                     return Y.TotalScore();
		}
	};

	const int32 RemainingSlots = FMath::Max(0, AvailableTileCitizens - ValidLocked.Num());
	if (RemainingSlots > 0)
	{
		TArray<TPair<int32, FHexCoord>> Candidates;
		for (const FHexCoord& Hex : City.Coord.GetSpiral(3, World.MapWidth, World.MapHeight, World.bWrapX))
		{
			if (Hex == City.Coord || City.WorkedTiles.Contains(Hex)) continue;
			if (const FTileState* T = World.GetTile(Hex))
			{
				if (T->OwnerPlayerId == City.OwnerPlayerId && !T->IsMountain())
				{
					Candidates.Add(TPair<int32, FHexCoord>(ScoreTileForFocus(EvaluateTileYield(*T, City.OwnerPlayerId)), Hex));
				}
			}
		}
		Candidates.Sort([](const TPair<int32, FHexCoord>& A, const TPair<int32, FHexCoord>& B) { return A.Key > B.Key; });
		for (int32 i = 0; i < FMath::Min(RemainingSlots, Candidates.Num()); ++i)
		{
			City.WorkedTiles.Add(Candidates[i].Value);
		}
	}

	// 4. Sum tile yields + population science + building flat yields + specialist yields + policies/beliefs/civ traits + % multipliers!
	FYieldBundle Total;
	for (const FHexCoord& W : City.WorkedTiles)
	{
		if (const FTileState* T = World.GetTile(W))
		{
			Total += EvaluateTileYield(*T, City.OwnerPlayerId);
		}
	}
	Total.Science += City.Population;

	int32 SciPct = 0, GoldPct = 0, ProdPct = 0, CultPct = 0;
	const FPlayerStateSim* Owner = World.Players.IsValidIndex(City.OwnerPlayerId) ? &World.Players[City.OwnerPlayerId] : nullptr;
	const FCivilizationDef* Civ = (Ruleset && Owner) ? Ruleset->FindCivilization(Owner->CivilizationId) : nullptr;

	if (Ruleset)
	{
		for (FName BId : City.Buildings)
		{
			if (const FBuildingDef* BDef = Ruleset->FindBuilding(BId))
			{
				Total += BDef->FlatYields;
				if (BDef->SciencePerTwoPop > 0) Total.Science += (City.Population / 2) * BDef->SciencePerTwoPop;
				SciPct  += BDef->SciencePct;
				GoldPct += BDef->GoldPct;
				ProdPct += BDef->ProdPct;
				CultPct += BDef->CulturePct;

				if (const int32* SpecCount = City.AssignedSpecialists.Find(BId))
				{
					const int32 N = *SpecCount;
					if (N > 0)
					{
						if (BDef->SpecialistType == ESpecialistType::Scientist) Total.Science += N * 3;
						else if (BDef->SpecialistType == ESpecialistType::Engineer) Total.Production += N * 2;
						else if (BDef->SpecialistType == ESpecialistType::Merchant) Total.Gold += N * 2;
						else if (BDef->SpecialistType != ESpecialistType::None) Total.Culture += N * 3;
						// Korea UA (+2 Science/Specialist) & Secularism (+2 Science/Specialist)!
						if (Civ && Civ->SciencePerSpecialist > 0) Total.Science += N * Civ->SciencePerSpecialist;
						if (Owner && Owner->AdoptedPolicies.Contains(TEXT("POL_SECULARISM"))) Total.Science += N * 2;
					}
				}
			}
		}

		if (Owner)
		{
			// Legacy + full policy tree effects
			if (City.bIsCapital && Owner->AdoptedPolicies.Contains(TEXT("POLICY_TRADITION"))) Total.Culture += 3;
			if (Owner->AdoptedPolicies.Contains(TEXT("POLICY_LIBERTY"))) Total.Production += 1;
			if (Owner->AdoptedPolicies.Contains(TEXT("POLICY_PIETY"))) Total.Faith += 1;

			for (FName PId : Owner->AdoptedPolicies)
			{
				if (const FPolicyDef* PD = Ruleset->FindPolicy(PId))
				{
					Total.Food += PD->FoodPerCity;
					Total.Production += PD->ProdPerCity;
					Total.Gold += PD->GoldPerCity;
					Total.Science += PD->SciencePerCity;
					Total.Culture += PD->CulturePerCity;
					Total.Faith += PD->FaithPerCity;
					SciPct += PD->SciencePct;
					if (City.bIsCapital)
					{
						Total.Culture += PD->CapitalCulture;
						Total.Food += PD->CapitalFood;
						Total.Gold += PD->CapitalGold;
						Total.Science += PD->CapitalScience;
					}
				}
			}

			auto ApplyBelief = [&](FName BId)
			{
				if (const FBeliefDef* BD = Ruleset->FindBelief(BId))
				{
					Total.Food += BD->FoodPerCity;
					Total.Production += BD->ProdPerCity;
					Total.Gold += BD->GoldPerCity;
					Total.Science += BD->SciencePerCity;
					Total.Culture += BD->CulturePerCity;
					Total.Faith += BD->FaithPerCity;
					if (City.bIsCapital && BD->CapitalAll > 0)
					{
						Total.Food += BD->CapitalAll; Total.Production += BD->CapitalAll;
						Total.Gold += BD->CapitalAll; Total.Science += BD->CapitalAll;
						Total.Culture += BD->CapitalAll; Total.Faith += BD->CapitalAll;
					}
				}
			};
			if (!Owner->PantheonBelief.IsNone()) ApplyBelief(Owner->PantheonBelief);
			for (FName BId : Owner->ReligionBeliefs) ApplyBelief(BId);

			// Domestic Trade Route food/production deliveries into this city!
			for (const FTradeRouteState& TR : Owner->ActiveTradeRoutes)
			{
				if (TR.DestCityId == City.CityId)
				{
					Total.Food += TR.FoodPerTurn;
					Total.Production += TR.ProdPerTurn;
				}
			}

			// Golden Age (+20% Production & Culture!)
			if (Owner->GoldenAgeTurnsRemaining > 0)
			{
				ProdPct += 20;
				CultPct += 20;
			}
		}

		// Civ passive per-city bonuses (all 114 Lekmod civs!)
		if (Civ)
		{
			Total.Culture += Civ->FreeCulturePerCity;
			if (City.bIsCapital)
			{
				Total.Food += Civ->ExtraCapitalFood;
				Total.Faith += Civ->ExtraCapitalFaith;
				Total.Science += Civ->ExtraCapitalScience;
				Total.Production += Civ->ExtraCapitalProd;
			}
			if (City.OriginalFounderPlayerId != City.OwnerPlayerId)
			{
				Total.Culture += Civ->ConqueredCityCulture;
				Total.Happiness += Civ->ConqueredCityHappiness;
				Total.Production += Civ->ConqueredCityProd;
			}
			if (Civ->ExtraFaithFromForest > 0)
			{
				int32 AdjForest = 0;
				for (const FHexCoord& N : City.Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
				{
					if (const FTileState* NT = World.GetTile(N))
					{
						if (NT->Feature == EFeatureType::Forest && NT->ImprovementId.IsNone()) ++AdjForest;
					}
				}
				if (AdjForest >= 3) Total.Faith += 2;
				else if (AdjForest >= 1) Total.Faith += 1;
			}
		}
	}

	// Apply percentage yield buildings & policies
	if (SciPct > 0)  Total.Science    = (Total.Science    * (100 + SciPct))  / 100;
	if (GoldPct > 0) Total.Gold       = (Total.Gold       * (100 + GoldPct)) / 100;
	if (ProdPct > 0) Total.Production = (Total.Production * (100 + ProdPct)) / 100;
	if (CultPct > 0) Total.Culture    = (Total.Culture    * (100 + CultPct)) / 100;

	City.CachedYields = Total;
	if (Owner) City.OwnerEra = Owner->CurrentEra;
	City.FoodNeededForNextPop = FoodNeededForNextPop(City.Population, World.Options.GameSpeed);
	int32 OwnedTiles = 0;
	for (const FTileState& T : World.Tiles) { if (T.OwnerCityId == City.CityId) ++OwnedTiles; }
	City.CultureNeededForNextBorder = CultureNeededForBorder(OwnedTiles, World.Options.GameSpeed);
	City.bHasNextBorderGrowth = ComputeNextBorderGrowthTile(City, City.NextBorderGrowthHex);
}

bool USocietySimulation::DoesCityMeetBuildingTerrainReq(const FCityState& City, const FBuildingDef& BDef) const
{
	if (BDef.bRequiresCoast)
	{
		bool bHasCoast = false;
		for (const FHexCoord& N : City.Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
		{
			if (const FTileState* NT = World.GetTile(N)) { if (NT->IsWater() && !NT->bIsLake) { bHasCoast = true; break; } }
		}
		if (!bHasCoast) return false;
	}
	if (BDef.bRequiresMountain)
	{
		bool bHasMtn = false;
		const int32 SearchR = BDef.bIsWorldWonder ? 2 : 1;
		for (const FHexCoord& H : City.Coord.GetSpiral(SearchR, World.MapWidth, World.MapHeight, World.bWrapX))
		{
			if (const FTileState* HT = World.GetTile(H)) { if (HT->IsMountain()) { bHasMtn = true; break; } }
		}
		if (!bHasMtn) return false;
	}
	if (BDef.bRequiresDesert)
	{
		bool bHasDes = false;
		for (const FHexCoord& H : City.Coord.GetSpiral(1, World.MapWidth, World.MapHeight, World.bWrapX))
		{
			if (const FTileState* HT = World.GetTile(H)) { if (HT->Terrain == ETerrainType::Desert) { bHasDes = true; break; } }
		}
		if (!bHasDes) return false;
	}
	if (BDef.bRequiresRiver)
	{
		const FTileState* CT = World.GetTile(City.Coord);
		if (!CT || CT->RiverEdgeMask == 0) return false;
	}
	return true;
}

bool USocietySimulation::PickWonderPlacementHex(const FCityState& City, const FBuildingDef& BDef, FHexCoord& OutHex) const
{
	auto IsHexOccupiedByWonder = [&](const FHexCoord& Hex) -> bool
	{
		for (const FWonderPlacement& W : World.Wonders)
		{
			if (W.Coord == Hex) return true;
		}
		return false;
	};

	const FName Rule = BDef.WonderPlacementRule;
	// Mountain wonders (Machu Picchu, Neuschwanstein) MUST sit visually on a Mountain tile within 2 hexes!
	if (Rule == TEXT("Mountain"))
	{
		for (const FHexCoord& H : City.Coord.GetSpiral(2, World.MapWidth, World.MapHeight, World.bWrapX))
		{
			const FTileState* T = World.GetTile(H);
			if (T && T->IsMountain() && !IsHexOccupiedByWonder(H)) { OutHex = H; return true; }
		}
	}
	// Coastal wonders (Colossus, Great Lighthouse, Sydney Opera House, Statue of Liberty, Prora) sit on adjacent coast!
	if (Rule == TEXT("Coast"))
	{
		for (const FHexCoord& H : City.Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
		{
			const FTileState* T = World.GetTile(H);
			if (T && T->IsWater() && !T->bIsLake && !IsHexOccupiedByWonder(H)) { OutHex = H; return true; }
		}
	}
	// Desert / River / Hill / Forest preferred ring-1 tile within city borders (outside direct city walls!)
	int32 BestScore = -9999;
	bool bFound = false;
	for (const FHexCoord& H : City.Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
	{
		const FTileState* T = World.GetTile(H);
		if (!T || T->CityId != INDEX_NONE || IsHexOccupiedByWonder(H)) continue;
		if (T->IsWater() || T->IsMountain()) continue;
		int32 Sc = (T->OwnerCityId == City.CityId) ? 50 : 10;
		if (Rule == TEXT("Desert") && T->Terrain == ETerrainType::Desert) Sc += 120;
		else if (Rule == TEXT("River") && T->RiverEdgeMask != 0) Sc += 120;
		else if (Rule == TEXT("Hill") && T->IsHill()) Sc += 100;
		else if (Rule == TEXT("Forest") && T->Feature == EFeatureType::Forest) Sc += 100;
		if (T->Feature == EFeatureType::None) Sc += 15;
		if (T->ResourceId.IsNone()) Sc += 10;
		if (Sc > BestScore) { BestScore = Sc; OutHex = H; bFound = true; }
	}
	if (bFound) return true;
	OutHex = City.Coord;
	return true;
}

ESocietyCommandResult USocietySimulation::HandleSetCityProduction(const FSocietyCommand& Cmd)
{
	FCityState* City = World.Cities.Find(Cmd.ActorId);
	if (!City || City->OwnerPlayerId != Cmd.PlayerId)
	{
		return ESocietyCommandResult::InvalidCity;
	}
	if (!Ruleset)
	{
		return ESocietyCommandResult::RulesetError;
	}

	const FName PlayerCivId = World.Players.IsValidIndex(Cmd.PlayerId) ? World.Players[Cmd.PlayerId].CivilizationId : NAME_None;

	if (Cmd.ProductionKind == EProductionKind::Unit)
	{
		const FUnitDef* Def = Ruleset->FindUnit(Cmd.TargetDefId);
		if (!Def || !HasTech(Cmd.PlayerId, Def->PrereqTech))
		{
			return ESocietyCommandResult::TechNotAvailable;
		}
		if (!Def->CivilizationRestriction.IsNone() && Def->CivilizationRestriction != PlayerCivId)
		{
			return ESocietyCommandResult::TechNotAvailable;
		}
	}
	else if (Cmd.ProductionKind == EProductionKind::Building || Cmd.ProductionKind == EProductionKind::Wonder)
	{
		const FBuildingDef* Def = Ruleset->FindBuilding(Cmd.TargetDefId);
		if (!Def || !HasTech(Cmd.PlayerId, Def->PrereqTech) || City->Buildings.Contains(Def->Id))
		{
			return ESocietyCommandResult::TechNotAvailable;
		}
		if (!Def->CivilizationRestriction.IsNone() && Def->CivilizationRestriction != PlayerCivId)
		{
			return ESocietyCommandResult::TechNotAvailable;
		}
		if (!DoesCityMeetBuildingTerrainReq(*City, *Def))
		{
			return ESocietyCommandResult::InvalidTarget;
		}
		if (Def->bIsWorldWonder)
		{
			// Global World Wonder uniqueness check!
			for (const FWonderPlacement& W : World.Wonders)
			{
				if (W.WonderId == Def->Id && !W.bUnderConstruction)
				{
					return ESocietyCommandResult::InvalidTarget;
				}
			}
		}
	}
	else
	{
		return ESocietyCommandResult::InvalidTarget;
	}

	// Remove any previous in-progress Wonder blueprint for this city if switching off it
	World.Wonders.RemoveAll([&](const FWonderPlacement& W)
	{
		return W.OwnerCityId == City->CityId && W.bUnderConstruction && W.WonderId != Cmd.TargetDefId;
	});

	City->CurrentProductionKind = Cmd.ProductionKind;
	City->CurrentProductionId = Cmd.TargetDefId;

	// If starting a World Wonder, place its visible construction blueprint at its exact deterministic tile!
	if (const FBuildingDef* WDef = (Cmd.ProductionKind == EProductionKind::Building || Cmd.ProductionKind == EProductionKind::Wonder)
		? Ruleset->FindBuilding(Cmd.TargetDefId) : nullptr)
	{
		if (WDef->bIsWorldWonder)
		{
			City->CurrentProductionKind = EProductionKind::Wonder;
			const bool bAlreadyPlaced = World.Wonders.ContainsByPredicate([&](const FWonderPlacement& W)
			{
				return W.OwnerCityId == City->CityId && W.WonderId == WDef->Id && W.bUnderConstruction;
			});
			if (!bAlreadyPlaced)
			{
				FHexCoord WonderHex;
				if (PickWonderPlacementHex(*City, *WDef, WonderHex))
				{
					FWonderPlacement WP;
					WP.WonderId = WDef->Id;
					WP.VisualStyle = WDef->WonderVisualStyle;
					WP.Coord = WonderHex;
					WP.OwnerCityId = City->CityId;
					WP.OwnerPlayerId = Cmd.PlayerId;
					WP.bUnderConstruction = true;
					WP.YawDeg = static_cast<float>((City->CityId * 67 + WonderHex.X * 29 + WonderHex.Y * 43) % 360);
					World.Wonders.Add(WP);
				}
			}
		}
	}

	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleSetResearch(const FSocietyCommand& Cmd)
{
	FPlayerStateSim& Player = World.Players[Cmd.PlayerId];
	const FTechDef* Tech = Ruleset ? Ruleset->FindTech(Cmd.TargetDefId) : nullptr;
	if (!Tech || Player.UnlockedTechs.Contains(Tech->Id))
	{
		return ESocietyCommandResult::TechNotAvailable;
	}
	for (FName Pre : Tech->Prerequisites)
	{
		if (!Player.UnlockedTechs.Contains(Pre))
		{
			return ESocietyCommandResult::TechNotAvailable;
		}
	}
	Player.CurrentResearchTech = Tech->Id;
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleBuildImprovement(const FSocietyCommand& Cmd)
{
	FUnitState* Worker = World.Units.Find(Cmd.ActorId);
	if (!Worker || Worker->OwnerPlayerId != Cmd.PlayerId || Worker->MovesRemaining60 <= 0)
	{
		return ESocietyCommandResult::InvalidUnit;
	}
	const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(Worker->UnitDefId) : nullptr;
	if (!Def || (!Def->bCanBuildImprovements && !(Def->bCanBuildRoads && Cmd.TargetDefId == TEXT("IMP_ROAD"))))
	{
		return ESocietyCommandResult::InvalidUnit;
	}

	FTileState* Tile = World.GetTile(Worker->Coord);
	if (!Tile || Tile->IsMountain())
	{
		return ESocietyCommandResult::InvalidTarget;
	}

	if (Cmd.TargetDefId == TEXT("IMP_ROAD"))
	{
		Tile->bHasRoad = true;
	}
	else
	{
		// Auto-select authentic improvement (including Lekmod Civ Unique Improvements!) for the tile!
		FName ImpToBuild = Cmd.TargetDefId;
		if (ImpToBuild.IsNone() || ImpToBuild == TEXT("IMP_AUTO") || ImpToBuild == TEXT("IMP_FARM"))
		{
			bool bBuiltUnique = false;
			if (Ruleset && World.Players.IsValidIndex(Cmd.PlayerId) && Tile->ResourceId.IsNone())
			{
				if (const FImprovementDef* UI = Ruleset->FindUniqueImprovementForCiv(World.Players[Cmd.PlayerId].CivilizationId))
				{
					if (HasTech(Cmd.PlayerId, UI->PrereqTech))
					{
						const bool bTerrainOk =
							(UI->TerrainRule == TEXT("AnyLand") && !Tile->IsWater()) ||
							(UI->TerrainRule == TEXT("Hill") && Tile->IsHill()) ||
							(UI->TerrainRule == TEXT("Desert") && Tile->Terrain == ETerrainType::Desert) ||
							(UI->TerrainRule == TEXT("Jungle") && Tile->Feature == EFeatureType::Jungle) ||
							(UI->TerrainRule == TEXT("MarshOrFlood") && (Tile->Feature == EFeatureType::Marsh || Tile->Feature == EFeatureType::FloodPlains)) ||
							(UI->TerrainRule == TEXT("Coast") && Tile->Terrain == ETerrainType::Coast);
						if (bTerrainOk)
						{
							ImpToBuild = UI->Id;
							bBuiltUnique = true;
						}
					}
				}
			}
			if (!bBuiltUnique)
			{
				if (!Tile->ResourceId.IsNone() && Ruleset)
				{
					if (const FResourceDef* RDef = Ruleset->FindResource(Tile->ResourceId))
					{
						if (!RDef->RequiredImprovement.IsNone()) ImpToBuild = RDef->RequiredImprovement;
					}
				}
				else if (Tile->IsHill()) ImpToBuild = TEXT("IMP_MINE");
				else if (Tile->Feature == EFeatureType::Forest) ImpToBuild = TEXT("IMP_LUMBER_MILL");
				else if (ImpToBuild.IsNone() || ImpToBuild == TEXT("IMP_AUTO")) ImpToBuild = TEXT("IMP_FARM");
			}
		}
		Tile->ImprovementId = ImpToBuild;
	}
	Worker->MovesRemaining60 = 0;

	if (Tile->OwnerCityId != INDEX_NONE)
	{
		if (FCityState* City = World.Cities.Find(Tile->OwnerCityId))
		{
			ReassignCityCitizens(*City);
			RecomputeEmpireHappinessAndYields(Cmd.PlayerId);
		}
	}
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleFortifyUnit(const FSocietyCommand& Cmd)
{
	FUnitState* Unit = World.Units.Find(Cmd.ActorId);
	if (!Unit || Unit->OwnerPlayerId != Cmd.PlayerId)
	{
		return ESocietyCommandResult::InvalidUnit;
	}
	Unit->FortifyTurns = FMath::Min(2, Unit->FortifyTurns + 1);
	Unit->MovesRemaining60 = 0;
	Unit->bHasSkippedTurn = true;
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleSkipUnit(const FSocietyCommand& Cmd)
{
	FUnitState* Unit = World.Units.Find(Cmd.ActorId);
	if (!Unit || Unit->OwnerPlayerId != Cmd.PlayerId)
	{
		return ESocietyCommandResult::InvalidUnit;
	}
	Unit->bHasSkippedTurn = true;
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleDeclareWar(const FSocietyCommand& Cmd)
{
	if (!World.Players.IsValidIndex(Cmd.TargetPlayerId) || Cmd.TargetPlayerId == Cmd.PlayerId)
	{
		return ESocietyCommandResult::InvalidTarget;
	}
	if (AreAtWar(Cmd.PlayerId, Cmd.TargetPlayerId))
	{
		return ESocietyCommandResult::AlreadyAtWar;
	}
	World.Players[Cmd.PlayerId].AtWarWithPlayers.AddUnique(Cmd.TargetPlayerId);
	World.Players[Cmd.TargetPlayerId].AtWarWithPlayers.AddUnique(Cmd.PlayerId);
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleOfferPeace(const FSocietyCommand& Cmd)
{
	if (!World.Players.IsValidIndex(Cmd.TargetPlayerId) || !AreAtWar(Cmd.PlayerId, Cmd.TargetPlayerId))
	{
		return ESocietyCommandResult::NotAtWar;
	}
	World.Players[Cmd.PlayerId].AtWarWithPlayers.Remove(Cmd.TargetPlayerId);
	World.Players[Cmd.TargetPlayerId].AtWarWithPlayers.Remove(Cmd.PlayerId);
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleEndTurn(const FSocietyCommand& Cmd)
{
	World.Players[Cmd.PlayerId].bTurnReady = true;
	CheckAllPlayersReadyAndAdvance();
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleUnreadyTurn(const FSocietyCommand& Cmd)
{
	World.Players[Cmd.PlayerId].bTurnReady = false;
	return ESocietyCommandResult::Success;
}

void USocietySimulation::ClaimAncientRuin(int32 PlayerId, FUnitState& Unit, FTileState& Tile)
{
	Tile.bHasAncientRuin = false;
	FPlayerStateSim& Player = World.Players[PlayerId];

	// Lekmod v35.4 ruin rules:
	// - Heal + 4 Faith if unit < 60 HP
	// - Culture (+20) only on Turn >= 12
	// - Map Ruin reveals all tiles within 5 hexes
	// - Gold (+65), Population (+1), or Ancient Tech
	if (Unit.Health < 60)
	{
		Unit.Health = 100;
		Player.Faith += 4;
		PushNotification(PlayerId, TEXT("Ancient Ruin: Unit fully healed & +4 Faith!"));
		return;
	}

	const int32 Roll = World.Rng.NextRange(0, (World.CurrentTurn >= 12) ? 4 : 3);
	if (Roll == 0)
	{
		Player.Gold += 65;
		PushNotification(PlayerId, TEXT("Ancient Ruin: Found a treasure cache (+65 Gold)!"));
	}
	else if (Roll == 1)
	{
		// Lekmod Map Ruin: reveals all tiles within 5 hexes
		for (const FHexCoord& Hex : Tile.Coord.GetSpiral(5, World.MapWidth, World.MapHeight, World.bWrapX))
		{
			const int32 Idx = World.GetTileIndex(Hex);
			if (Idx != INDEX_NONE && World.GetVisibility(PlayerId, Idx) == ETileVisibility::Unexplored)
			{
				World.SetVisibility(PlayerId, Idx, ETileVisibility::Explored);
			}
		}
		PushNotification(PlayerId, TEXT("Ancient Ruin: Crude map reveals surrounding lands (5-tile radius)!"));
	}
	else if (Roll == 2)
	{
		// +1 Population in first owned city (or +50 Gold if no city yet)
		bool bGrew = false;
		for (TPair<int32, FCityState>& Pair : World.Cities)
		{
			if (Pair.Value.OwnerPlayerId == PlayerId)
			{
				++Pair.Value.Population;
				ReassignCityCitizens(Pair.Value);
				PushNotification(PlayerId, FString::Printf(TEXT("Ancient Ruin: Survivors joined %s (+1 Population)!"), *Pair.Value.Name));
				bGrew = true;
				break;
			}
		}
		if (!bGrew)
		{
			Player.Gold += 50;
			PushNotification(PlayerId, TEXT("Ancient Ruin: Ancient artifacts (+50 Gold)!"));
		}
	}
	else if (Roll == 3 && Ruleset)
	{
		// Free available Ancient Tech
		bool bFoundTech = false;
		for (const TPair<FName, FTechDef>& Pair : Ruleset->GetAllTechs())
		{
			if (Pair.Value.Era == TEXT("ERA_ANCIENT") && !Player.UnlockedTechs.Contains(Pair.Key))
			{
				bool bPrereqsOk = true;
				for (FName Pre : Pair.Value.Prerequisites)
				{
					if (!Player.UnlockedTechs.Contains(Pre)) { bPrereqsOk = false; break; }
				}
				if (bPrereqsOk)
				{
					Player.UnlockedTechs.Add(Pair.Key);
					PushNotification(PlayerId, FString::Printf(TEXT("Ancient Ruin: Discovered secrets of %s!"), *Pair.Value.DisplayName));
					bFoundTech = true;
					break;
				}
			}
		}
		if (!bFoundTech)
		{
			Player.Gold += 60;
			PushNotification(PlayerId, TEXT("Ancient Ruin: Ancient treasury (+60 Gold)!"));
		}
	}
	else
	{
		Player.Culture += 20;
		PushNotification(PlayerId, TEXT("Ancient Ruin: Cultural artifacts (+20 Culture)!"));
	}
}

ESocietyCommandResult USocietySimulation::HandlePurchaseWithGold(const FSocietyCommand& Cmd)
{
	FCityState* City = World.Cities.Find(Cmd.ActorId);
	if (!City || City->OwnerPlayerId != Cmd.PlayerId || !Ruleset)
	{
		return ESocietyCommandResult::InvalidCity;
	}
	FPlayerStateSim& Player = World.Players[Cmd.PlayerId];

	if (Cmd.ProductionKind == EProductionKind::Unit)
	{
		const FUnitDef* Def = Ruleset->FindUnit(Cmd.TargetDefId);
		if (!Def || !HasTech(Cmd.PlayerId, Def->PrereqTech)) return ESocietyCommandResult::TechNotAvailable;
		const int32 GoldCost = Ruleset->ScaleQuickCost(Def->ProductionCostQuick, World.Options.GameSpeed) * 4;
		if (Player.Gold < GoldCost) return ESocietyCommandResult::MissingResource;
		if (SpawnUnit(Cmd.PlayerId, Def->Id, City->Coord) == INDEX_NONE) return ESocietyCommandResult::BlockedBy1UPT;
		Player.Gold -= GoldCost;
		RecomputeVisibility(Cmd.PlayerId);
		return ESocietyCommandResult::Success;
	}
	else if (Cmd.ProductionKind == EProductionKind::Building)
	{
		const FBuildingDef* Def = Ruleset->FindBuilding(Cmd.TargetDefId);
		if (!Def || Def->bIsWorldWonder || !HasTech(Cmd.PlayerId, Def->PrereqTech) || City->Buildings.Contains(Def->Id))
			return ESocietyCommandResult::TechNotAvailable;
		const int32 GoldCost = Ruleset->ScaleQuickCost(Def->ProductionCostQuick, World.Options.GameSpeed) * 4;
		if (Player.Gold < GoldCost) return ESocietyCommandResult::MissingResource;
		Player.Gold -= GoldCost;
		City->Buildings.AddUnique(Def->Id);
		City->MaxHealth += Def->CityHPBonus;
		City->Health += Def->CityHPBonus;
		ReassignCityCitizens(*City);
		return ESocietyCommandResult::Success;
	}
	return ESocietyCommandResult::InvalidTarget;
}

ESocietyCommandResult USocietySimulation::HandleCityBombard(const FSocietyCommand& Cmd)
{
	FCityState* City = World.Cities.Find(Cmd.ActorId);
	if (!City || City->OwnerPlayerId != Cmd.PlayerId || City->bHasAttackedThisTurn)
	{
		return ESocietyCommandResult::InvalidCity;
	}
	const int32 Dist = FHexCoord::WrappedDistance(City->Coord, Cmd.TargetHex, World.MapWidth, World.bWrapX);
	if (Dist < 1 || Dist > 2) return ESocietyCommandResult::InvalidTarget;

	FTileState* TargetTile = World.GetTile(Cmd.TargetHex);
	if (!TargetTile) return ESocietyCommandResult::InvalidTarget;

	// Allow bombarding either an enemy military unit OR a Barbarian Encampment within 2 hexes!
	FUnitState* Defender = (TargetTile->MilitaryUnitId != INDEX_NONE) ? World.Units.Find(TargetTile->MilitaryUnitId) : nullptr;
	if (Defender && Defender->OwnerPlayerId == Cmd.PlayerId) Defender = nullptr;

	if (!Defender && !TargetTile->bHasBarbarianCamp)
	{
		return ESocietyCommandResult::InvalidTarget;
	}

	City->bHasAttackedThisTurn = true;
	if (Defender)
	{
		const FUnitDef* DefDef = Ruleset ? Ruleset->FindUnit(Defender->UnitDefId) : nullptr;
		const int32 CityStr100 = ComputeCityCombatStrength(*City) * 100;
		const int32 DefStr100 = (DefDef ? DefDef->CombatStrength : 8) * 100;
		const int32 Dmg = ComputeCivVCombatDamage(CityStr100, DefStr100, 0.90f + World.Rng.NextFloat01() * 0.20f);
		Defender->Health = FMath::Max(0, Defender->Health - Dmg);
		if (Defender->Health <= 0)
		{
			DestroyUnit(Defender->UnitId);
		}
		PushNotification(Cmd.PlayerId, FString::Printf(TEXT("%s bombarded enemy unit (-%d HP)!"), *City->Name, Dmg));
	}
	else if (TargetTile->bHasBarbarianCamp)
	{
		// City bombard destroys an undefended Barbarian Encampment within range 2 and claims gold bounty!
		TargetTile->bHasBarbarianCamp = false;
		if (World.Players.IsValidIndex(Cmd.PlayerId))
		{
			World.Players[Cmd.PlayerId].Gold += 25;
		}
		PushNotification(Cmd.PlayerId, FString::Printf(TEXT("%s bombarded & cleared Barbarian Encampment (+25 Gold)!"), *City->Name));
	}
	RecomputeVisibility(INDEX_NONE);
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleAdoptPolicy(const FSocietyCommand& Cmd)
{
	FPlayerStateSim& Player = World.Players[Cmd.PlayerId];
	if (Cmd.TargetDefId.IsNone() || Player.AdoptedPolicies.Contains(Cmd.TargetDefId))
	{
		return ESocietyCommandResult::InvalidTarget;
	}

	const FPolicyDef* PDef = Ruleset ? Ruleset->FindPolicy(Cmd.TargetDefId) : nullptr;
	if (PDef)
	{
		if (!PDef->PrereqPolicy.IsNone() && !Player.AdoptedPolicies.Contains(PDef->PrereqPolicy))
		{
			return ESocietyCommandResult::TechNotAvailable;
		}
		const FPolicyBranchDef* Br = Ruleset->FindPolicyBranch(PDef->BranchId);
		if (Br && Br->bIsIdeology && Player.AdoptedIdeology != Br->Id)
		{
			return ESocietyCommandResult::TechNotAvailable;
		}
	}

	if (Player.Culture < Player.NextPolicyCultureCost)
	{
		return ESocietyCommandResult::MissingResource;
	}
	Player.Culture -= Player.NextPolicyCultureCost;
	Player.AdoptedPolicies.Add(Cmd.TargetDefId);
	Player.NextPolicyCultureCost = ComputeNextPolicyCost(Player);

	// Helper to spawn near capital
	auto SpawnNearCapital = [&](FName UnitId)
	{
		for (const TPair<int32, FCityState>& Pair : World.Cities)
		{
			if (Pair.Value.OwnerPlayerId == Cmd.PlayerId && Pair.Value.bIsCapital)
			{
				if (SpawnUnit(Cmd.PlayerId, UnitId, Pair.Value.Coord) == INDEX_NONE)
				{
					for (const FHexCoord& N : Pair.Value.Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
					{
						if (SpawnUnit(Cmd.PlayerId, UnitId, N) != INDEX_NONE) break;
					}
				}
				break;
			}
		}
	};

	if (PDef)
	{
		if (PDef->bFreeWorker)  SpawnNearCapital(TEXT("UNIT_WORKER"));
		if (PDef->bFreeSettler) SpawnNearCapital(TEXT("UNIT_SETTLER"));
		if (!PDef->FreeGreatPerson.IsNone()) SpawnNearCapital(PDef->FreeGreatPerson);
		if (PDef->bTriggerGoldenAge)
		{
			const FCivilizationDef* Civ = Ruleset ? Ruleset->FindCivilization(Player.CivilizationId) : nullptr;
			const int32 GADur = (Civ && Civ->GoldenAgeDurationBonusPercent > 0) ? (8 * (100 + Civ->GoldenAgeDurationBonusPercent) / 100) : 8;
			Player.GoldenAgeTurnsRemaining += GADur;
		}
		// Check Branch Finisher rewards!
		if (const FPolicyBranchDef* Br = Ruleset->FindPolicyBranch(PDef->BranchId))
		{
			bool bAllAdopted = true;
			for (FName Id : Br->PolicyIds) { if (!Player.AdoptedPolicies.Contains(Id)) { bAllAdopted = false; break; } }
			if (bAllAdopted)
			{
				if (Br->Id == TEXT("BRANCH_TRADITION"))
				{
					int32 Count = 0;
					for (TPair<int32, FCityState>& Pair : World.Cities)
					{
						if (Pair.Value.OwnerPlayerId == Cmd.PlayerId && Count < 4) { Pair.Value.Buildings.AddUnique(TEXT("BLDG_AQUEDUCT")); ++Count; }
					}
					PushNotification(Cmd.PlayerId, TEXT("Tradition Completed: Free Aqueducts in your first 4 cities!"));
				}
				else if (Br->Id == TEXT("BRANCH_LIBERTY"))
				{
					SpawnNearCapital(TEXT("UNIT_GREAT_SCIENTIST"));
					PushNotification(Cmd.PlayerId, TEXT("Liberty Completed: Free Great Scientist spawned at Capital!"));
				}
				else if (Br->Id == TEXT("BRANCH_PIETY"))
				{
					SpawnNearCapital(TEXT("UNIT_GREAT_PROPHET"));
					PushNotification(Cmd.PlayerId, TEXT("Piety Completed: Free Great Prophet spawned at Capital!"));
				}
			}
		}
	}

	for (TPair<int32, FCityState>& Pair : World.Cities)
	{
		if (Pair.Value.OwnerPlayerId == Cmd.PlayerId) ReassignCityCitizens(Pair.Value);
	}
	RecomputeEmpireHappinessAndYields(Cmd.PlayerId);
	PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Adopted Policy: %s"), PDef ? *PDef->DisplayName : *Cmd.TargetDefId.ToString()));
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleBuyTile(const FSocietyCommand& Cmd)
{
	FCityState* City = World.Cities.Find(Cmd.ActorId);
	if (!City || City->OwnerPlayerId != Cmd.PlayerId) return ESocietyCommandResult::InvalidCity;
	FTileState* Tile = World.GetTile(Cmd.TargetHex);
	if (!Tile || Tile->OwnerPlayerId != INDEX_NONE || Tile->IsMountain()) return ESocietyCommandResult::InvalidTarget;
	if (FHexCoord::WrappedDistance(City->Coord, Tile->Coord, World.MapWidth, World.bWrapX) > 3) return ESocietyCommandResult::InvalidTarget;

	bool bAdjOwn = false;
	for (const FHexCoord& N : Tile->Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
	{
		if (const FTileState* NT = World.GetTile(N))
		{
			if (NT->OwnerPlayerId == Cmd.PlayerId) { bAdjOwn = true; break; }
		}
	}
	if (!bAdjOwn) return ESocietyCommandResult::InvalidTarget;

	const int32 Cost = ComputeTileBuyCost(*City, Tile->Coord);
	FPlayerStateSim& Player = World.Players[Cmd.PlayerId];
	if (Player.Gold < Cost) return ESocietyCommandResult::MissingResource;

	Player.Gold -= Cost;
	Tile->OwnerPlayerId = Cmd.PlayerId;
	Tile->OwnerCityId = City->CityId;
	++City->TilesBoughtCount;
	ReassignCityCitizens(*City);
	RecomputeEmpireHappinessAndYields(Cmd.PlayerId);
	RecomputeVisibility(Cmd.PlayerId);
	PushNotification(Cmd.PlayerId, FString::Printf(TEXT("%s purchased new territory (-%d Gold)"), *City->Name, Cost));
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleToggleWorkTile(const FSocietyCommand& Cmd)
{
	FCityState* City = World.Cities.Find(Cmd.ActorId);
	if (!City || City->OwnerPlayerId != Cmd.PlayerId) return ESocietyCommandResult::InvalidCity;
	if (Cmd.TargetHex == City->Coord) return ESocietyCommandResult::InvalidTarget;
	const FTileState* Tile = World.GetTile(Cmd.TargetHex);
	if (!Tile || Tile->OwnerPlayerId != Cmd.PlayerId || Tile->IsMountain()) return ESocietyCommandResult::InvalidTarget;
	if (FHexCoord::WrappedDistance(City->Coord, Tile->Coord, World.MapWidth, World.bWrapX) > 3) return ESocietyCommandResult::InvalidTarget;

	if (City->LockedTiles.Contains(Tile->Coord))
	{
		City->LockedTiles.Remove(Tile->Coord);
	}
	else
	{
		int32 TotalSpecs = 0;
		for (const TPair<FName, int32>& SP : City->AssignedSpecialists) TotalSpecs += SP.Value;
		const int32 MaxTiles = FMath::Max(0, City->Population - TotalSpecs);
		if (MaxTiles <= 0) return ESocietyCommandResult::MissingResource;
		while (City->LockedTiles.Num() >= MaxTiles && City->LockedTiles.Num() > 0)
		{
			City->LockedTiles.RemoveAt(0);
		}
		City->LockedTiles.Add(Tile->Coord);
	}
	ReassignCityCitizens(*City);
	RecomputeEmpireHappinessAndYields(Cmd.PlayerId);
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleSetCityFocus(const FSocietyCommand& Cmd)
{
	FCityState* City = World.Cities.Find(Cmd.ActorId);
	if (!City || City->OwnerPlayerId != Cmd.PlayerId) return ESocietyCommandResult::InvalidCity;
	if (Cmd.TargetPlayerId < 0)
	{
		// Reset all manually locked tiles!
		City->LockedTiles.Reset();
		City->Focus = ECityFocus::Default;
	}
	else
	{
		City->Focus = static_cast<ECityFocus>(FMath::Clamp(Cmd.TargetPlayerId, 0, 6));
	}
	ReassignCityCitizens(*City);
	RecomputeEmpireHappinessAndYields(Cmd.PlayerId);
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleAssignSpecialist(const FSocietyCommand& Cmd)
{
	FCityState* City = World.Cities.Find(Cmd.ActorId);
	if (!City || City->OwnerPlayerId != Cmd.PlayerId || !Ruleset) return ESocietyCommandResult::InvalidCity;
	const FBuildingDef* BDef = Ruleset->FindBuilding(Cmd.TargetDefId);
	if (!BDef || !City->Buildings.Contains(BDef->Id) || BDef->SpecialistSlots <= 0) return ESocietyCommandResult::InvalidTarget;

	int32& Count = City->AssignedSpecialists.FindOrAdd(BDef->Id);
	const int32 Delta = (Cmd.TargetPlayerId >= 0) ? 1 : -1;
	int32 TotalSpecs = 0;
	for (const TPair<FName, int32>& SP : City->AssignedSpecialists) TotalSpecs += SP.Value;

	if (Delta > 0)
	{
		if (Count >= BDef->SpecialistSlots || TotalSpecs >= City->Population) return ESocietyCommandResult::MissingResource;
		++Count;
	}
	else
	{
		if (Count <= 0) return ESocietyCommandResult::InvalidTarget;
		--Count;
	}
	City->bManualSpecialists = true;
	ReassignCityCitizens(*City);
	RecomputeEmpireHappinessAndYields(Cmd.PlayerId);
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleAdoptIdeology(const FSocietyCommand& Cmd)
{
	FPlayerStateSim& Player = World.Players[Cmd.PlayerId];
	if (!Ruleset) return ESocietyCommandResult::RulesetError;
	const FPolicyBranchDef* Br = Ruleset->FindPolicyBranch(Cmd.TargetDefId);
	if (!Br || !Br->bIsIdeology) return ESocietyCommandResult::InvalidTarget;
	Player.AdoptedIdeology = Br->Id;
	PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Adopted Ideology: %s!"), *Br->DisplayName));
	RecomputeEmpireHappinessAndYields(Cmd.PlayerId);
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleChooseBelief(const FSocietyCommand& Cmd)
{
	FPlayerStateSim& Player = World.Players[Cmd.PlayerId];
	const FBeliefDef* BDef = Ruleset ? Ruleset->FindBelief(Cmd.TargetDefId) : nullptr;
	if (!BDef) return ESocietyCommandResult::InvalidTarget;

	if (BDef->Category == TEXT("Pantheon"))
	{
		if (!Player.PantheonBelief.IsNone()) return ESocietyCommandResult::InvalidTarget;
		if (Player.Faith < Player.NextPantheonFaithCost) return ESocietyCommandResult::MissingResource;
		Player.Faith -= Player.NextPantheonFaithCost;
		Player.PantheonBelief = BDef->Id;
		Player.NextPantheonFaithCost += 5;
		PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Founded Pantheon: %s!"), *BDef->DisplayName));
	}
	else
	{
		if (Player.PantheonBelief.IsNone() || Player.ReligionBeliefs.Contains(BDef->Id)) return ESocietyCommandResult::InvalidTarget;
		if (Player.ReligionName.IsEmpty())
		{
			if (Player.Faith < Player.NextProphetFaithCost) return ESocietyCommandResult::MissingResource;
			Player.Faith -= Player.NextProphetFaithCost;
			Player.NextProphetFaithCost += 67;
			Player.ReligionName = Cmd.CustomText.IsEmpty() ? FString::Printf(TEXT("Faith of %s"), *Player.DisplayName) : Cmd.CustomText;
		}
		else if (Player.ReligionBeliefs.Num() >= 4)
		{
			return ESocietyCommandResult::InvalidTarget;
		}
		Player.ReligionBeliefs.Add(BDef->Id);
		PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Religion Belief Adopted: %s!"), *BDef->DisplayName));
	}

	for (TPair<int32, FCityState>& Pair : World.Cities)
	{
		if (Pair.Value.OwnerPlayerId == Cmd.PlayerId) ReassignCityCitizens(Pair.Value);
	}
	RecomputeEmpireHappinessAndYields(Cmd.PlayerId);
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandlePurchaseWithFaith(const FSocietyCommand& Cmd)
{
	FCityState* City = World.Cities.Find(Cmd.ActorId);
	if (!City || City->OwnerPlayerId != Cmd.PlayerId || !Ruleset) return ESocietyCommandResult::InvalidCity;
	FPlayerStateSim& Player = World.Players[Cmd.PlayerId];

	if (Cmd.ProductionKind == EProductionKind::Building)
	{
		const FBuildingDef* BDef = Ruleset->FindBuilding(Cmd.TargetDefId);
		if (!BDef || !BDef->bFaithPurchasable || City->Buildings.Contains(BDef->Id)) return ESocietyCommandResult::InvalidTarget;
		const int32 FaithCost = Ruleset->ScaleQuickCost(BDef->ProductionCostQuick, World.Options.GameSpeed);
		if (Player.Faith < FaithCost) return ESocietyCommandResult::MissingResource;
		Player.Faith -= FaithCost;
		City->Buildings.AddUnique(BDef->Id);
		ReassignCityCitizens(*City);
		RecomputeEmpireHappinessAndYields(Cmd.PlayerId);
		PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Purchased %s with Faith in %s!"), *BDef->DisplayName, *City->Name));
		return ESocietyCommandResult::Success;
	}
	else if (Cmd.ProductionKind == EProductionKind::Unit)
	{
		const FUnitDef* UDef = Ruleset->FindUnit(Cmd.TargetDefId);
		if (!UDef) return ESocietyCommandResult::InvalidTarget;
		const bool bIsGP = UDef->Id.ToString().StartsWith(TEXT("UNIT_GREAT_"));
		const int32 FaithCost = bIsGP ? 670 : 134;
		if (Player.Faith < FaithCost) return ESocietyCommandResult::MissingResource;
		if (SpawnUnit(Cmd.PlayerId, UDef->Id, City->Coord) == INDEX_NONE) return ESocietyCommandResult::BlockedBy1UPT;
		Player.Faith -= FaithCost;
		RecomputeVisibility(Cmd.PlayerId);
		PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Purchased %s with Faith in %s!"), *UDef->DisplayName, *City->Name));
		return ESocietyCommandResult::Success;
	}
	return ESocietyCommandResult::InvalidTarget;
}

ESocietyCommandResult USocietySimulation::HandleEstablishTradeRoute(const FSocietyCommand& Cmd)
{
	FUnitState* Unit = World.Units.Find(Cmd.ActorId);
	if (!Unit || Unit->OwnerPlayerId != Cmd.PlayerId) return ESocietyCommandResult::InvalidUnit;
	const bool bIsCaravan = (Unit->UnitDefId == TEXT("UNIT_CARAVAN"));
	const bool bIsCargo   = (Unit->UnitDefId == TEXT("UNIT_CARGO_SHIP"));
	if (!bIsCaravan && !bIsCargo) return ESocietyCommandResult::InvalidUnit;

	FPlayerStateSim& Player = World.Players[Cmd.PlayerId];
	Player.MaxTradeRoutes = ComputeMaxTradeRoutes(Player);
	if (Player.ActiveTradeRoutes.Num() >= Player.MaxTradeRoutes) return ESocietyCommandResult::MissingResource;

	const FCityState* DestCity = World.Cities.Find(Cmd.TargetPlayerId);
	if (!DestCity) return ESocietyCommandResult::InvalidTarget;

	// Find origin city (city at unit tile or closest owned city)
	int32 OriginCityId = INDEX_NONE;
	if (const FTileState* T = World.GetTile(Unit->Coord)) OriginCityId = T->CityId;
	if (OriginCityId == INDEX_NONE)
	{
		for (const TPair<int32, FCityState>& Pair : World.Cities)
		{
			if (Pair.Value.OwnerPlayerId == Cmd.PlayerId && Pair.Key != DestCity->CityId) { OriginCityId = Pair.Key; break; }
		}
	}
	if (OriginCityId == INDEX_NONE || OriginCityId == DestCity->CityId) return ESocietyCommandResult::InvalidTarget;

	const FCivilizationDef* Civ = Ruleset ? Ruleset->FindCivilization(Player.CivilizationId) : nullptr;
	FTradeRouteState Route;
	Route.RouteId = World.NextTradeRouteId++;
	Route.OwnerPlayerId = Cmd.PlayerId;
	Route.OriginCityId = OriginCityId;
	Route.DestCityId = DestCity->CityId;
	Route.bIsSea = bIsCargo;
	Route.TurnsRemaining = 20;
	const int32 SeaMult = bIsCargo ? 2 : 1;

	if (DestCity->OwnerPlayerId == Cmd.PlayerId)
	{
		// Domestic Food or Production route!
		Route.RouteKind = (Cmd.TargetDefId == TEXT("PROD")) ? TEXT("PROD") : TEXT("FOOD");
		if (Route.RouteKind == TEXT("PROD")) Route.ProdPerTurn = 4 * SeaMult;
		else Route.FoodPerTurn = 4 * SeaMult;
	}
	else
	{
		// International Gold & Science route!
		Route.RouteKind = TEXT("GOLD");
		Route.GoldPerTurn = 5 * SeaMult + (Civ ? Civ->ExtraTradeRouteGold : 0);
		Route.SciencePerTurn = 2;
	}

	Player.ActiveTradeRoutes.Add(Route);
	DestroyUnit(Unit->UnitId);
	for (TPair<int32, FCityState>& Pair : World.Cities)
	{
		if (Pair.Value.OwnerPlayerId == Cmd.PlayerId) ReassignCityCitizens(Pair.Value);
	}
	RecomputeEmpireHappinessAndYields(Cmd.PlayerId);
	PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Trade Route established to %s!"), *DestCity->Name));
	CheckCityStateQuestCompletion(Cmd.PlayerId, ECityStateQuestType::SendTradeRoute, NAME_None, DestCity->Coord, DestCity->CityId);
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleActivateGreatPerson(const FSocietyCommand& Cmd)
{
	FUnitState* GP = World.Units.Find(Cmd.ActorId);
	if (!GP || GP->OwnerPlayerId != Cmd.PlayerId) return ESocietyCommandResult::InvalidUnit;
	FPlayerStateSim& Player = World.Players[Cmd.PlayerId];
	const FName UId = GP->UnitDefId;

	if (UId == TEXT("UNIT_GREAT_SCIENTIST"))
	{
		const int32 BulbSci = FMath::Max(80, Player.LastTurnYields.Science * 6);
		Player.CurrentResearchProgress += BulbSci;
		PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Great Scientist discovered technology (+%d Science)!"), BulbSci));
	}
	else if (UId == TEXT("UNIT_GREAT_ENGINEER"))
	{
		FCityState* BestCity = nullptr;
		int32 BestDist = 9999;
		for (TPair<int32, FCityState>& Pair : World.Cities)
		{
			if (Pair.Value.OwnerPlayerId != Cmd.PlayerId) continue;
			const int32 D = FHexCoord::WrappedDistance(GP->Coord, Pair.Value.Coord, World.MapWidth, World.bWrapX);
			if (D < BestDist) { BestDist = D; BestCity = &Pair.Value; }
		}
		if (BestCity)
		{
			const int32 HurryProd = 180 + BestCity->Population * 20;
			BestCity->ProductionStored += HurryProd;
			PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Great Engineer hurried production in %s (+%d Prod)!"), *BestCity->Name, HurryProd));
		}
	}
	else if (UId == TEXT("UNIT_GREAT_MERCHANT"))
	{
		Player.Gold += 350;
		PushNotification(Cmd.PlayerId, TEXT("Great Merchant completed Trade Mission (+350 Gold)!"));
	}
	else if (UId == TEXT("UNIT_GREAT_WRITER"))
	{
		const int32 Cult = FMath::Max(60, Player.LastTurnYields.Culture * 8);
		Player.Culture += Cult;
		PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Great Writer published Political Treatise (+%d Culture)!"), Cult));
	}
	else if (UId == TEXT("UNIT_GREAT_ARTIST"))
	{
		const FCivilizationDef* Civ = Ruleset ? Ruleset->FindCivilization(Player.CivilizationId) : nullptr;
		const int32 GADur = (Civ && Civ->GoldenAgeDurationBonusPercent > 0) ? (8 * (100 + Civ->GoldenAgeDurationBonusPercent) / 100) : 8;
		Player.GoldenAgeTurnsRemaining += GADur;
		PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Great Artist triggered a %d-turn Golden Age!"), GADur));
	}
	else if (UId == TEXT("UNIT_GREAT_MUSICIAN"))
	{
		Player.Culture += 120;
		Player.TourismPerTurn += 8;
		PushNotification(Cmd.PlayerId, TEXT("Great Musician performed Concert Tour (+120 Culture, +8 Tourism)!"));
	}
	else if (UId == TEXT("UNIT_GREAT_PROPHET"))
	{
		if (FTileState* T = World.GetTile(GP->Coord)) T->ImprovementId = TEXT("IMP_HOLY_SITE");
		Player.Faith += 100;
		PushNotification(Cmd.PlayerId, TEXT("Great Prophet consecrated a Holy Site (+6 Faith/turn)!"));
	}
	else if (UId == TEXT("UNIT_GREAT_GENERAL"))
	{
		if (FTileState* T = World.GetTile(GP->Coord)) T->ImprovementId = TEXT("IMP_CITADEL");
		Player.Gold += 50;
		PushNotification(Cmd.PlayerId, TEXT("Great General constructed a Citadel!"));
	}
	else
	{
		return ESocietyCommandResult::InvalidUnit;
	}

	DestroyUnit(GP->UnitId);
	RecomputeEmpireHappinessAndYields(Cmd.PlayerId);
	return ESocietyCommandResult::Success;
}

void USocietySimulation::ProcessAITurn(int32 PlayerId)
{
	if (!World.Players.IsValidIndex(PlayerId) || !World.Players[PlayerId].bIsAlive || World.Players[PlayerId].bIsHuman)
	{
		return;
	}
	FPlayerStateSim& AI = World.Players[PlayerId];

	// 1. Pick research if idle
	if (AI.CurrentResearchTech.IsNone() && Ruleset)
	{
		for (const TPair<FName, FTechDef>& Pair : Ruleset->GetAllTechs())
		{
			if (AI.UnlockedTechs.Contains(Pair.Key)) continue;
			bool bOk = true;
			for (FName Pre : Pair.Value.Prerequisites)
			{
				if (!AI.UnlockedTechs.Contains(Pre)) { bOk = false; break; }
			}
			if (bOk)
			{
				AI.CurrentResearchTech = Pair.Key;
				break;
			}
		}
	}

	// 2. Move AI units (settle Turn 1 capital, explore ruins, wander defensively)
	TArray<int32> UnitIds;
	for (const TPair<int32, FUnitState>& Pair : World.Units)
	{
		if (Pair.Value.OwnerPlayerId == PlayerId) UnitIds.Add(Pair.Key);
	}
	for (int32 UId : UnitIds)
	{
		const FUnitState* U = World.Units.Find(UId);
		if (!U) continue;
		const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(U->UnitDefId) : nullptr;
		if (!Def) continue;

		if (Def->bCanFoundCity)
		{
			FSocietyCommand FC;
			FC.PlayerId = PlayerId;
			FC.Type = ESocietyCommandType::FoundCity;
			FC.ActorId = UId;
			if (HandleFoundCity(FC) == ESocietyCommandResult::Success)
			{
				continue;
			}
		}

		// Move 1 random reachable step
		const TArray<FHexCoord> Reach = GetReachableHexes(UId);
		if (Reach.Num() > 0)
		{
			FSocietyCommand MC;
			MC.PlayerId = PlayerId;
			MC.Type = ESocietyCommandType::MoveUnit;
			MC.ActorId = UId;
			MC.TargetHex = Reach[World.Rng.NextRange(0, Reach.Num() - 1)];
			HandleMoveUnit(MC);
		}
	}

	// 3. Ensure AI cities have production queued
	for (TPair<int32, FCityState>& Pair : World.Cities)
	{
		if (Pair.Value.OwnerPlayerId == PlayerId && Pair.Value.CurrentProductionId.IsNone())
		{
			Pair.Value.CurrentProductionKind = EProductionKind::Unit;
			Pair.Value.CurrentProductionId = TEXT("UNIT_WARRIOR");
		}
	}
}

void USocietySimulation::CheckAllPlayersReadyAndAdvance()
{
	if (World.Options.TurnMode == ETurnMode::Sequential)
	{
		ProcessPlayerTurnEnd(World.ActiveSequentialPlayerId);
		int32 Next = (World.ActiveSequentialPlayerId + 1) % World.Players.Num();
		if (Next == 0)
		{
			++World.CurrentTurn;
		}
		World.ActiveSequentialPlayerId = Next;
		World.Players[Next].bTurnReady = false;
		return;
	}

	// Simultaneous / Hybrid: advance once all alive human players are ready
	for (const FPlayerStateSim& P : World.Players)
	{
		if (P.bIsAlive && P.bIsHuman && !P.bTurnReady)
		{
			return;
		}
	}
	AdvanceTurn();
}

void USocietySimulation::ForceAdvanceTurn()
{
	AdvanceTurn();
	++World.StateRevision;
}

void USocietySimulation::AdvanceTurn()
{
	TArray<int32> Order;
	for (int32 i = 0; i < World.Players.Num(); ++i)
	{
		if (World.Players[i].bIsAlive)
		{
			Order.Add(i);
		}
	}

	// Lekmod option: Randomized Player Activation Order prevents slot-0 winning wonder ties
	if (World.Options.bRandomizedPlayerActivationOrder && Order.Num() > 1)
	{
		for (int32 i = Order.Num() - 1; i > 0; --i)
		{
			const int32 j = World.Rng.NextRange(0, i);
			Order.Swap(i, j);
		}
	}

	for (int32 PlayerId : Order)
	{
		if (!World.Players[PlayerId].bIsHuman)
		{
			ProcessAITurn(PlayerId);
		}
		ProcessPlayerTurnEnd(PlayerId);
	}

	++World.CurrentTurn;

	// Reset ready flags & unit moves for new turn
	for (FPlayerStateSim& P : World.Players)
	{
		P.bTurnReady = false;
	}
	const int32 Denom = Ruleset ? Ruleset->GetMovementDenominator() : 60;
	for (TPair<int32, FUnitState>& Pair : World.Units)
	{
		FUnitState& Unit = Pair.Value;
		const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(Unit.UnitDefId) : nullptr;
		const FPlayerStateSim& Owner = World.Players[Unit.OwnerPlayerId];
		const FCivilizationDef* Civ = Ruleset ? Ruleset->FindCivilization(Owner.CivilizationId) : nullptr;

		// Carthage mountain end-turn damage (50 HP)
		if (const FTileState* Tile = World.GetTile(Unit.Coord))
		{
			if (Tile->IsMountain())
			{
				Unit.Health = FMath::Max(1, Unit.Health - 50);
			}
		}

		// Passive healing if unit didn't attack or move (Buganda UA: embarked units heal passively too!)
		if (Unit.Health < 100 && !Unit.bHasAttackedThisTurn && (Unit.FortifyTurns > 0 || Unit.bHasSkippedTurn || (Unit.bIsEmbarked && Civ && Civ->bHealEmbarked)))
		{
			const FTileState* Tile = World.GetTile(Unit.Coord);
			int32 Heal = (Tile && Tile->OwnerPlayerId == Unit.OwnerPlayerId) ? 20 : 10;
			if (Def && Unit.FortifyTurns > 0)
			{
				Heal += Def->FortifyHealBonus; // Persia Immortal +10 HP fortified
			}
			Unit.Health = FMath::Min(100, Unit.Health + Heal);
		}

		int32 MaxMoves = Def ? Def->MaxMoves : 2;
		if (Owner.GoldenAgeTurnsRemaining > 0 && Civ)
		{
			MaxMoves += Civ->GoldenAgeMoveBonus; // Persia +1 MP during GA
		}
		Unit.MaxMoves60 = MaxMoves * Denom;
		Unit.MovesRemaining60 = Unit.MaxMoves60;
		Unit.bHasAttackedThisTurn = false;
		Unit.bHasSkippedTurn = false;
	}

	RecomputeVisibility(INDEX_NONE);
}

void USocietySimulation::ProcessPlayerTurnEnd(int32 PlayerId)
{
	FPlayerStateSim& Player = World.Players[PlayerId];
	FYieldBundle EmpireYield;

	TArray<int32> OwnedCityIds;
	for (const TPair<int32, FCityState>& Pair : World.Cities)
	{
		if (Pair.Value.OwnerPlayerId == PlayerId)
		{
			OwnedCityIds.Add(Pair.Key);
		}
	}

	for (int32 CityId : OwnedCityIds)
	{
		if (FCityState* City = World.Cities.Find(CityId))
		{
			ProcessCityTurn(*City, Player);
			EmpireYield += City->CachedYields;
		}
	}

	// Tick active Trade Routes
	for (int32 i = Player.ActiveTradeRoutes.Num() - 1; i >= 0; --i)
	{
		--Player.ActiveTradeRoutes[i].TurnsRemaining;
		if (Player.ActiveTradeRoutes[i].TurnsRemaining <= 0)
		{
			Player.ActiveTradeRoutes.RemoveAt(i);
		}
	}

	// Tick City-State Influence decay toward resting point & Militaristic unit gifts!
	for (FCityStateInfo& CS : World.CityStates)
	{
		if (!CS.MetByPlayers.Contains(PlayerId)) continue;
		int32& Inf = CS.PlayerInfluence.FindOrAdd(PlayerId);
		int32 RestPoint = 0;
		if (CS.PledgeToProtectPlayers.Contains(PlayerId)) RestPoint += 10;
		if (Player.AdoptedPolicies.Contains(TEXT("POL_CONSULATES"))) RestPoint += 20;
		const bool bSlowDecay = (Player.CivilizationId == TEXT("CIV_GREECE") || Player.AdoptedPolicies.Contains(TEXT("POL_PAT_OPENER")));
		if (Inf > RestPoint)
		{
			const int32 Decay = (bSlowDecay && (World.CurrentTurn % 2 == 0)) ? 0 : 1;
			Inf = FMath::Max(RestPoint, Inf - Decay);
		}
		else if (Inf < RestPoint)
		{
			Inf = FMath::Min(RestPoint, Inf + (Player.CivilizationId == TEXT("CIV_GREECE") ? 2 : 1));
		}
		UpdateCityStateAlly(CS);

		// Militaristic City-State periodic unit gifts to Friends/Allies!
		if (CS.Type == ECityStateType::Militaristic && (CS.AllyPlayerId == PlayerId || Inf >= 30))
		{
			--CS.MilitaryGiftCountdown;
			if (CS.MilitaryGiftCountdown <= 0)
			{
				CS.MilitaryGiftCountdown = (CS.AllyPlayerId == PlayerId) ? 8 : 12;
				for (const TPair<int32, FCityState>& CP : World.Cities)
				{
					if (CP.Value.OwnerPlayerId == PlayerId && CP.Value.bIsCapital)
					{
						const FName GiftUnit = HasTech(PlayerId, TEXT("TECH_BRONZE_WORKING")) ? TEXT("UNIT_SPEARMAN") : TEXT("UNIT_WARRIOR");
						if (SpawnUnit(PlayerId, GiftUnit, CP.Value.Coord) == INDEX_NONE)
						{
							for (const FHexCoord& N : CP.Value.Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
							{
								if (SpawnUnit(PlayerId, GiftUnit, N) != INDEX_NONE) break;
							}
						}
						PushNotification(PlayerId, FString::Printf(TEXT("%s gifted a military unit to your Capital!"), *CS.Name));
						break;
					}
				}
			}
		}
	}

	RecomputeEmpireHappinessAndYields(PlayerId);
	EmpireYield = Player.LastTurnYields;

	Player.Gold += EmpireYield.Gold;
	Player.Culture += EmpireYield.Culture;
	Player.Faith += EmpireYield.Faith;

	// Golden Age progression from positive Happiness!
	if (Player.GoldenAgeTurnsRemaining > 0)
	{
		--Player.GoldenAgeTurnsRemaining;
	}
	else if (Player.Happiness > 0)
	{
		Player.GoldenAgePoints += Player.Happiness;
		if (Player.GoldenAgePoints >= 335)
		{
			Player.GoldenAgePoints -= 335;
			const FCivilizationDef* Civ = Ruleset ? Ruleset->FindCivilization(Player.CivilizationId) : nullptr;
			const int32 Dur = (Civ && Civ->GoldenAgeDurationBonusPercent > 0) ? (8 * (100 + Civ->GoldenAgeDurationBonusPercent) / 100) : 8;
			Player.GoldenAgeTurnsRemaining = Dur;
			PushNotification(PlayerId, FString::Printf(TEXT("A %d-turn Golden Age has begun! (+20%% Production & Culture)"), Dur));
		}
	}

	// Research progression + Era transition + Babylon free Great Scientist + Poland free Policy!
	if (Ruleset && !Player.CurrentResearchTech.IsNone())
	{
		if (const FTechDef* Tech = Ruleset->FindTech(Player.CurrentResearchTech))
		{
			Player.CurrentResearchProgress += FMath::Max(1, EmpireYield.Science);
			const int32 Cost = Ruleset->ScaleQuickCost(Tech->CostQuick, World.Options.GameSpeed);
			if (Player.CurrentResearchProgress >= Cost)
			{
				Player.CurrentResearchProgress -= Cost;
				Player.UnlockedTechs.AddUnique(Tech->Id);
				Player.CurrentResearchTech = NAME_None;
				const FCivilizationDef* Civ = Ruleset->FindCivilization(Player.CivilizationId);
				if (Civ && Civ->FreeGreatScientistTech == Tech->Id)
				{
					for (const TPair<int32, FCityState>& Pair : World.Cities)
					{
						if (Pair.Value.OwnerPlayerId == PlayerId && Pair.Value.bIsCapital)
						{
							SpawnUnit(PlayerId, TEXT("UNIT_GREAT_SCIENTIST"), Pair.Value.Coord);
							PushNotification(PlayerId, TEXT("Ingenuity: Free Great Scientist spawned at Capital!"));
							break;
						}
					}
				}
				if (Tech->Era != Player.CurrentEra && !Tech->Era.IsNone())
				{
					Player.CurrentEra = Tech->Era;
					if (Civ && Civ->bFreePolicyPerEra)
					{
						Player.Culture += Player.NextPolicyCultureCost;
						PushNotification(PlayerId, TEXT("Solidarity: Free Social Policy earned on entering a new Era!"));
					}
				}
				if (Tech->Era == TEXT("ERA_MODERN"))
				{
					World.bAnyPlayerModernEra = true;
				}
				Player.MaxTradeRoutes = ComputeMaxTradeRoutes(Player);
			}
		}
	}
}

void USocietySimulation::ProcessCityTurn(FCityState& City, FPlayerStateSim& Player)
{
	City.bHasAttackedThisTurn = false;
	if (City.Health < City.MaxHealth)
	{
		City.Health = FMath::Min(City.MaxHealth, City.Health + 20);
	}
	if (City.ResistanceTurns > 0)
	{
		--City.ResistanceTurns;
		return;
	}

	ReassignCityCitizens(City);

	// 1. Exact Civ V Food & Growth + Aqueduct/Medical Lab carryover!
	const int32 NetFood = City.CachedYields.Food - (City.Population * 2);
	City.FoodStored += NetFood;
	const int32 NeededFood = FoodNeededForNextPop(City.Population, World.Options.GameSpeed);
	if (City.FoodStored >= NeededFood)
	{
		int32 CarryPct = 0;
		if (Ruleset)
		{
			for (FName BId : City.Buildings)
			{
				if (const FBuildingDef* BD = Ruleset->FindBuilding(BId)) CarryPct += BD->FoodCarryoverPct;
			}
		}
		const int32 CarryFood = (NeededFood * FMath::Min(65, CarryPct)) / 100;
		City.FoodStored = (City.FoodStored - NeededFood) + CarryFood;
		++City.Population;
		ReassignCityCitizens(City);
	}
	else if (City.FoodStored < 0)
	{
		City.FoodStored = 0;
		if (City.Population > 1)
		{
			--City.Population;
			ReassignCityCitizens(City);
		}
	}

	// 2. Specialist & Wonder Great Person Points (GPP) accumulation + automatic Great Person spawning!
	if (Ruleset)
	{
		int32 GPModPct = 100;
		for (FName BId : City.Buildings)
		{
			if (const FBuildingDef* BD = Ruleset->FindBuilding(BId)) GPModPct += BD->GreatPersonRatePct;
		}
		if (const FCivilizationDef* Civ = Ruleset->FindCivilization(Player.CivilizationId))
		{
			GPModPct += Civ->GreatPersonRateBonusPercent;
		}
		for (FName PId : Player.AdoptedPolicies)
		{
			if (const FPolicyDef* PD = Ruleset->FindPolicy(PId)) GPModPct += PD->GPRatePct;
		}
		for (const TPair<FName, int32>& SP : City.AssignedSpecialists)
		{
			if (SP.Value <= 0) continue;
			if (const FBuildingDef* BD = Ruleset->FindBuilding(SP.Key))
			{
				const FName SpecKey = SpecialistTypeToName(BD->SpecialistType);
				if (SpecKey.IsNone()) continue;
				int32 Rate = SP.Value * 3;
				int32 LocalMod = GPModPct;
				if (SpecKey == TEXT("Scientist"))
				{
					if (const FCivilizationDef* Civ = Ruleset->FindCivilization(Player.CivilizationId))
						LocalMod += Civ->GreatScientistRateBonusPercent;
				}
				int32& Pts = City.GreatPersonPoints.FindOrAdd(SpecKey);
				Pts += FMath::Max(1, (Rate * LocalMod) / 100);
				if (Pts >= Player.NextGreatPersonThreshold)
				{
					Pts -= Player.NextGreatPersonThreshold;
					++Player.GreatPeopleSpawnedCount;
					Player.NextGreatPersonThreshold += 67;
					const FName GPUnit = SpecialistNameToGreatPersonUnit(SpecKey);
					if (SpawnUnit(Player.PlayerId, GPUnit, City.Coord) == INDEX_NONE)
					{
						for (const FHexCoord& N : City.Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
						{
							if (SpawnUnit(Player.PlayerId, GPUnit, N) != INDEX_NONE) break;
						}
					}
					PushNotification(Player.PlayerId, FString::Printf(TEXT("A Great %s was born in %s!"), *SpecKey.ToString(), *City.Name));
				}
			}
		}
	}

	// 3. Culture & Border Expansion
	City.CultureStored += City.CachedYields.Culture;
	int32 OwnedCount = 0;
	for (const FTileState& T : World.Tiles) { if (T.OwnerCityId == City.CityId) ++OwnedCount; }
	const int32 BorderCost = CultureNeededForBorder(OwnedCount, World.Options.GameSpeed);
	if (City.CultureStored >= BorderCost)
	{
		FHexCoord BestHex;
		if (ComputeNextBorderGrowthTile(City, BestHex))
		{
			City.CultureStored -= BorderCost;
			if (FTileState* Claimed = World.GetTile(BestHex))
			{
				Claimed->OwnerPlayerId = City.OwnerPlayerId;
				Claimed->OwnerCityId = City.CityId;
			}
		}
	}

	// 4. Production with Civ/Policy modifiers + overflow preservation!
	if (Ruleset && City.CurrentProductionKind != EProductionKind::None && !City.CurrentProductionId.IsNone())
	{
		const FCivilizationDef* Civ = Ruleset->FindCivilization(Player.CivilizationId);
		int32 ProdModifierPct = 100;

		if (City.CurrentProductionKind == EProductionKind::Building || City.CurrentProductionKind == EProductionKind::Wonder)
		{
			const FBuildingDef* BDef = Ruleset->FindBuilding(City.CurrentProductionId);
			if (BDef)
			{
				if (BDef->bIsWorldWonder)
				{
					if (Civ) ProdModifierPct += Civ->WonderProdBonusPercent;
					if (Player.AdoptedPolicies.Contains(TEXT("POL_ARISTOCRACY"))) ProdModifierPct += 15;
				}
				else if (!City.bIsCapital && Civ && Civ->CapitalBuildingProdBonusPercent > 0)
				{
					for (const TPair<int32, FCityState>& Pair : World.Cities)
					{
						if (Pair.Value.OwnerPlayerId == Player.PlayerId && Pair.Value.bIsCapital && Pair.Value.Buildings.Contains(BDef->Id))
						{
							ProdModifierPct += Civ->CapitalBuildingProdBonusPercent;
							break;
						}
					}
				}

				const int32 EffectiveProd = FMath::Max(1, (City.CachedYields.Production * ProdModifierPct) / 100);
				City.ProductionStored += EffectiveProd;
				const int32 Cost = Ruleset->ScaleQuickCost(BDef->ProductionCostQuick, World.Options.GameSpeed);
				if (City.ProductionStored >= Cost)
				{
					City.ProductionStored -= Cost; // Overflow preserved cleanly for next item!
					City.Buildings.AddUnique(BDef->Id);
					City.MaxHealth += BDef->CityHPBonus;
					City.Health += BDef->CityHPBonus;
					City.CurrentProductionKind = EProductionKind::None;
					City.CurrentProductionId = NAME_None;

					// If World Wonder finished: transform its blueprint IN-PLACE into the completed Wonder
					// and cancel competing cities' blueprints with fail-gold!
					if (BDef->bIsWorldWonder)
					{
						bool bUpdatedInPlace = false;
						for (FWonderPlacement& WP : World.Wonders)
						{
							if (WP.OwnerCityId == City.CityId && WP.WonderId == BDef->Id)
							{
								WP.bUnderConstruction = false;
								bUpdatedInPlace = true;
								break;
							}
						}
						if (!bUpdatedInPlace)
						{
							FHexCoord WHex;
							if (PickWonderPlacementHex(City, *BDef, WHex))
							{
								FWonderPlacement WP;
								WP.WonderId = BDef->Id;
								WP.VisualStyle = BDef->WonderVisualStyle;
								WP.Coord = WHex;
								WP.OwnerCityId = City.CityId;
								WP.OwnerPlayerId = City.OwnerPlayerId;
								WP.bUnderConstruction = false;
								WP.YawDeg = static_cast<float>((City.CityId * 67 + WHex.X * 29) % 360);
								World.Wonders.Add(WP);
							}
						}
						// Cancel rival cities constructing the same World Wonder & refund fail-gold
						World.Wonders.RemoveAll([&](const FWonderPlacement& W)
						{
							return W.WonderId == BDef->Id && W.bUnderConstruction && W.OwnerCityId != City.CityId;
						});
						for (TPair<int32, FCityState>& RivalPair : World.Cities)
						{
							if (RivalPair.Key != City.CityId && RivalPair.Value.CurrentProductionId == BDef->Id)
							{
								if (World.Players.IsValidIndex(RivalPair.Value.OwnerPlayerId))
								{
									World.Players[RivalPair.Value.OwnerPlayerId].Gold += RivalPair.Value.ProductionStored;
								}
								RivalPair.Value.ProductionStored = 0;
								RivalPair.Value.CurrentProductionKind = EProductionKind::None;
								RivalPair.Value.CurrentProductionId = NAME_None;
							}
						}
						PushNotification(Player.PlayerId, FString::Printf(TEXT("%s completed the World Wonder %s!"), *City.Name, *BDef->DisplayName));
						CheckCityStateQuestCompletion(Player.PlayerId, ECityStateQuestType::ConstructWonder, BDef->Id, City.Coord);
					}
					ReassignCityCitizens(City);
				}
			}
		}
		else if (City.CurrentProductionKind == EProductionKind::Unit)
		{
			const FUnitDef* UDef = Ruleset->FindUnit(City.CurrentProductionId);
			if (UDef)
			{
				City.ProductionStored += FMath::Max(1, City.CachedYields.Production);
				const int32 Cost = Ruleset->ScaleQuickCost(UDef->ProductionCostQuick, World.Options.GameSpeed);
				if (City.ProductionStored >= Cost)
				{
					City.ProductionStored -= Cost; // Overflow preserved cleanly!
					if (SpawnUnit(Player.PlayerId, UDef->Id, City.Coord) == INDEX_NONE)
					{
						for (const FHexCoord& N : City.Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
						{
							if (SpawnUnit(Player.PlayerId, UDef->Id, N) != INDEX_NONE) break;
						}
					}
					City.CurrentProductionKind = EProductionKind::None;
					City.CurrentProductionId = NAME_None;
				}
			}
		}
	}
}

FSocietyPlayerView USocietySimulation::BuildPlayerView(int32 PlayerId) const
{
	FSocietyPlayerView View;
	View.ViewerPlayerId = PlayerId;
	View.StateRevision = World.StateRevision;
	View.CurrentTurn = World.CurrentTurn;
	View.MapWidth = World.MapWidth;
	View.MapHeight = World.MapHeight;
	View.bWrapX = World.bWrapX;

	if (!World.Players.IsValidIndex(PlayerId))
	{
		return View;
	}
	View.SelfPlayer = World.Players[PlayerId];

	const int32 NumTiles = World.Tiles.Num();
	View.Tiles.SetNum(NumTiles);

	for (int32 i = 0; i < NumTiles; ++i)
	{
		const FTileState& Src = World.Tiles[i];
		const ETileVisibility Vis = World.GetVisibility(PlayerId, i);
		FPlayerViewTile& Dst = View.Tiles[i];
		Dst.Coord = Src.Coord;
		Dst.Visibility = Vis;

		if (Vis == ETileVisibility::Unexplored)
		{
			// Strictly strip ALL terrain/resource/owner data from unexplored tiles
			continue;
		}

		Dst.Terrain = Src.Terrain;
		Dst.Elevation = Src.Elevation;
		Dst.Feature = Src.Feature;
		Dst.bIsLake = Src.bIsLake;
		Dst.bHasAncientRuin = Src.bHasAncientRuin;
		Dst.bHasBarbarianCamp = Src.bHasBarbarianCamp;
		Dst.RiverEdgeMask = Src.RiverEdgeMask;
		Dst.ImprovementId = Src.ImprovementId;
		Dst.bHasRoad = Src.bHasRoad;
		Dst.OwnerPlayerId = Src.OwnerPlayerId;
		Dst.CityId = Src.CityId;

		if (!Src.ResourceId.IsNone() && IsResourceRevealedForPlayer(Src.ResourceId, PlayerId))
		{
			Dst.ResourceId = Src.ResourceId;
		}
	}

	// Units: include own units ALWAYS + enemy units ONLY if on a currently Visible tile!
	for (const TPair<int32, FUnitState>& Pair : World.Units)
	{
		const FUnitState& U = Pair.Value;
		const int32 TileIdx = World.GetTileIndex(U.Coord);
		if (U.OwnerPlayerId == PlayerId || World.GetVisibility(PlayerId, TileIdx) == ETileVisibility::Visible)
		{
			View.VisibleUnits.Add(U);
		}
	}

	// Cities: include own cities + foreign cities on Explored or Visible tiles (redacting private production if foreign)
	for (const TPair<int32, FCityState>& Pair : World.Cities)
	{
		const FCityState& C = Pair.Value;
		const int32 TileIdx = World.GetTileIndex(C.Coord);
		if (C.OwnerPlayerId == PlayerId || World.GetVisibility(PlayerId, TileIdx) != ETileVisibility::Unexplored)
		{
			FCityState Projected = C;
			if (World.Players.IsValidIndex(C.OwnerPlayerId))
			{
				Projected.OwnerEra = World.Players[C.OwnerPlayerId].CurrentEra;
			}
			if (C.OwnerPlayerId != PlayerId)
			{
				Projected.CurrentProductionKind = EProductionKind::None;
				Projected.CurrentProductionId = NAME_None;
				Projected.ProductionStored = 0;
				Projected.FoodStored = 0;
				Projected.WorkedTiles.Reset();
			}
			View.KnownCities.Add(Projected);
		}
	}

	// On-Map World Wonders & Construction Blueprints (STRICT Fog-of-War security!):
	// - Completed wonders are visible on any Explored or Visible tile.
	// - In-progress Wonder construction blueprints are ONLY visible to the owner OR players with DIRECT ACTIVE VISION
	//   (ETileVisibility::Visible) of the city building the wonder!
	for (const FWonderPlacement& W : World.Wonders)
	{
		const int32 WonderTileIdx = World.GetTileIndex(W.Coord);
		if (W.bUnderConstruction)
		{
			bool bCanSeeBlueprint = (W.OwnerPlayerId == PlayerId);
			if (!bCanSeeBlueprint)
			{
				if (const FCityState* OwningCity = World.Cities.Find(W.OwnerCityId))
				{
					const int32 CityTileIdx = World.GetTileIndex(OwningCity->Coord);
					bCanSeeBlueprint = (World.GetVisibility(PlayerId, CityTileIdx) == ETileVisibility::Visible);
				}
			}
			if (bCanSeeBlueprint)
			{
				View.Wonders.Add(W);
			}
		}
		else
		{
			if (W.OwnerPlayerId == PlayerId || World.GetVisibility(PlayerId, WonderTileIdx) != ETileVisibility::Unexplored)
			{
				View.Wonders.Add(W);
			}
		}
	}

	// Met City-States (strictly filtered to discovered City-States so unexplored CS aren't leaked!)
	for (const FCityStateInfo& CS : World.CityStates)
	{
		const int32 CSTileIdx = World.GetTileIndex(CS.Coord);
		if (CS.MetByPlayers.Contains(PlayerId) || World.GetVisibility(PlayerId, CSTileIdx) != ETileVisibility::Unexplored)
		{
			View.CityStates.Add(CS);
		}
	}

	return View;
}

void USocietySimulation::SpawnCityStates(const FMatchInitConfig& Config)
{
	struct FCSDef { const TCHAR* Name; ECityStateType Type; FLinearColor Col; FName Lux; };
	static const FCSDef Pool[] = {
		{ TEXT("Florence"),       ECityStateType::Cultured,     FLinearColor(0.76f, 0.36f, 0.92f, 1.0f), TEXT("RES_WINE") },
		{ TEXT("Geneva"),         ECityStateType::Religious,    FLinearColor(0.92f, 0.94f, 0.98f, 1.0f), TEXT("RES_SILVER") },
		{ TEXT("Cape Town"),      ECityStateType::Maritime,     FLinearColor(0.28f, 0.78f, 0.94f, 1.0f), TEXT("RES_GOLD") },
		{ TEXT("Singapore"),      ECityStateType::Mercantile,   FLinearColor(0.96f, 0.78f, 0.24f, 1.0f), TEXT("RES_GEMS") },
		{ TEXT("Belgrade"),       ECityStateType::Militaristic, FLinearColor(0.92f, 0.28f, 0.26f, 1.0f), TEXT("RES_COPPER") },
		{ TEXT("Prague"),         ECityStateType::Cultured,     FLinearColor(0.84f, 0.44f, 0.88f, 1.0f), TEXT("RES_SALT") },
		{ TEXT("Zanzibar"),       ECityStateType::Mercantile,   FLinearColor(0.94f, 0.72f, 0.26f, 1.0f), TEXT("RES_PEARLS") },
		{ TEXT("La Venta"),       ECityStateType::Religious,    FLinearColor(0.90f, 0.88f, 0.76f, 1.0f), TEXT("RES_JADE") },
		{ TEXT("Sidon"),          ECityStateType::Militaristic, FLinearColor(0.88f, 0.32f, 0.30f, 1.0f), TEXT("RES_MARBLE") },
		{ TEXT("Ragusa"),         ECityStateType::Maritime,     FLinearColor(0.32f, 0.82f, 0.90f, 1.0f), TEXT("RES_OLIVES") },
		{ TEXT("Wittenberg"),     ECityStateType::Religious,    FLinearColor(0.94f, 0.92f, 0.84f, 1.0f), TEXT("RES_AMBER") },
		{ TEXT("Hong Kong"),      ECityStateType::Mercantile,   FLinearColor(0.96f, 0.82f, 0.28f, 1.0f), TEXT("RES_TEA") },
	};

	TArray<FHexCoord> LandCands;
	for (const FTileState& T : World.Tiles)
	{
		if (!T.IsWater() && !T.IsMountain() && T.CityId == INDEX_NONE && T.OwnerPlayerId == INDEX_NONE &&
			T.Coord.Y >= 3 && T.Coord.Y < World.MapHeight - 3)
		{
			LandCands.Add(T.Coord);
		}
	}

	const int32 DesiredCS = FMath::Clamp(Config.NumPlayers + 2, 4, UE_ARRAY_COUNT(Pool));
	for (int32 i = 0; i < DesiredCS && LandCands.Num() > 0; ++i)
	{
		FHexCoord PickHex;
		bool bFound = false;
		for (int32 Try = 0; Try < 120; ++Try)
		{
			const FHexCoord Cand = LandCands[World.Rng.NextRange(0, LandCands.Num() - 1)];
			bool bFarEnough = true;
			for (const TPair<int32, FUnitState>& UP : World.Units)
			{
				if (FHexCoord::WrappedDistance(Cand, UP.Value.Coord, World.MapWidth, World.bWrapX) < 5) { bFarEnough = false; break; }
			}
			for (const FCityStateInfo& Existing : World.CityStates)
			{
				if (FHexCoord::WrappedDistance(Cand, Existing.Coord, World.MapWidth, World.bWrapX) < 5) { bFarEnough = false; break; }
			}
			if (bFarEnough) { PickHex = Cand; bFound = true; break; }
		}
		if (!bFound) continue;

		FTileState* CenterTile = World.GetTile(PickHex);
		if (!CenterTile) continue;

		const FCSDef& Def = Pool[i % UE_ARRAY_COUNT(Pool)];
		const int32 CSId = i + 1;
		const int32 OwnerSlot = -100 - CSId;

		FCityState CSCity;
		CSCity.CityId = 10000 + CSId;
		CSCity.OwnerPlayerId = OwnerSlot;
		CSCity.OriginalFounderPlayerId = OwnerSlot;
		CSCity.Name = Def.Name;
		CSCity.Coord = PickHex;
		CSCity.Population = 2;
		CSCity.MaxHealth = 200;
		CSCity.Health = 200;
		CSCity.OwnerEra = TEXT("ERA_CLASSICAL");
		World.Cities.Add(CSCity.CityId, CSCity);

		CenterTile->CityId = CSCity.CityId;
		CenterTile->OwnerPlayerId = OwnerSlot;
		CenterTile->OwnerCityId = CSCity.CityId;
		CenterTile->bHasAncientRuin = false;
		CenterTile->bHasBarbarianCamp = false;
		if (CenterTile->Feature == EFeatureType::Forest || CenterTile->Feature == EFeatureType::Jungle) CenterTile->Feature = EFeatureType::None;

		for (const FHexCoord& N : PickHex.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
		{
			if (FTileState* NT = World.GetTile(N))
			{
				if (NT->OwnerPlayerId == INDEX_NONE && !NT->IsMountain())
				{
					NT->OwnerPlayerId = OwnerSlot;
					NT->OwnerCityId = CSCity.CityId;
				}
			}
		}

		FCityStateInfo Info;
		Info.CityStateId = CSId;
		Info.CityId = CSCity.CityId;
		Info.OwnerSlotId = OwnerSlot;
		Info.Name = Def.Name;
		Info.Type = Def.Type;
		Info.Personality = static_cast<ECityStatePersonality>(World.Rng.NextRange(0, 4));
		Info.Coord = PickHex;
		Info.AccentColor = Def.Col;
		Info.LuxuryResourceId = Def.Lux;

		// Assign initial City-State Quest (Clear nearby Barbarian Camp, Send Trade Route, or Build Wonder!)
		bool bFoundCamp = false;
		for (const FTileState& T : World.Tiles)
		{
			if (T.bHasBarbarianCamp && FHexCoord::WrappedDistance(PickHex, T.Coord, World.MapWidth, World.bWrapX) <= 10)
			{
				Info.ActiveQuest = ECityStateQuestType::ClearBarbCamp;
				Info.QuestTargetHex = T.Coord;
				Info.QuestSummary = TEXT("Clear nearby Barbarian Encampment (+40 Influence)");
				bFoundCamp = true;
				break;
			}
		}
		if (!bFoundCamp)
		{
			if (i % 2 == 0)
			{
				Info.ActiveQuest = ECityStateQuestType::SendTradeRoute;
				Info.QuestSummary = FString::Printf(TEXT("Send a Trade Route to %s (+40 Influence)"), *Info.Name);
			}
			else
			{
				Info.ActiveQuest = ECityStateQuestType::ConstructWonder;
				Info.QuestTargetDefId = TEXT("WONDER_STONEHENGE");
				Info.QuestSummary = TEXT("Construct Stonehenge (+40 Influence)");
			}
		}

		World.CityStates.Add(Info);
	}
}

void USocietySimulation::CheckCityStateMeetings(int32 PlayerId)
{
	if (!World.Players.IsValidIndex(PlayerId)) return;
	FPlayerStateSim& Player = World.Players[PlayerId];

	for (FCityStateInfo& CS : World.CityStates)
	{
		if (CS.MetByPlayers.Contains(PlayerId)) continue;
		const int32 Idx = World.GetTileIndex(CS.Coord);
		if (World.GetVisibility(PlayerId, Idx) != ETileVisibility::Unexplored)
		{
			const bool bFirstMeet = (CS.MetByPlayers.Num() == 0);
			CS.MetByPlayers.Add(PlayerId);
			CS.PlayerInfluence.FindOrAdd(PlayerId) = 0;

			// Authentic Civ V + Lekmod v35.4 Impoverished meeting bonuses!
			const int32 GoldGift = (CS.Personality == ECityStatePersonality::Impoverished)
				? (bFirstMeet ? 20 : 10)
				: (bFirstMeet ? 30 : 15);
			Player.Gold += GoldGift;
			FString BonusStr = FString::Printf(TEXT("+%d Gold"), GoldGift);
			if (CS.Type == ECityStateType::Religious)
			{
				const int32 FaithGift = bFirstMeet ? 8 : 4;
				Player.Faith += FaithGift;
				BonusStr += FString::Printf(TEXT(", +%d Faith"), FaithGift);
			}
			PushNotification(PlayerId, FString::Printf(TEXT("Met City-State %s (%s)!"), *CS.Name, *BonusStr));
		}
	}
}

void USocietySimulation::UpdateCityStateAlly(FCityStateInfo& CS)
{
	int32 BestPlayer = INDEX_NONE;
	int32 BestInf = 59; // Must be >= 60 to become Ally!
	for (const TPair<int32, int32>& Pair : CS.PlayerInfluence)
	{
		if (Pair.Value > BestInf)
		{
			BestInf = Pair.Value;
			BestPlayer = Pair.Key;
		}
	}
	CS.AllyPlayerId = BestPlayer;
}

void USocietySimulation::CheckCityStateQuestCompletion(int32 PlayerId, ECityStateQuestType EventType, FName TargetDefId, const FHexCoord& EventHex, int32 TargetCityId)
{
	if (!World.Players.IsValidIndex(PlayerId)) return;
	for (FCityStateInfo& CS : World.CityStates)
	{
		if (CS.ActiveQuest != EventType) continue;
		bool bMatched = false;
		if (EventType == ECityStateQuestType::ClearBarbCamp && (CS.QuestTargetHex == EventHex || FHexCoord::WrappedDistance(CS.Coord, EventHex, World.MapWidth, World.bWrapX) <= 10))
		{
			bMatched = true;
		}
		else if (EventType == ECityStateQuestType::SendTradeRoute && TargetCityId == CS.CityId)
		{
			bMatched = true;
		}
		else if (EventType == ECityStateQuestType::ConstructWonder && (CS.QuestTargetDefId.IsNone() || CS.QuestTargetDefId == TargetDefId))
		{
			bMatched = true;
		}

		if (bMatched)
		{
			CS.MetByPlayers.AddUnique(PlayerId);
			int32& Inf = CS.PlayerInfluence.FindOrAdd(PlayerId);
			Inf += CS.QuestRewardInfluence;
			UpdateCityStateAlly(CS);
			PushNotification(PlayerId, FString::Printf(TEXT("Completed %s Quest! (+%d Influence)"), *CS.Name, CS.QuestRewardInfluence));
			// Cycle to next quest!
			CS.ActiveQuest = ECityStateQuestType::SendTradeRoute;
			CS.QuestSummary = FString::Printf(TEXT("Send a Trade Route to %s (+40 Influence)"), *CS.Name);
			RecomputeEmpireHappinessAndYields(PlayerId);
		}
	}
}

int32 USocietySimulation::ComputeCityStateIntimidationScore(int32 PlayerId, const FCityStateInfo& CS) const
{
	int32 LocalPower = 0;
	int32 GlobalPower = 0;
	for (const TPair<int32, FUnitState>& Pair : World.Units)
	{
		if (Pair.Value.OwnerPlayerId != PlayerId) continue;
		const FUnitDef* Def = Ruleset ? Ruleset->FindUnit(Pair.Value.UnitDefId) : nullptr;
		if (!Def || Def->CombatStrength <= 0) continue;
		GlobalPower += Def->CombatStrength;
		if (FHexCoord::WrappedDistance(Pair.Value.Coord, CS.Coord, World.MapWidth, World.bWrapX) <= 8)
		{
			LocalPower += Def->CombatStrength * 5;
		}
	}
	int32 Score = LocalPower + GlobalPower / 2;
	if (CS.Personality == ECityStatePersonality::Hostile) Score -= 15;
	if (CS.PledgeToProtectPlayers.Num() > 0 && !CS.PledgeToProtectPlayers.Contains(PlayerId)) Score -= 20;
	return Score;
}

ESocietyCommandResult USocietySimulation::HandleGiftCityStateGold(const FSocietyCommand& Cmd)
{
	FCityStateInfo* CS = World.CityStates.FindByPredicate([&](const FCityStateInfo& C) { return C.CityStateId == Cmd.ActorId; });
	if (!CS || !World.Players.IsValidIndex(Cmd.PlayerId)) return ESocietyCommandResult::InvalidTarget;
	FPlayerStateSim& Player = World.Players[Cmd.PlayerId];

	const int32 GoldAmt = (Cmd.TargetPlayerId >= 500) ? 500 : 250;
	if (Player.Gold < GoldAmt) return ESocietyCommandResult::MissingResource;

	Player.Gold -= GoldAmt;
	int32 InfGain = (GoldAmt >= 500) ? 45 : 20;
	if (Player.AdoptedPolicies.Contains(TEXT("POL_PHILANTHROPY"))) InfGain = (InfGain * 125) / 100;

	CS->MetByPlayers.AddUnique(Cmd.PlayerId);
	CS->PlayerInfluence.FindOrAdd(Cmd.PlayerId) += InfGain;
	UpdateCityStateAlly(*CS);
	RecomputeEmpireHappinessAndYields(Cmd.PlayerId);
	PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Gifted %d Gold to %s (+%d Influence)!"), GoldAmt, *CS->Name, InfGain));
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandleDemandCityStateTribute(const FSocietyCommand& Cmd)
{
	FCityStateInfo* CS = World.CityStates.FindByPredicate([&](const FCityStateInfo& C) { return C.CityStateId == Cmd.ActorId; });
	if (!CS || !World.Players.IsValidIndex(Cmd.PlayerId)) return ESocietyCommandResult::InvalidTarget;
	if (CS->TributeCooldownUntilTurn.FindRef(Cmd.PlayerId) > World.CurrentTurn) return ESocietyCommandResult::InvalidTarget;

	// Military Intimidation check (local military near CS + empire military strength!)
	const int32 IntimScore = ComputeCityStateIntimidationScore(Cmd.PlayerId, *CS);
	const bool bDemandWorker = (Cmd.TargetDefId == TEXT("WORKER"));
	const int32 Threshold = bDemandWorker ? 110 : 75;
	if (IntimScore < Threshold)
	{
		PushNotification(Cmd.PlayerId, FString::Printf(TEXT("%s is not intimidated (Power %d / %d needed). Move more troops closer!"), *CS->Name, IntimScore, Threshold));
		return ESocietyCommandResult::MissingResource;
	}

	FPlayerStateSim& Player = World.Players[Cmd.PlayerId];
	CS->MetByPlayers.AddUnique(Cmd.PlayerId);
	CS->TributeCooldownUntilTurn.FindOrAdd(Cmd.PlayerId) = World.CurrentTurn + 15;
	int32& Inf = CS->PlayerInfluence.FindOrAdd(Cmd.PlayerId);

	if (bDemandWorker)
	{
		Inf -= 30;
		for (const FHexCoord& N : CS->Coord.GetNeighbors(World.MapWidth, World.MapHeight, World.bWrapX))
		{
			if (SpawnUnit(Cmd.PlayerId, TEXT("UNIT_WORKER"), N) != INDEX_NONE) break;
		}
		PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Intimidated %s: Enslaved a Worker (-30 Influence)!"), *CS->Name));
	}
	else
	{
		Inf -= 15;
		Player.Gold += 70;
		PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Demanded Tribute from %s: +70 Gold (-15 Influence)!"), *CS->Name));
	}
	UpdateCityStateAlly(*CS);
	RecomputeEmpireHappinessAndYields(Cmd.PlayerId);
	return ESocietyCommandResult::Success;
}

ESocietyCommandResult USocietySimulation::HandlePledgeProtectCityState(const FSocietyCommand& Cmd)
{
	FCityStateInfo* CS = World.CityStates.FindByPredicate([&](const FCityStateInfo& C) { return C.CityStateId == Cmd.ActorId; });
	if (!CS || !World.Players.IsValidIndex(Cmd.PlayerId)) return ESocietyCommandResult::InvalidTarget;
	CS->MetByPlayers.AddUnique(Cmd.PlayerId);
	if (CS->PledgeToProtectPlayers.Contains(Cmd.PlayerId))
	{
		CS->PledgeToProtectPlayers.Remove(Cmd.PlayerId);
		PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Revoked Pledge to Protect %s."), *CS->Name));
	}
	else
	{
		CS->PledgeToProtectPlayers.Add(Cmd.PlayerId);
		PushNotification(Cmd.PlayerId, FString::Printf(TEXT("Pledged to Protect %s (+10 Influence resting point)!"), *CS->Name));
	}
	return ESocietyCommandResult::Success;
}

FString USocietySimulation::ExportCommandLogJson() const
{
	TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetNumberField(TEXT("seed"), static_cast<double>(World.MatchSeed));
	Root->SetNumberField(TEXT("turn"), World.CurrentTurn);
	Root->SetNumberField(TEXT("revision"), static_cast<double>(World.StateRevision));

	TArray<TSharedPtr<FJsonValue>> Entries;
	for (const FCommandLogEntry& Entry : World.CommandLog)
	{
		TSharedPtr<FJsonObject> Obj = MakeShared<FJsonObject>();
		Obj->SetNumberField(TEXT("revision"), static_cast<double>(Entry.Revision));
		Obj->SetNumberField(TEXT("playerId"), Entry.Command.PlayerId);
		Obj->SetNumberField(TEXT("turn"), Entry.Command.TurnNumber);
		Obj->SetNumberField(TEXT("type"), static_cast<int32>(Entry.Command.Type));
		Obj->SetNumberField(TEXT("actorId"), Entry.Command.ActorId);
		Obj->SetNumberField(TEXT("targetX"), Entry.Command.TargetHex.X);
		Obj->SetNumberField(TEXT("targetY"), Entry.Command.TargetHex.Y);
		Obj->SetStringField(TEXT("defId"), Entry.Command.TargetDefId.ToString());
		Entries.Add(MakeShared<FJsonValueObject>(Obj));
	}
	Root->SetArrayField(TEXT("commands"), Entries);

	FString Output;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Output);
	FJsonSerializer::Serialize(Root.ToSharedRef(), Writer);
	return Output;
}
