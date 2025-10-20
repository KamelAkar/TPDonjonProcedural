#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "WFCSolver/WFCSolver.h"
#include "WFCBlueprintLibrary.generated.h"

UCLASS()
class TPDONJONPROC_API UWFCBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "WFC")
	static FWFCGenerationResult GenerateWFCDungeon(const UWFCTileSet* TileSet, int32 Width = 6, int32 Height = 6, int32 MaxAttempts = 25, int32 Seed = 0);
};
