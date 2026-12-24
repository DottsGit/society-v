#include "Hex/SocietyHexCoord.h"

namespace
{
	constexpr float Sqrt3 = 1.7320508075688772f;

	// Cube directions: E, NE, NW, W, SW, SE
	const FIntVector CubeDirections[6] = {
		FIntVector(1, 0, -1),
		FIntVector(1, -1, 0),
		FIntVector(0, -1, 1),
		FIntVector(-1, 0, 1),
		FIntVector(-1, 1, 0),
		FIntVector(0, 1, -1)
	};

	FIntVector CubeRound(double Q, double R, double S)
	{
		int32 RQ = FMath::RoundToInt(Q);
		int32 RR = FMath::RoundToInt(R);
		int32 RS = FMath::RoundToInt(S);

		const double QDiff = FMath::Abs(static_cast<double>(RQ) - Q);
		const double RDiff = FMath::Abs(static_cast<double>(RR) - R);
		const double SDiff = FMath::Abs(static_cast<double>(RS) - S);

		if (QDiff > RDiff && QDiff > SDiff)
		{
			RQ = -RR - RS;
		}
		else if (RDiff > SDiff)
		{
			RR = -RQ - RS;
		}
		else
		{
			RS = -RQ - RR;
		}
		return FIntVector(RQ, RR, RS);
	}
}

FIntVector FHexCoord::ToCube() const
{
	const int32 Q = X - ((Y - (Y & 1)) / 2);
	const int32 R = Y;
	const int32 S = -Q - R;
	return FIntVector(Q, R, S);
}

FHexCoord FHexCoord::FromCube(const FIntVector& Cube)
{
	const int32 Col = Cube.X + ((Cube.Y - (Cube.Y & 1)) / 2);
	const int32 Row = Cube.Y;
	return FHexCoord(Col, Row);
}

FHexCoord FHexCoord::WrapX(int32 MapWidth) const
{
	if (MapWidth <= 0)
	{
		return *this;
	}
	int32 Wrapped = X % MapWidth;
	if (Wrapped < 0)
	{
		Wrapped += MapWidth;
	}
	return FHexCoord(Wrapped, Y);
}

int32 FHexCoord::Distance(const FHexCoord& A, const FHexCoord& B)
{
	const FIntVector CA = A.ToCube();
	const FIntVector CB = B.ToCube();
	return (FMath::Abs(CA.X - CB.X) + FMath::Abs(CA.Y - CB.Y) + FMath::Abs(CA.Z - CB.Z)) / 2;
}

int32 FHexCoord::WrappedDistance(const FHexCoord& A, const FHexCoord& B, int32 MapWidth, bool bWrapX)
{
	int32 Best = Distance(A, B);
	if (bWrapX && MapWidth > 0)
	{
		const int32 Left = Distance(A, FHexCoord(B.X - MapWidth, B.Y));
		const int32 Right = Distance(A, FHexCoord(B.X + MapWidth, B.Y));
		Best = FMath::Min3(Best, Left, Right);
	}
	return Best;
}

TArray<FHexCoord> FHexCoord::GetNeighbors(int32 MapWidth, int32 MapHeight, bool bWrapX) const
{
	TArray<FHexCoord> Result;
	Result.Reserve(6);
	const FIntVector Center = ToCube();
	for (int32 Dir = 0; Dir < 6; ++Dir)
	{
		FHexCoord Candidate = FromCube(Center + CubeDirections[Dir]);
		if (Candidate.Y < 0 || Candidate.Y >= MapHeight)
		{
			continue;
		}
		if (bWrapX)
		{
			Candidate = Candidate.WrapX(MapWidth);
		}
		else if (Candidate.X < 0 || Candidate.X >= MapWidth)
		{
			continue;
		}
		Result.Add(Candidate);
	}
	return Result;
}

TArray<FHexCoord> FHexCoord::GetRing(int32 Radius, int32 MapWidth, int32 MapHeight, bool bWrapX) const
{
	TArray<FHexCoord> Result;
	if (Radius <= 0)
	{
		if (Y >= 0 && Y < MapHeight)
		{
			Result.Add(bWrapX ? WrapX(MapWidth) : *this);
		}
		return Result;
	}

	Result.Reserve(Radius * 6);
	FIntVector Cursor = ToCube() + CubeDirections[4] * Radius; // start SW * Radius
	for (int32 Side = 0; Side < 6; ++Side)
	{
		for (int32 Step = 0; Step < Radius; ++Step)
		{
			FHexCoord Candidate = FromCube(Cursor);
			if (Candidate.Y >= 0 && Candidate.Y < MapHeight)
			{
				if (bWrapX)
				{
					Result.Add(Candidate.WrapX(MapWidth));
				}
				else if (Candidate.X >= 0 && Candidate.X < MapWidth)
				{
					Result.Add(Candidate);
				}
			}
			Cursor += CubeDirections[Side];
		}
	}
	return Result;
}

TArray<FHexCoord> FHexCoord::GetSpiral(int32 MaxRadius, int32 MapWidth, int32 MapHeight, bool bWrapX) const
{
	TArray<FHexCoord> Result;
	for (int32 R = 0; R <= MaxRadius; ++R)
	{
		Result.Append(GetRing(R, MapWidth, MapHeight, bWrapX));
	}
	return Result;
}

TArray<FHexCoord> FHexCoord::GetLine(const FHexCoord& A, const FHexCoord& B, int32 MapWidth, bool bWrapX)
{
	FHexCoord TargetB = B;
	if (bWrapX && MapWidth > 0)
	{
		const int32 Direct = Distance(A, B);
		const int32 Left = Distance(A, FHexCoord(B.X - MapWidth, B.Y));
		const int32 Right = Distance(A, FHexCoord(B.X + MapWidth, B.Y));
		if (Left < Direct && Left <= Right)
		{
			TargetB.X -= MapWidth;
		}
		else if (Right < Direct && Right < Left)
		{
			TargetB.X += MapWidth;
		}
	}

	const int32 N = Distance(A, TargetB);
	TArray<FHexCoord> Line;
	Line.Reserve(N + 1);
	if (N == 0)
	{
		Line.Add(bWrapX ? A.WrapX(MapWidth) : A);
		return Line;
	}

	const FIntVector CA = A.ToCube();
	const FIntVector CB = TargetB.ToCube();

	// Slight deterministic nudge prevents ambiguous half-hex boundary ties
	const double AQF = static_cast<double>(CA.X) + 1e-6;
	const double ARF = static_cast<double>(CA.Y) + 2e-6;
	const double ASF = static_cast<double>(CA.Z) - 3e-6;

	const double BQF = static_cast<double>(CB.X) + 1e-6;
	const double BRF = static_cast<double>(CB.Y) + 2e-6;
	const double BSF = static_cast<double>(CB.Z) - 3e-6;

	for (int32 i = 0; i <= N; ++i)
	{
		const double T = static_cast<double>(i) / static_cast<double>(N);
		const double Q = FMath::Lerp(AQF, BQF, T);
		const double R = FMath::Lerp(ARF, BRF, T);
		const double S = FMath::Lerp(ASF, BSF, T);
		FHexCoord Step = FromCube(CubeRound(Q, R, S));
		if (bWrapX && MapWidth > 0)
		{
			Step = Step.WrapX(MapWidth);
		}
		Line.Add(Step);
	}
	return Line;
}

FVector FHexCoord::ToWorldPosition(float HexRadius, float ElevationZ) const
{
	const float WorldX = HexRadius * Sqrt3 * (static_cast<float>(X) + 0.5f * static_cast<float>(Y & 1));
	const float WorldY = HexRadius * 1.5f * static_cast<float>(Y);
	return FVector(WorldX, WorldY, ElevationZ);
}

FHexCoord FHexCoord::FromWorldPosition(const FVector& WorldPos, float HexRadius)
{
	const double SafeRadius = FMath::Max(1.0, static_cast<double>(HexRadius));
	const double Q = (static_cast<double>(Sqrt3) / 3.0 * WorldPos.X - (1.0 / 3.0) * WorldPos.Y) / SafeRadius;
	const double R = ((2.0 / 3.0) * WorldPos.Y) / SafeRadius;
	const double S = -Q - R;
	return FromCube(CubeRound(Q, R, S));
}
