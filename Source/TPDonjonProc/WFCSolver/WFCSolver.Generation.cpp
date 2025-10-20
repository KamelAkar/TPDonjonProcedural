#include "WFCSolver.h"

#include "Math/RandomStream.h"

using namespace WFCSolverConstants;

bool FWFCGridSolver::Generate(int32 Width, int32 Height, int32 MaxAttempts, FRandomStream& RandomStream, FWFCGenerationResult& OutResult)
{
	OutResult = FWFCGenerationResult{};
	OutResult.GridSize = FIntPoint(Width, Height);

	if (Width <= 0 || Height <= 0 || TileSet.Tiles.Num() == 0)
	{
		return false;
	}

	StartTileIndex = INDEX_NONE;
	BossTileIndex = INDEX_NONE;
	ForcedStartCellIndex = INDEX_NONE;
	ForcedBossCellIndex = INDEX_NONE;

	for (int32 Index = 0; Index < TileSet.Tiles.Num(); ++Index)
	{
		const FWFCTileDefinition& TileDef = TileSet.Tiles[Index];
		if (TileDef.bIsStart)
		{
			StartTileIndex = Index;
		}
		if (TileDef.bIsBoss)
		{
			BossTileIndex = Index;
		}
	}

	if (StartTileIndex == INDEX_NONE || BossTileIndex == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("WFC Solver: missing mandatory tiles (StartIndex=%d, BossIndex=%d)."), StartTileIndex, BossTileIndex);
		return false;
	}

	for (int32 Attempt = 1; Attempt <= MaxAttempts; ++Attempt)
	{
		GridWidth = Width;
		GridHeight = Height;
		ForcedStartCellIndex = INDEX_NONE;
		ForcedBossCellIndex = INDEX_NONE;

		if (!InitializeGrid())
		{
			continue;
		}

		TQueue<int32> PropagationQueue;

		if (!ApplyBoundaryConstraints(PropagationQueue))
		{
			continue;
		}

		if (!ValidateMandatoryTiles(PropagationQueue, RandomStream))
		{
			continue;
		}

		if (!Propagate(PropagationQueue))
		{
			continue;
		}

		bool bFailed = false;
		while (true)
		{
			const int32 NextCell = SelectNextCell(RandomStream);
			if (NextCell == INDEX_NONE)
			{
				break;
			}

			const FWFCTileVariant SelectedVariant = SelectWeightedVariant(NextCell, RandomStream);
			if (SelectedVariant.TileIndex == INDEX_NONE)
			{
				bFailed = true;
				break;
			}

			if (!CollapseCell(NextCell, SelectedVariant, PropagationQueue))
			{
				bFailed = true;
				break;
			}

			if (!Propagate(PropagationQueue))
			{
				bFailed = true;
				break;
			}
		}

		if (!bFailed)
		{
			if (!HasPathBetweenForcedTiles())
			{
				UE_LOG(LogTemp, Warning, TEXT("WFC Solver: start and boss are not connected; retrying."));
				continue;
			}

			OutResult.Attempts = Attempt;
			OutResult.bSuccess = true;
			OutResult.Cells.Reset();
			OutResult.Cells.Reserve(GridWidth * GridHeight);

			for (int32 Y = 0; Y < GridHeight; ++Y)
			{
				for (int32 X = 0; X < GridWidth; ++X)
				{
					const int32 CellIndex = GetCellIndex(X, Y, GridWidth);
					const FCellState& Cell = Cells[CellIndex];
					check(Cell.Options.Num() == 1);

					const FWFCTileVariant& Variant = Cell.Options[0];
					const FWFCTileDefinition& TileDef = TileSet.Tiles[Variant.TileIndex];

					FWFCCellPlacement Placement;
					Placement.GridCoord = FIntPoint(X, Y);
					Placement.TileId = TileDef.TileId;
					Placement.TileClass = TileDef.TileClass;
					Placement.bIsStart = TileDef.bIsStart;
					Placement.bIsBoss = TileDef.bIsBoss;
					Placement.RotationSteps = Variant.RotationSteps;
					OutResult.Cells.Add(Placement);
				}
			}

			return true;
		}
	}

	return false;
}

bool FWFCGridSolver::InitializeGrid()
{
	if (AllVariants.Num() == 0)
	{
		BuildAllVariants();
	}

	if (AllVariants.Num() == 0)
	{
		return false;
	}

	const int32 CellCount = GridWidth * GridHeight;
	Cells.Empty(CellCount);
	Cells.SetNum(CellCount);

	for (FCellState& Cell : Cells)
	{
		Cell.Options = AllVariants;
		Cell.bCollapsed = false;
	}

	return true;
}

bool FWFCGridSolver::ApplyBoundaryConstraints(TQueue<int32>& PropagationQueue)
{
	for (int32 Y = 0; Y < GridHeight; ++Y)
	{
		for (int32 X = 0; X < GridWidth; ++X)
		{
			const int32 CellIndex = GetCellIndex(X, Y, GridWidth);
			FCellState& Cell = Cells[CellIndex];

			bool bChanged = false;

			for (EWFCSocketDirection Direction : {EWFCSocketDirection::North, EWFCSocketDirection::East, EWFCSocketDirection::South, EWFCSocketDirection::West})
			{
				const FIntPoint Offset = DirectionToOffset(Direction);
				const int32 NX = X + Offset.X;
				const int32 NY = Y + Offset.Y;
				if (!IsInside(NX, NY, GridWidth, GridHeight))
				{
					for (int32 OptionIndex = Cell.Options.Num() - 1; OptionIndex >= 0; --OptionIndex)
					{
						const FWFCTileVariant& Variant = Cell.Options[OptionIndex];
						if (GetSocketTypeForVariant(Variant, Direction) != WallSocketType)
						{
							Cell.Options.RemoveAtSwap(OptionIndex);
							bChanged = true;
						}
					}
				}
			}

			if (Cell.Options.Num() == 0)
			{
				UE_LOG(LogTemp, Warning, TEXT("WFC Solver: cell (%d,%d) lost all options during boundary constraints"), X, Y);
				return false;
			}

			if (bChanged)
			{
				Cell.bCollapsed = (Cell.Options.Num() == 1);
				PropagationQueue.Enqueue(CellIndex);
			}
		}
	}

	return true;
}

bool FWFCGridSolver::ValidateMandatoryTiles(TQueue<int32>& PropagationQueue, FRandomStream& RandomStream)
{
	auto ContainsTileInCell = [&](int32 CellIndex, int32 TileIndex) -> bool
	{
		if (!Cells.IsValidIndex(CellIndex))
		{
			return false;
		}

		const FCellState& Cell = Cells[CellIndex];
		for (const FWFCTileVariant& Variant : Cell.Options)
		{
			if (Variant.TileIndex == TileIndex)
			{
				return true;
			}
		}
		return false;
	};

	auto BuildPreferredCells = [&](bool bForStart) -> TArray<int32>
	{
		TArray<int32> Ordered;
		if (GridWidth <= 0 || GridHeight <= 0)
		{
			return Ordered;
		}

		const int32 BottomLeft = GetCellIndex(0, 0, GridWidth);
		const int32 BottomRight = GetCellIndex(GridWidth - 1, 0, GridWidth);
		const int32 TopLeft = GetCellIndex(0, GridHeight - 1, GridWidth);
		const int32 TopRight = GetCellIndex(GridWidth - 1, GridHeight - 1, GridWidth);

		if (bForStart)
		{
			Ordered.Add(BottomLeft);
			Ordered.AddUnique(BottomRight);
			Ordered.AddUnique(TopLeft);
			Ordered.AddUnique(TopRight);
		}
		else
		{
			Ordered.Add(TopRight);
			Ordered.AddUnique(TopLeft);
			Ordered.AddUnique(BottomRight);
			Ordered.AddUnique(BottomLeft);
		}

		for (int32 Y = 0; Y < GridHeight; ++Y)
		{
			for (int32 X = 0; X < GridWidth; ++X)
			{
				const bool bIsPerimeter = (X == 0 || X == GridWidth - 1 || Y == 0 || Y == GridHeight - 1);
				if (!bIsPerimeter)
				{
					continue;
				}

				const int32 CellIndex = GetCellIndex(X, Y, GridWidth);
				Ordered.AddUnique(CellIndex);
			}
		}

		return Ordered;
	};

	auto FindPreferredCell = [&](const TArray<int32>& PreferredCells, int32 TileIndex, int32 ForbiddenCell) -> int32
	{
		for (int32 CellIndex : PreferredCells)
		{
			if (CellIndex == ForbiddenCell)
			{
				continue;
			}
			if (ContainsTileInCell(CellIndex, TileIndex))
			{
				return CellIndex;
			}
		}
		return INDEX_NONE;
	};

	auto FindAnyCell = [&](int32 TileIndex, int32 ForbiddenCell) -> int32
	{
		for (int32 CellIndex = 0; CellIndex < Cells.Num(); ++CellIndex)
		{
			if (CellIndex == ForbiddenCell)
			{
				continue;
			}
			if (ContainsTileInCell(CellIndex, TileIndex))
			{
				return CellIndex;
			}
		}
		return INDEX_NONE;
	};

	const TArray<int32> StartPreferred = BuildPreferredCells(true);
	int32 StartCellIndex = FindPreferredCell(StartPreferred, StartTileIndex, INDEX_NONE);
	if (StartCellIndex == INDEX_NONE)
	{
		StartCellIndex = FindAnyCell(StartTileIndex, INDEX_NONE);
	}

	if (StartCellIndex == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("WFC Solver: start tile has no valid placement."));
		return false;
	}

	const TArray<int32> BossPreferred = BuildPreferredCells(false);
	int32 BossCellIndex = FindPreferredCell(BossPreferred, BossTileIndex, StartCellIndex);
	if (BossCellIndex == INDEX_NONE)
	{
		BossCellIndex = FindAnyCell(BossTileIndex, StartCellIndex);
	}

	if (BossCellIndex == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("WFC Solver: boss tile has no distinct placement from start."));
		return false;
	}

	auto HasInteriorDoor = [&](int32 CellIndex, const FWFCTileVariant& Variant) -> bool
	{
		const int32 X = CellIndex % GridWidth;
		const int32 Y = CellIndex / GridWidth;

		for (EWFCSocketDirection Direction : {EWFCSocketDirection::North, EWFCSocketDirection::East, EWFCSocketDirection::South, EWFCSocketDirection::West})
		{
			if (GetSocketTypeForVariant(Variant, Direction) != DoorSocketType)
			{
				continue;
			}

			const FIntPoint Offset = DirectionToOffset(Direction);
			const int32 NX = X + Offset.X;
			const int32 NY = Y + Offset.Y;
			if (IsInside(NX, NY, GridWidth, GridHeight))
			{
				return true;
			}
		}

		return false;
	};

	auto SelectVariantForTile = [&](int32 CellIndex, int32 TileIndex, bool bRequireInteriorDoor) -> FWFCTileVariant
	{
		const FCellState& Cell = Cells[CellIndex];
		TArray<FWFCTileVariant> Variants;
		for (const FWFCTileVariant& Variant : Cell.Options)
		{
			if (Variant.TileIndex == TileIndex)
			{
				Variants.Add(Variant);
			}
		}

		if (Variants.Num() == 0)
		{
			return FWFCTileVariant{};
		}

		if (bRequireInteriorDoor)
		{
			TArray<FWFCTileVariant> InteriorVariants;
			for (const FWFCTileVariant& Variant : Variants)
			{
				if (HasInteriorDoor(CellIndex, Variant))
				{
					InteriorVariants.Add(Variant);
				}
			}

			if (InteriorVariants.Num() > 0)
			{
				Variants = MoveTemp(InteriorVariants);
			}
		}

		const int32 Choice = RandomStream.RandRange(0, Variants.Num() - 1);
		return Variants[Choice];
	};

	const FWFCTileVariant StartVariant = SelectVariantForTile(StartCellIndex, StartTileIndex, true);
	if (StartVariant.TileIndex == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("WFC Solver: start cell %d lost start tile variants."), StartCellIndex);
		return false;
	}

	if (!CollapseCell(StartCellIndex, StartVariant, PropagationQueue))
	{
		UE_LOG(LogTemp, Warning, TEXT("WFC Solver: failed to collapse start cell at index %d"), StartCellIndex);
		return false;
	}
	ForcedStartCellIndex = StartCellIndex;

	for (int32 Index = 0; Index < Cells.Num(); ++Index)
	{
		if (Index == StartCellIndex)
		{
			continue;
		}
		if (!RemoveTileIndexFromCell(Index, StartTileIndex, PropagationQueue))
		{
			UE_LOG(LogTemp, Warning, TEXT("WFC Solver: removing start tile from cell %d emptied options"), Index);
			return false;
		}
	}

	const FWFCTileVariant BossVariant = SelectVariantForTile(BossCellIndex, BossTileIndex, true);
	if (BossVariant.TileIndex == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("WFC Solver: boss cell %d lost boss tile variants."), BossCellIndex);
		return false;
	}

	if (!CollapseCell(BossCellIndex, BossVariant, PropagationQueue))
	{
		UE_LOG(LogTemp, Warning, TEXT("WFC Solver: failed to collapse boss cell at index %d"), BossCellIndex);
		return false;
	}
	ForcedBossCellIndex = BossCellIndex;

	for (int32 Index = 0; Index < Cells.Num(); ++Index)
	{
		if (Index == BossCellIndex)
		{
			continue;
		}
		if (!RemoveTileIndexFromCell(Index, BossTileIndex, PropagationQueue))
		{
			UE_LOG(LogTemp, Warning, TEXT("WFC Solver: removing boss tile from cell %d emptied options"), Index);
			return false;
		}
	}

	return true;
}
