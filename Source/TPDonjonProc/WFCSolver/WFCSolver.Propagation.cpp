#include "WFCSolver.h"

#include "Math/RandomStream.h"
#include "Math/UnrealMathUtility.h"

using namespace WFCSolverConstants;

bool FWFCGridSolver::HasPathBetweenForcedTiles() const
{
	if (ForcedStartCellIndex == INDEX_NONE || ForcedBossCellIndex == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("WFC Solver: forced indices missing (Start=%d, Boss=%d)."), ForcedStartCellIndex, ForcedBossCellIndex);
		return false;
	}

	if (!Cells.IsValidIndex(ForcedStartCellIndex) || !Cells.IsValidIndex(ForcedBossCellIndex))
	{
		UE_LOG(LogTemp, Warning, TEXT("WFC Solver: forced indices out of range."));
		return false;
	}

	if (Cells[ForcedStartCellIndex].Options.Num() != 1 || Cells[ForcedBossCellIndex].Options.Num() != 1)
	{
		UE_LOG(LogTemp, Warning, TEXT("WFC Solver: mandatory cells not fully collapsed."));
		return false;
	}

	TArray<bool> Visited;
	Visited.Init(false, Cells.Num());

	TQueue<int32> Queue;
	Queue.Enqueue(ForcedStartCellIndex);
	Visited[ForcedStartCellIndex] = true;

	while (!Queue.IsEmpty())
	{
		int32 CurrentIndex = INDEX_NONE;
		Queue.Dequeue(CurrentIndex);

		if (CurrentIndex == ForcedBossCellIndex)
		{
			return true;
		}

		const FCellState& CurrentCell = Cells[CurrentIndex];
		if (CurrentCell.Options.Num() == 0)
		{
			continue;
		}

		const FWFCTileVariant& CurrentVariant = CurrentCell.Options[0];

		const int32 X = CurrentIndex % GridWidth;
		const int32 Y = CurrentIndex / GridWidth;

		for (EWFCSocketDirection Direction : {EWFCSocketDirection::North, EWFCSocketDirection::East, EWFCSocketDirection::South, EWFCSocketDirection::West})
		{
			if (GetSocketTypeForVariant(CurrentVariant, Direction) != DoorSocketType)
			{
				continue;
			}

			const FIntPoint Offset = DirectionToOffset(Direction);
			const int32 NX = X + Offset.X;
			const int32 NY = Y + Offset.Y;
			if (!IsInside(NX, NY, GridWidth, GridHeight))
			{
				continue;
			}

			const int32 NeighborIndex = GetCellIndex(NX, NY, GridWidth);
			if (Visited[NeighborIndex])
			{
				continue;
			}

			const FCellState& NeighborCell = Cells[NeighborIndex];
			if (NeighborCell.Options.Num() == 0)
			{
				continue;
			}

			const FWFCTileVariant& NeighborVariant = NeighborCell.Options[0];
			const EWFCSocketDirection OppDir = Opposite(Direction);
			if (GetSocketTypeForVariant(NeighborVariant, OppDir) != DoorSocketType)
			{
				continue;
			}

			Visited[NeighborIndex] = true;
			Queue.Enqueue(NeighborIndex);
		}
	}

	return false;
}

bool FWFCGridSolver::CollapseCell(int32 CellIndex, const FWFCGridSolver::FWFCTileVariant& Variant, TQueue<int32>& PropagationQueue)
{
	FCellState& Cell = Cells[CellIndex];
	if (!Cell.Options.Contains(Variant))
	{
		return false;
	}

	Cell.Options.SetNum(1);
	Cell.Options[0] = Variant;
	Cell.bCollapsed = true;

	PropagationQueue.Enqueue(CellIndex);
	return true;
}

bool FWFCGridSolver::Propagate(TQueue<int32>& PropagationQueue)
{
	while (!PropagationQueue.IsEmpty())
	{
		int32 CurrentIndex = INDEX_NONE;
		PropagationQueue.Dequeue(CurrentIndex);
		if (CurrentIndex < 0 || CurrentIndex >= Cells.Num())
		{
			continue;
		}

		const int32 X = CurrentIndex % GridWidth;
		const int32 Y = CurrentIndex / GridWidth;

		for (EWFCSocketDirection Direction : {EWFCSocketDirection::North, EWFCSocketDirection::East, EWFCSocketDirection::South, EWFCSocketDirection::West})
		{
			const FIntPoint Offset = DirectionToOffset(Direction);
			const int32 NX = X + Offset.X;
			const int32 NY = Y + Offset.Y;
			if (!IsInside(NX, NY, GridWidth, GridHeight))
			{
				continue;
			}

			const int32 NeighborIndex = GetCellIndex(NX, NY, GridWidth);
			if (!ReduceNeighborOptions(CurrentIndex, NeighborIndex, Direction, PropagationQueue))
			{
				return false;
			}
		}
	}

	return true;
}

bool FWFCGridSolver::ReduceNeighborOptions(int32 SourceIndex, int32 NeighborIndex, EWFCSocketDirection DirectionFromSource, TQueue<int32>& PropagationQueue)
{
	const FCellState& SourceCell = Cells[SourceIndex];
	FCellState& NeighborCell = Cells[NeighborIndex];

	if (NeighborCell.Options.Num() == 0)
	{
		return false;
	}

	bool bChanged = false;
	const EWFCSocketDirection OppositeDir = Opposite(DirectionFromSource);

	for (int32 NeighborOptionIdx = NeighborCell.Options.Num() - 1; NeighborOptionIdx >= 0; --NeighborOptionIdx)
	{
		const FWFCTileVariant& NeighborVariant = NeighborCell.Options[NeighborOptionIdx];
		const FName NeighborSocket = GetSocketTypeForVariant(NeighborVariant, OppositeDir);

		bool bCompatible = false;
		for (const FWFCTileVariant& SourceVariant : SourceCell.Options)
		{
			if (GetSocketTypeForVariant(SourceVariant, DirectionFromSource) == NeighborSocket)
			{
				bCompatible = true;
				break;
			}
		}

		if (!bCompatible)
		{
			NeighborCell.Options.RemoveAtSwap(NeighborOptionIdx);
			bChanged = true;
		}
	}

	if (NeighborCell.Options.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("WFC Solver: neighbor cell %d lost all options while propagating."), NeighborIndex);
		return false;
	}

	if (bChanged)
	{
		NeighborCell.bCollapsed = (NeighborCell.Options.Num() == 1);
		PropagationQueue.Enqueue(NeighborIndex);
	}

	return true;
}

bool FWFCGridSolver::RemoveVariantFromCell(int32 CellIndex, const FWFCGridSolver::FWFCTileVariant& Variant, TQueue<int32>& PropagationQueue)
{
	FCellState& Cell = Cells[CellIndex];
	bool bRemoved = false;
	for (int32 OptionIdx = Cell.Options.Num() - 1; OptionIdx >= 0; --OptionIdx)
	{
		if (Cell.Options[OptionIdx] == Variant)
		{
			Cell.Options.RemoveAtSwap(OptionIdx);
			bRemoved = true;
			break;
		}
	}

	if (bRemoved)
	{
		Cell.bCollapsed = (Cell.Options.Num() == 1);
		PropagationQueue.Enqueue(CellIndex);
	}

	if (Cell.Options.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("WFC Solver: removing variant %s(rot=%d) from cell %d emptied options."),
			*TileSet.Tiles[Variant.TileIndex].TileId.ToString(),
			Variant.RotationSteps * 90,
			CellIndex);
		return false;
	}

	return true;
}

bool FWFCGridSolver::RemoveTileIndexFromCell(int32 CellIndex, int32 TileIndex, TQueue<int32>& PropagationQueue)
{
	FCellState& Cell = Cells[CellIndex];
	bool bRemoved = false;
	for (int32 OptionIdx = Cell.Options.Num() - 1; OptionIdx >= 0; --OptionIdx)
	{
		if (Cell.Options[OptionIdx].TileIndex == TileIndex)
		{
			Cell.Options.RemoveAtSwap(OptionIdx);
			bRemoved = true;
		}
	}

	if (bRemoved)
	{
		Cell.bCollapsed = (Cell.Options.Num() == 1);
		PropagationQueue.Enqueue(CellIndex);
	}

	if (Cell.Options.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("WFC Solver: removing tile index %d from cell %d emptied options. Remaining before removal: [%s]"),
			TileIndex,
			CellIndex,
			*DescribeCellOptions(CellIndex));
		return false;
	}

	return true;
}

int32 FWFCGridSolver::SelectNextCell(FRandomStream& RandomStream) const
{
	int32 SelectedIndex = INDEX_NONE;
	int32 SelectedOptionsCount = TNumericLimits<int32>::Max();
	float SelectedNoise = 0.0f;

	for (int32 Index = 0; Index < Cells.Num(); ++Index)
	{
		const FCellState& Cell = Cells[Index];

		int32 EffectiveOptions = 0;
		for (const FWFCTileVariant& Variant : Cell.Options)
		{
			if ((Variant.TileIndex == StartTileIndex && Index != ForcedStartCellIndex) ||
				(Variant.TileIndex == BossTileIndex && Index != ForcedBossCellIndex))
			{
				continue;
			}
			++EffectiveOptions;
		}

		if (EffectiveOptions == 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("WFC Solver: cell %d lacks valid options after reserving unique tiles. Raw options: [%s]"), Index, *DescribeCellOptions(Index));
			return Index;
		}

		if (EffectiveOptions <= 1)
		{
			continue;
		}

		const float Noise = RandomStream.FRand();
		if (EffectiveOptions < SelectedOptionsCount || (EffectiveOptions == SelectedOptionsCount && Noise > SelectedNoise))
		{
			SelectedIndex = Index;
			SelectedOptionsCount = EffectiveOptions;
			SelectedNoise = Noise;
		}
	}

	return SelectedIndex;
}

FWFCGridSolver::FWFCTileVariant FWFCGridSolver::SelectWeightedVariant(int32 CellIndex, FRandomStream& RandomStream) const
{
	const FCellState& Cell = Cells[CellIndex];

	TArray<FWFCTileVariant> AllowedVariants;
	for (const FWFCTileVariant& Variant : Cell.Options)
	{
		if ((Variant.TileIndex == StartTileIndex && CellIndex != ForcedStartCellIndex) ||
			(Variant.TileIndex == BossTileIndex && CellIndex != ForcedBossCellIndex))
		{
			continue;
		}
		AllowedVariants.Add(Variant);
	}

	if (AllowedVariants.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("WFC Solver: cell %d has no allowed options. Raw options: [%s]"), CellIndex, *DescribeCellOptions(CellIndex));
		return FWFCTileVariant{};
	}

	float TotalWeight = 0.0f;
	for (const FWFCTileVariant& Variant : AllowedVariants)
	{
		TotalWeight += FMath::Max(TileSet.Tiles[Variant.TileIndex].Weight, 0.01f);
	}

	const float Target = RandomStream.FRand() * TotalWeight;
	float Accumulator = 0.0f;

	for (const FWFCTileVariant& Variant : AllowedVariants)
	{
		Accumulator += FMath::Max(TileSet.Tiles[Variant.TileIndex].Weight, 0.01f);
		if (Accumulator >= Target)
		{
			return Variant;
		}
	}

	return AllowedVariants.Last();
}
