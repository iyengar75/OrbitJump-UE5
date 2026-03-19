// OrbitJumpTypes.h — Common types, enums, delegates, and constants for OrbitJump
#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "OrbitJumpTypes.generated.h"

// ---------------------------------------------------------------------------
// Enums
// ---------------------------------------------------------------------------

/** Orbit plane selection — mirrors Unity's Planet.OrbitPlane */
UENUM(BlueprintType)
enum class EOrbitPlane : uint8
{
	XY_Vertical      UMETA(DisplayName = "XY Vertical (axis = Forward)"),
	YZ_Vertical      UMETA(DisplayName = "YZ Vertical (axis = Right)"),
	XZ_Horizontal    UMETA(DisplayName = "XZ Horizontal (axis = Up)")
};

/** Tumble / drift axis pair for rubble */
UENUM(BlueprintType)
enum class ETumbleAxes : uint8
{
	YZ UMETA(DisplayName = "YZ"),
	XY UMETA(DisplayName = "XY")
};

/** Game state */
UENUM(BlueprintType)
enum class EOrbitJumpGameState : uint8
{
	Playing,
	GameOver
};

// ---------------------------------------------------------------------------
// Delegates (multicast so multiple listeners can bind)
// ---------------------------------------------------------------------------

/** Fired when the asteroid performs a jump (release from orbit or free jump). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAsteroidJumped);

/** Fired when a planet captures the asteroid.  Param: the capturing planet. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAsteroidCaptured, AActor*, CapturingPlanet);

/** Fired when any game-over condition is met. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGameOver);

/** Fired when the destination planet is reached and new formations are needed. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGenerationNeeded);

/** Fired at the start of a spawn / slide transition. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnObjectsSpawnStart);

/** Fired at the end of a spawn / slide transition. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnObjectsSpawnEnd);

/** Fired when the fuel / tap count changes.  Param: new count. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTapCountChanged, int32, NewTapCount);

/** Fired when a fuel can is collected. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFuelCollected);

/** Fired when an asteroid is sucked by a black hole.  Param: the asteroid. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBlackHoleSuckedAsteroid, AActor*, Asteroid);

/** Fired when rubble touches the asteroid (game-over trigger). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRubbleTouchedAsteroid);

/** Fired when asteroid is off-screen too long. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAsteroidOffScreenTooLong);

// ---------------------------------------------------------------------------
// Object Pooling — FPoolItem
// ---------------------------------------------------------------------------

/** Single entry in an object pool configuration. */
USTRUCT(BlueprintType)
struct ORBITJUMP_API FPoolItem
{
	GENERATED_BODY()

	/** Lookup tag used by SpawnFromPool (e.g. "Rubble", "FuelCan", "Egypt_Planet"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	FName Tag;

	/** The actor class to spawn for this pool. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	TSubclassOf<AActor> ActorClass;

	/** Number of instances to pre-spawn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool", meta = (ClampMin = "1"))
	int32 PoolSize = 5;
};

// ---------------------------------------------------------------------------
// Constants  (Unity units * 100 = UE cm)
// ---------------------------------------------------------------------------

namespace OrbitJumpConstants
{
	/** Z depth for the 2.5D play plane (Unity 7.9 * 100). */
	constexpr float FIXED_Z_POSITION = 790.0f;

	/** Default move speed for sliding formations (Unity 5 * 100). */
	constexpr float MOVE_SPEED = 500.0f;
}

// ---------------------------------------------------------------------------
// Interfaces — IOrbitingObject
// ---------------------------------------------------------------------------

UINTERFACE(MinimalAPI, Blueprintable)
class UOrbitingObject : public UInterface
{
	GENERATED_BODY()
};

/**
 * Any actor that can orbit a planet (Asteroid, Rubble, FuelCan).
 * Mirrors Unity's IOrbitingObject interface.
 */
class ORBITJUMP_API IOrbitingObject
{
	GENERATED_BODY()

public:
	/** Called by the planet when this object is captured into orbit. */
	virtual void Capture(class APlanetActor* Planet) = 0;

	/** Called when this object is released from orbit. */
	virtual void Release() = 0;

	/** Whether this object is currently in orbit around a planet. */
	virtual bool GetIsOrbiting() const = 0;
};

// ---------------------------------------------------------------------------
// Interfaces — IPooledObject
// ---------------------------------------------------------------------------

UINTERFACE(MinimalAPI, Blueprintable)
class UPooledObject : public UInterface
{
	GENERATED_BODY()
};

/**
 * Any actor managed by the object pool.
 * Mirrors Unity's IPooledObject interface.
 */
class ORBITJUMP_API IPooledObject
{
	GENERATED_BODY()

public:
	/** Called each time the object is pulled from the pool and activated. */
	virtual void OnObjectSpawn() = 0;
};

// ---------------------------------------------------------------------------
// Helper — Orbit axis from EOrbitPlane
// ---------------------------------------------------------------------------

namespace OrbitJumpHelpers
{
	/** Returns the local rotation axis for a given orbit plane. */
	inline FVector GetLocalAxis(EOrbitPlane Plane)
	{
		switch (Plane)
		{
		case EOrbitPlane::XY_Vertical:   return FVector::ForwardVector;   // +X in UE
		case EOrbitPlane::YZ_Vertical:   return FVector::RightVector;     // +Y in UE
		case EOrbitPlane::XZ_Horizontal: return FVector::UpVector;        // +Z in UE
		default:                         return FVector::UpVector;
		}
	}
}
