#include "WFCSolver.h"

using namespace WFCSolverConstants;

FName FWFCGridSolver::GetSocketTypeForVariant(const FWFCGridSolver::FWFCTileVariant& Variant, EWFCSocketDirection Direction) const
{
	const FWFCTileDefinition& TileDef = TileSet.Tiles[Variant.TileIndex];
	const EWFCSocketDirection OriginalDirection = RotateDirection(Direction, -Variant.RotationSteps);
	return GetSocketType(TileDef, OriginalDirection);
}

FString FWFCGridSolver::DescribeCellOptions(int32 CellIndex) const
{
	if (!Cells.IsValidIndex(CellIndex))
	{
		return TEXT("InvalidCell");
	}

	const FCellState& Cell = Cells[CellIndex];
	if (Cell.Options.Num() == 0)
	{
		return TEXT("<none>");
	}

	TArray<FString> Labels;
	Labels.Reserve(Cell.Options.Num());
	for (const FWFCTileVariant& Variant : Cell.Options)
	{
		if (TileSet.Tiles.IsValidIndex(Variant.TileIndex))
		{
			Labels.Add(FString::Printf(TEXT("%s@%d"), *TileSet.Tiles[Variant.TileIndex].TileId.ToString(), Variant.RotationSteps * 90));
		}
		else
		{
			Labels.Add(FString::Printf(TEXT("Invalid(%d)@%d"), Variant.TileIndex, Variant.RotationSteps * 90));
		}
	}

	return FString::Join(Labels, TEXT(","));
}

int32 FWFCGridSolver::GetCellIndex(int32 X, int32 Y, int32 Width)
{
	return X + Y * Width;
}

bool FWFCGridSolver::IsInside(int32 X, int32 Y, int32 Width, int32 Height)
{
	return X >= 0 && X < Width && Y >= 0 && Y < Height;
}

FIntPoint FWFCGridSolver::DirectionToOffset(EWFCSocketDirection Direction)
{
	switch (Direction)
	{
	case EWFCSocketDirection::North:
		return FIntPoint(0, 1);
	case EWFCSocketDirection::East:
		return FIntPoint(1, 0);
	case EWFCSocketDirection::South:
		return FIntPoint(0, -1);
	case EWFCSocketDirection::West:
		return FIntPoint(-1, 0);
	default:
		return FIntPoint::ZeroValue;
	}
}

EWFCSocketDirection FWFCGridSolver::Opposite(EWFCSocketDirection Direction)
{
	switch (Direction)
	{
	case EWFCSocketDirection::North:
		return EWFCSocketDirection::South;
	case EWFCSocketDirection::East:
		return EWFCSocketDirection::West;
	case EWFCSocketDirection::South:
		return EWFCSocketDirection::North;
	case EWFCSocketDirection::West:
		return EWFCSocketDirection::East;
	default:
		return EWFCSocketDirection::North;
	}
}

EWFCSocketDirection FWFCGridSolver::RotateDirection(EWFCSocketDirection Direction, int32 RotationSteps)
{
	const int32 NumDirections = 4;
	int32 Index = static_cast<int32>(Direction);
	int32 Steps = RotationSteps % NumDirections;
	if (Steps < 0)
	{
		Steps += NumDirections;
	}
	Index = (Index + Steps + NumDirections) % NumDirections;
	return static_cast<EWFCSocketDirection>(Index);
}

FName FWFCGridSolver::GetSocketType(const FWFCTileDefinition& Tile, EWFCSocketDirection Direction)
{
	for (const FWFCSocket& Socket : Tile.Sockets)
	{
		if (Socket.Direction == Direction)
		{
			return Socket.bIsDoor ? DoorSocketType : WallSocketType;
		}
	}

	return WallSocketType;
}
