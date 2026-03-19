// SpawnBodiesComponent.h — Spawns rubble and fuel cans from the object pool
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "OrbitJumpTypes.h"
#include "SpawnBodiesComponent.generated.h"

class UObjectPoolSubsystem;
class UEndlessGenerationSubsystem;

/**
 * Spawns rubble and fuel cans at random screen-space positions each
 * generation cycle.
 *
 * Attach to any actor in the level (e.g. a manager actor placed in the map
 * or the GameState).  On BeginPlay it does an initial spawn; then it
 * re-spawns every time FOnObjectsSpawnStart fires (new generation).
 *
 * Spawn positions are projected from viewport space to the 2.5D play plane
 * at FixedYPosition, with a sphere-overlap check to avoid placing objects
 * too close to existing geometry.
 *
 * Ported from Unity SpawnBodies.cs.
 */
UCLASS(ClassGroup = (OrbitJump), meta = (BlueprintSpawnableComponent))
class ORBITJUMP_API USpawnBodiesComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USpawnBodiesComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// ------------------------------------------------------------------
	// Configuration
	// ------------------------------------------------------------------

	/** Number of rubble pieces spawned per generation cycle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawning")
	int32 RubblesPerSpawn;

	/** Number of fuel cans spawned per generation cycle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawning")
	int32 FuelCansPerSpawn;

	/** Fixed depth position for the 2.5D play plane (cm).  Unity Z 7.9 * 100 = 790. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2.5D Plane")
	float FixedYPosition;

	/** Distance from the camera at which objects are spawned (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn Area")
	float SpawnDistanceFromCamera;

	/** Fraction of screen edge to pad so objects don't spawn right at the border. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn Area", meta = (ClampMin = "0.05", ClampMax = "0.45"))
	float ScreenEdgePadding;

	/** Minimum separation between spawned objects and existing world geometry (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety")
	float MinDistanceToOtherObjects;

	/** Maximum number of random placement attempts before giving up. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety")
	int32 MaxPlacementAttempts;

	/** Pool tag for rubble actors. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool Tags")
	FName RubblePoolTag;

	/** Pool tag for fuel can actors. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool Tags")
	FName FuelCanPoolTag;

	// ------------------------------------------------------------------
	// API
	// ------------------------------------------------------------------

	/** Spawn all rubble and fuel cans for one cycle. */
	UFUNCTION(BlueprintCallable, Category = "Spawning")
	void SpawnAll();

private:
	/** Callback when a new generation cycle starts. */
	void OnGenerationStarted();

	/** Find a valid spawn position in viewport space, projected to the play plane. */
	FVector FindValidSpawnPosition() const;

	/** Spawn a single rubble from the pool at the given position. */
	void SpawnRubble(const FVector& Position);

	/** Spawn a single fuel can from the pool at the given position. */
	void SpawnFuelCan(const FVector& Position);

	UPROPERTY()
	TObjectPtr<UObjectPoolSubsystem> PoolSubsystem;
};
