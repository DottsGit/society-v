#pragma once

#include "CoreMinimal.h"
#include "SocietyHexCoord.generated.h"

/**
 * Pointy-top axial/offset hex coordinate used throughout Society V.
 * Internally stored as offset odd-r (Col = X, Row = Y) for contiguous 2D array indexing
 * and cylindrical East-West wrapping, with exact cube (Q, R, S) conversions for distance,
 * rings, spirals, and Civ V line-of-sight raycasting.
 */
USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FHexCoord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hex")
	int32 X = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hex")
	int32 Y = 0;

	FHexCoord() = default;
	FHexCoord(int32 InX, int32 InY) : X(InX), Y(InY) {}

	bool operator==(const FHexCoord& Other) const { return X == Other.X && Y == Other.Y; }
	bool operator!=(const FHexCoord& Other) const { return !(*this == Other); }

	friend uint32 GetTypeHash(const FHexCoord& Coord)
	{
		return HashCombine(::GetTypeHash(Coord.X), ::GetTypeHash(Coord.Y));
	}

	/** Convert odd-r offset (X, Y) to axial/cube (Q, R, S). */
	FIntVector ToCube() const;

	/** Convert cube (Q, R, S) to odd-r offset (X, Y). */
	static FHexCoord FromCube(const FIntVector& Cube);

	/** Wrap X cylindrically into [0, MapWidth). */
	FHexCoord WrapX(int32 MapWidth) const;

	/** Exact hex distance on an unwrapped plane. */
	static int32 Distance(const FHexCoord& A, const FHexCoord& B);

	/** Shortest hex distance on a cylindrically East-West wrapped map. */
	static int32 WrappedDistance(const FHexCoord& A, const FHexCoord& B, int32 MapWidth, bool bWrapX = true);

	/** Return the 6 neighbors of this hex (valid Y in [0, MapHeight), wrapped X if enabled). */
	TArray<FHexCoord> GetNeighbors(int32 MapWidth, int32 MapHeight, bool bWrapX = true) const;

	/** Return all hexes at exact hex radius (excluding out-of-bounds Y). */
	TArray<FHexCoord> GetRing(int32 Radius, int32 MapWidth, int32 MapHeight, bool bWrapX = true) const;

	/** Return all hexes within [0, MaxRadius] inclusive (spiral order). */
	TArray<FHexCoord> GetSpiral(int32 MaxRadius, int32 MapWidth, int32 MapHeight, bool bWrapX = true) const;

	/** Exact cube linear interpolation hex line between A and B (used for Civ V LoS). */
	static TArray<FHexCoord> GetLine(const FHexCoord& A, const FHexCoord& B, int32 MapWidth, bool bWrapX = true);

	/** Convert pointy-top odd-r hex to UE world position (X=East, Y=North, Z=Up). */
	FVector ToWorldPosition(float HexRadius = 100.0f, float ElevationZ = 0.0f) const;

	/** Convert UE world position back to nearest odd-r hex coordinate. */
	static FHexCoord FromWorldPosition(const FVector& WorldPos, float HexRadius = 100.0f);

	FString ToString() const
	{
		return FString::Printf(TEXT("(%d, %d)"), X, Y);
	}
};
