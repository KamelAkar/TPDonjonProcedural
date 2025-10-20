#include "WFCBlueprintLibrary.h"

#include "Math/RandomStream.h"
#include "Misc/DateTime.h"

// Blueprint-friendly entry point wrapping the native solver.
FWFCGenerationResult UWFCBlueprintLibrary::GenerateWFCDungeon(const UWFCTileSet* TileSet, int32 Width, int32 Height, int32 MaxAttempts, int32 Seed)
{
	FWFCGenerationResult Result;

	if (TileSet == nullptr)
	{
		return Result;
	}

	FRandomStream RandomStream;
	if (Seed == 0)
	{
		const int32 TimeSeed = FDateTime::Now().GetTicks() & 0x7fffffff;
		RandomStream.Initialize(TimeSeed);
	}
	else
	{
		RandomStream.Initialize(Seed);
	}

	FWFCGridSolver Solver(*TileSet);
	const bool bSuccess = Solver.Generate(Width, Height, MaxAttempts, RandomStream, Result);
	return Result;
}
