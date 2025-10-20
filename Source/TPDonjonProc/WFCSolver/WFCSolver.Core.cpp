#include "WFCSolver.h"

#include "Math/UnrealMathUtility.h"

FWFCGridSolver::FWFCGridSolver(const UWFCTileSet& InTileSet)
	: TileSet(InTileSet)
{
	BuildAllVariants();
}

void FWFCGridSolver::BuildAllVariants()
{
	AllVariants.Reset();

	for (int32 TileIndex = 0; TileIndex < TileSet.Tiles.Num(); ++TileIndex)
	{
		const FWFCTileDefinition& TileDef = TileSet.Tiles[TileIndex];
		const int32 RotationCount = TileDef.bAllowRotation ? 4 : 1;

		for (int32 Rotation = 0; Rotation < RotationCount; ++Rotation)
		{
			FWFCTileVariant Variant;
			Variant.TileIndex = TileIndex;
			Variant.RotationSteps = Rotation;
			AllVariants.Add(Variant);
		}
	}
}
