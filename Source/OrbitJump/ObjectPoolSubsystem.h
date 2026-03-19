// ObjectPoolSubsystem.h — World subsystem for generic actor pooling
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "OrbitJumpTypes.h"
#include "ObjectPoolSubsystem.generated.h"

class UObjectPoolDataAsset;

/**
 * Pre-spawns and recycles actors to avoid runtime Spawn/Destroy overhead.
 *
 * Usage:
 *  1. Populate PoolDefinitions (from GameMode, DataAsset, or Blueprint).
 *  2. Call InitializePool() once during BeginPlay.
 *  3. Use SpawnFromPool(Tag, Transform) to pull an actor from the pool.
 *  4. Use ReturnToPool(Tag, Actor) to recycle it.
 *
 * Each actor pulled from the pool is:
 *  - Moved to the requested transform.
 *  - Made visible + collision enabled.
 *  - IPooledObject::OnObjectSpawn() called if the actor implements it.
 *
 * Ported from Unity EfficientSpawner.cs as a UWorldSubsystem so every
 * system can access it via GetWorld()->GetSubsystem<UObjectPoolSubsystem>().
 */
UCLASS()
class ORBITJUMP_API UObjectPoolSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override { return true; }

	// ------------------------------------------------------------------
	// Configuration
	// ------------------------------------------------------------------

	/** Pool definitions.  Populate before calling InitializePool(). */
	UPROPERTY()
	TArray<FPoolItem> PoolDefinitions;

	/**
	 * Optional: load pool configuration from a data asset.
	 * If set, its entries are appended to PoolDefinitions on InitializePool().
	 */
	UPROPERTY(EditAnywhere, Category = "Pool")
	TObjectPtr<UObjectPoolDataAsset> PoolDataAsset;

	// ------------------------------------------------------------------
	// API
	// ------------------------------------------------------------------

	/** Pre-spawn all actors in every pool.  Call once during BeginPlay. */
	UFUNCTION(BlueprintCallable, Category = "Pool")
	void InitializePool();

	/**
	 * Activate and reposition a pooled actor.
	 *
	 * @param Tag       Pool tag to pull from (e.g. "Rubble", "FuelCan", "Egypt_Planet").
	 * @param Position  World-space position.
	 * @param Rotation  World-space rotation.
	 * @return          The activated actor, or nullptr if pool is empty or tag unknown.
	 */
	UFUNCTION(BlueprintCallable, Category = "Pool")
	AActor* SpawnFromPool(FName Tag, const FVector& Position, const FRotator& Rotation);

	/** Deactivate and return an actor to its pool. */
	UFUNCTION(BlueprintCallable, Category = "Pool")
	void ReturnToPool(FName Tag, AActor* Actor);

	/** Check how many inactive actors remain in a given pool. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Pool")
	int32 GetAvailableCount(FName Tag) const;

private:
	/** Tag -> circular queue of deactivated actors. */
	TMap<FName, TArray<TObjectPtr<AActor>>> PoolMap;

	/** Track the next index for round-robin retrieval. */
	TMap<FName, int32> PoolIndices;
};

// ---------------------------------------------------------------------------
// Optional Data Asset for editor-authored pool configs
// ---------------------------------------------------------------------------

/**
 * Data asset that holds pool definitions so they can be assigned in the editor
 * without code changes.
 */
UCLASS(BlueprintType)
class ORBITJUMP_API UObjectPoolDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	TArray<FPoolItem> Pools;
};
