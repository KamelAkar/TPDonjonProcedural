#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "UObject/SoftObjectPtr.h"
#include "WFCTileSet.generated.h"

UENUM(BlueprintType)
enum class EWFCSocketDirection : uint8
{
	North	UMETA(DisplayName = "North"),
	East	UMETA(DisplayName = "East"),
	South	UMETA(DisplayName = "South"),
	West	UMETA(DisplayName = "West")
};

USTRUCT(BlueprintType)
struct FWFCSocket
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WFC")
	EWFCSocketDirection Direction = EWFCSocketDirection::North;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WFC")
	bool bIsDoor = false;
};

USTRUCT(BlueprintType)
struct FWFCTileDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC")
	FName TileId = NAME_None;

	/** Actor or Blueprint class spawned when this tile collapses. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC")
	TSoftClassPtr<AActor> TileClass;

	/** Fixed sockets for this tile; rotations are not generated automatically. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC")
	TArray<FWFCSocket> Sockets;

	/** Relative weight used by the solver when selecting a tile. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC", meta = (ClampMin = "0.01"))
	float Weight = 1.0f;

	/** If true, the solver may rotate this tile in 90 degree increments. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC")
	bool bAllowRotation = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC")
	bool bIsStart = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC")
	bool bIsBoss = false;
};

/**
 * Catalog of available WFC tiles used by the procedural dungeon generator.
 */
UCLASS(BlueprintType)
class TPDONJONPROC_API UWFCTileSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WFC")
	TArray<FWFCTileDefinition> Tiles;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
};
