#pragma once

#include "CoreMinimal.h"
#include "../WFCTileSet.h"
#include "Containers/Queue.h"
#include "WFCSolver.generated.h"

namespace WFCSolverConstants
{
inline const FName WallSocketType(TEXT("Wall"));
inline const FName DoorSocketType(TEXT("Door"));
}

/**
 * Resulting placement for a single WFC cell.
 */
USTRUCT(BlueprintType)
struct FWFCCellPlacement
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "WFC")
	FIntPoint GridCoord = FIntPoint::ZeroValue;

	UPROPERTY(BlueprintReadOnly, Category = "WFC")
	FName TileId = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "WFC")
	TSoftClassPtr<AActor> TileClass;

	UPROPERTY(BlueprintReadOnly, Category = "WFC")
	bool bIsStart = false;

	UPROPERTY(BlueprintReadOnly, Category = "WFC")
	bool bIsBoss = false;

	UPROPERTY(BlueprintReadOnly, Category = "WFC")
	int32 RotationSteps = 0;
};

USTRUCT(BlueprintType)
struct FWFCGenerationResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "WFC")
	bool bSuccess = false;

	UPROPERTY(BlueprintReadOnly, Category = "WFC")
	FIntPoint GridSize = FIntPoint::ZeroValue;

	UPROPERTY(BlueprintReadOnly, Category = "WFC")
	int32 Attempts = 0;

	UPROPERTY(BlueprintReadOnly, Category = "WFC")
	TArray<FWFCCellPlacement> Cells;
};

/**
 * Minimal Wave Function Collapse solver tailored for a 2D dungeon grid.
 */
class FWFCGridSolver
{
public:
	explicit FWFCGridSolver(const UWFCTileSet& InTileSet);

	bool Generate(int32 Width, int32 Height, int32 MaxAttempts, FRandomStream& RandomStream, FWFCGenerationResult& OutResult);

private:
	struct FWFCTileVariant
	{
		int32 TileIndex = INDEX_NONE;
		int32 RotationSteps = 0;

		bool operator==(const FWFCTileVariant& Other) const
		{
			return TileIndex == Other.TileIndex && RotationSteps == Other.RotationSteps;
		}
	};

	struct FCellState
	{
		TArray<FWFCTileVariant> Options;
		bool bCollapsed = false;
	};

	const UWFCTileSet& TileSet;
	TArray<FCellState> Cells;
	TArray<FWFCTileVariant> AllVariants;
	int32 GridWidth = 0;
	int32 GridHeight = 0;
	int32 StartTileIndex = INDEX_NONE;
	int32 BossTileIndex = INDEX_NONE;
	int32 ForcedStartCellIndex = INDEX_NONE;
	int32 ForcedBossCellIndex = INDEX_NONE;

	bool InitializeGrid();
	void BuildAllVariants();
	bool ApplyBoundaryConstraints(TQueue<int32>& PropagationQueue);
	bool CollapseCell(int32 CellIndex, const FWFCTileVariant& Variant, TQueue<int32>& PropagationQueue);
	bool Propagate(TQueue<int32>& PropagationQueue);
	bool ReduceNeighborOptions(int32 SourceIndex, int32 NeighborIndex, EWFCSocketDirection DirectionFromSource, TQueue<int32>& PropagationQueue);
	bool RemoveVariantFromCell(int32 CellIndex, const FWFCTileVariant& Variant, TQueue<int32>& PropagationQueue);
	bool RemoveTileIndexFromCell(int32 CellIndex, int32 TileIndex, TQueue<int32>& PropagationQueue);
	bool ValidateMandatoryTiles(TQueue<int32>& PropagationQueue, FRandomStream& RandomStream);
	bool HasPathBetweenForcedTiles() const;

	int32 SelectNextCell(FRandomStream& RandomStream) const;
	FWFCTileVariant SelectWeightedVariant(int32 CellIndex, FRandomStream& RandomStream) const;

	FString DescribeCellOptions(int32 CellIndex) const;
	FName GetSocketTypeForVariant(const FWFCTileVariant& Variant, EWFCSocketDirection Direction) const;

	static int32 GetCellIndex(int32 X, int32 Y, int32 Width);
	static bool IsInside(int32 X, int32 Y, int32 Width, int32 Height);
	static FIntPoint DirectionToOffset(EWFCSocketDirection Direction);
	static EWFCSocketDirection Opposite(EWFCSocketDirection Direction);
	static EWFCSocketDirection RotateDirection(EWFCSocketDirection Direction, int32 RotationSteps);
	static FName GetSocketType(const FWFCTileDefinition& Tile, EWFCSocketDirection Direction);
};
