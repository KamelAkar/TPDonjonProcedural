#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WFCSolver/WFCSolver.h"
#include "WFCDungeonGenerator.generated.h"

UCLASS()
class TPDONJONPROC_API AWFCDungeonGenerator : public AActor
{
	GENERATED_BODY()

public:
	AWFCDungeonGenerator();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC")
	const UWFCTileSet* TileSet = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC", meta = (ClampMin = "1", ClampMax = "32"))
	int32 GridWidth = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC", meta = (ClampMin = "1", ClampMax = "32"))
	int32 GridHeight = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC", meta = (ClampMin = "100.0"))
	float CellSize = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC", meta = (ClampMin = "1"))
	int32 MaxAttempts = 32;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC")
	int32 Seed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC")
	bool bAutoGenerateOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC|Debug")
	bool bDrawDebugBoxes = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC|Debug")
	float DebugBoxHeight = 50.0f;

	UFUNCTION(BlueprintCallable, Category = "WFC")
	bool GenerateDungeon();

	UFUNCTION(BlueprintCallable, Category = "WFC")
	void ClearDungeon();

	UFUNCTION(BlueprintCallable, Category = "WFC")
	const FWFCGenerationResult& GetLastGenerationResult() const { return LastGenerationResult; }

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TArray<AActor*> SpawnedTiles;

	UPROPERTY()
	FWFCGenerationResult LastGenerationResult;

	bool SpawnTilesFromResult(const FWFCGenerationResult& Result);
	void DrawDebugForCell(const FWFCCellPlacement& Cell) const;
};
