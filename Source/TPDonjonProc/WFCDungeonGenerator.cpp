#include "WFCDungeonGenerator.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Math/RotationMatrix.h"
#include "WFCBlueprintLibrary.h"

// Configure default generator behaviour.
AWFCDungeonGenerator::AWFCDungeonGenerator()
{
	PrimaryActorTick.bCanEverTick = false;
}

// Optionally trigger generation as soon as play begins.
void AWFCDungeonGenerator::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoGenerateOnBeginPlay)
	{
		GenerateDungeon();
	}
}

// Run the WFC solver and instantiate the resulting layout.
bool AWFCDungeonGenerator::GenerateDungeon()
{
	if (TileSet == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("WFC Generator: TileSet is null."));
		return false;
	}

	ClearDungeon();

	const FWFCGenerationResult Result = UWFCBlueprintLibrary::GenerateWFCDungeon(TileSet, GridWidth, GridHeight, MaxAttempts, Seed);
	LastGenerationResult = Result;

	if (!Result.bSuccess)
	{
		UE_LOG(LogTemp, Warning, TEXT("WFC Generator: Generation failed after %d attempts."), Result.Attempts);
		return false;
	}

	return SpawnTilesFromResult(Result);
}

// Destroy all previously spawned tiles.
void AWFCDungeonGenerator::ClearDungeon()
{
	for (AActor* SpawnedActor : SpawnedTiles)
	{
		if (IsValid(SpawnedActor))
		{
			SpawnedActor->Destroy();
		}
	}
	SpawnedTiles.Empty();
}

// Materialise each solved cell as an actor with the proper rotation.
bool AWFCDungeonGenerator::SpawnTilesFromResult(const FWFCGenerationResult& Result)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	bool bAllSpawned = true;
 
	const FVector Origin = GetActorLocation();
	const FRotator ActorRotation = GetActorRotation();
	const FRotationMatrix ActorRotationMatrix(ActorRotation);

	for (const FWFCCellPlacement& Cell : Result.Cells)
	{
		const FVector LocalOffset(Cell.GridCoord.X * CellSize, Cell.GridCoord.Y * CellSize, 0.0f);
		const FVector Location = Origin + ActorRotationMatrix.TransformVector(LocalOffset);
		const float Yaw = static_cast<float>(-Cell.RotationSteps) * 90.0f;
		const FRotator Rotation = ActorRotation + FRotator(0.0f, Yaw, 0.0f);

		TSubclassOf<AActor> TileClass = Cell.TileClass.LoadSynchronous();
		if (!TileClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("WFC Generator: TileClass for %s failed to load."), *Cell.TileId.ToString());
			bAllSpawned = false;
			continue;
		}

		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		AActor* SpawnedActor = World->SpawnActor<AActor>(TileClass, Location, Rotation, SpawnParams);
		if (!IsValid(SpawnedActor))
		{
			UE_LOG(LogTemp, Warning, TEXT("WFC Generator: Failed to spawn tile %s at %s."), *Cell.TileId.ToString(), *Location.ToString());
			bAllSpawned = false;
			continue;
		}

		SpawnedTiles.Add(SpawnedActor);

		/*
		if (bDrawDebugBoxes)
		{
			DrawDebugForCell(Cell);
		}
		*/
	}

	return bAllSpawned;
}

// Visualise cell placement to ease debugging.
void AWFCDungeonGenerator::DrawDebugForCell(const FWFCCellPlacement& Cell) const
{
	if (!bDrawDebugBoxes)
	{
		return;
	}

	const FVector Origin = GetActorLocation();
	const FRotator ActorRotation = GetActorRotation();
	const FRotationMatrix ActorRotationMatrix(ActorRotation);
	const FVector LocalCenter(Cell.GridCoord.X * CellSize, Cell.GridCoord.Y * CellSize, 0.0f);
	const FVector WorldCenter = Origin + ActorRotationMatrix.TransformVector(LocalCenter) + FVector(0.0f, 0.0f, DebugBoxHeight);
	const FVector Extents(CellSize * 0.5f, CellSize * 0.5f, DebugBoxHeight);

	FColor Color = FColor::Cyan;
	if (Cell.bIsStart)
	{
		Color = FColor::Green;
	}
	else if (Cell.bIsBoss)
	{
		Color = FColor::Red;
	}

	if (UWorld* World = GetWorld())
	{
		DrawDebugBox(World, WorldCenter, Extents, Color, false, 10.0f, 0, 5.0f);
	}
}
