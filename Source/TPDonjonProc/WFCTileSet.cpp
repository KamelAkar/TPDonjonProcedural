#include "WFCTileSet.h"

FPrimaryAssetId UWFCTileSet::GetPrimaryAssetId() const
{
	static const FPrimaryAssetType AssetType(TEXT("WFCTileSet"));
	return FPrimaryAssetId(AssetType, GetFName());
}
