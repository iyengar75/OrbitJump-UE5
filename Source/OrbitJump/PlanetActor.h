// PlanetActor.h — Orbiting planet that captures asteroids and rubble
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OrbitJumpTypes.h"
#include "PlanetActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProceduralMeshComponent;
class AAsteroidPawn;
class ARubbleActor;

/**
 * A planet in the OrbitJump world.
 *
 * Responsibilities:
 *  - Orbit any captured IOrbitingObject around itself each tick.
 *  - Capture asteroids / rubble that enter its trigger sphere.
 *  - Draw a procedural orbit ring.
 *  - Optionally trigger endless generation when it captures the asteroid.
 *  - Support orbit-transition (asteroid smoothly swaps to an overlapping planet).
 *
 * Implements IPooledObject so it can be recycled by the ObjectPoolSubsystem.
 *
 * Ported from Unity Planet.cs.
 */
UCLASS(Blueprintable)
class ORBITJUMP_API APlanetActor : public AActor, public IPooledObject
{
	GENERATED_BODY()

public:
	APlanetActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void OnConstruction(const FTransform& Transform) override;

	// ------------------------------------------------------------------
	// IPooledObject
	// ------------------------------------------------------------------

	virtual void OnObjectSpawn() override;

	// ------------------------------------------------------------------
	// Components
	// ------------------------------------------------------------------

	/** Root collision sphere (trigger) — sized to the visual mesh. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> TriggerSphere;

	/** The visible planet mesh. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlanetMesh;

	/** Procedural orbit ring mesh drawn at runtime. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> OrbitRingMesh;

	// ------------------------------------------------------------------
	// Orbit settings
	// ------------------------------------------------------------------

	/** Radius of the orbit path (cm).  Unity 5 * 100. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit")
	float OrbitRadius;

	/** Degrees per second the orbiting objects rotate.  Same units as Unity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit")
	float OrbitSpeed;

	/** Which plane the orbit lies in. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit")
	EOrbitPlane OrbitPlane;

	/** If true, orbit direction is reversed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit")
	bool bCounterClockwise;

	// ------------------------------------------------------------------
	// Capture
	// ------------------------------------------------------------------

	/** Gameplay tuning / fallback capture radius (cm).  Unity 8 * 100. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capture")
	float CaptureDistance;

	/** Whether capture is currently allowed (disabled during spawn transitions). */
	UPROPERTY(BlueprintReadOnly, Category = "Capture")
	bool bCanCapture;

	// ------------------------------------------------------------------
	// Orbit transition (asteroid auto-swap between overlapping planets)
	// ------------------------------------------------------------------

	/** Probability [0-1] that a nearby orbit intersection triggers a swap. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit Transition", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TransitionChance;

	/** Time (seconds) the smooth transition takes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit Transition")
	float TransitionDuration;

	/** Minimum seconds between consecutive transitions. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbit Transition")
	float TransitionCooldown;

	// ------------------------------------------------------------------
	// Visuals
	// ------------------------------------------------------------------

	/** Colour of the orbit ring. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals")
	FLinearColor OrbitColor;

	/** Width of the orbit ring (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals")
	float LineWidth;

	/** If true, skip drawing the orbit ring. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals")
	bool bNoOrbitRing;

	// ------------------------------------------------------------------
	// Generation
	// ------------------------------------------------------------------

	/** When true, capturing the asteroid triggers OnGenerationNeeded. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Generation")
	bool bGenerateNewPlanetsOnCapture;

	// ------------------------------------------------------------------
	// Runtime state
	// ------------------------------------------------------------------

	/** All objects currently orbiting this planet. */
	UPROPERTY(BlueprintReadOnly, Category = "Runtime")
	TArray<TObjectPtr<AActor>> OrbitingObjects;

	// ------------------------------------------------------------------
	// Public API
	// ------------------------------------------------------------------

	/** Release a specific asteroid from orbit. */
	UFUNCTION(BlueprintCallable, Category = "Orbit")
	void ReleaseAsteroid(AAsteroidPawn* Asteroid);

	/** Release a specific rubble from orbit. */
	UFUNCTION(BlueprintCallable, Category = "Orbit")
	void ReleaseRubble(ARubbleActor* Rubble);

	/** Local axis for the current OrbitPlane. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Orbit")
	FVector GetLocalAxis() const;

	/** Effective orbit radius in world space (accounts for actor scale). */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Orbit")
	float GetEffectiveOrbitRadius() const;

	/** Enable / disable capture (used during spawn transitions). */
	UFUNCTION(BlueprintCallable, Category = "Capture")
	void SetCanCapture(bool bEnabled);

	// ------------------------------------------------------------------
	// Delegates
	// ------------------------------------------------------------------

	/** Broadcast when this planet captures the asteroid and generation is needed. */
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnGenerationNeeded OnGenerationNeeded;

	/** Broadcast when this planet captures the asteroid. */
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnAsteroidCaptured OnPlanetCapturedAsteroid;

	/** Static-style delegate so any listener can hear about any planet capture. */
	static FOnAsteroidCaptured OnAsteroidCapturedStatic;

protected:
	// ------------------------------------------------------------------
	// Overlap
	// ------------------------------------------------------------------

	UFUNCTION()
	void OnTriggerOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	/** Attempt to capture an overlapping actor. */
	void TryCaptureFromTrigger(AActor* OtherActor);

	/** Internal capture of any IOrbitingObject. */
	void CaptureObject(AActor* Obj);

	// ------------------------------------------------------------------
	// Orbit tick
	// ------------------------------------------------------------------

	/** Rotate all orbiting objects and enforce radius. */
	void TickOrbit(float DeltaTime);

	/** Handle in-progress asteroid transition. */
	void HandleAsteroidTransition(AAsteroidPawn* Asteroid, const FVector& Axis, float DeltaTime);

	/** Closest point on another planet's orbit to a given position. */
	FVector GetPointOnOrbit(const APlanetActor* OtherPlanet, const FVector& CurrentPos) const;

	/** Try to initiate an orbit-intersection swap. */
	void TryOrbitIntersectionSwap();

	// ------------------------------------------------------------------
	// Visuals
	// ------------------------------------------------------------------

	/** Rebuild the procedural orbit ring mesh. */
	void SetupOrbitRing();

	/** Sync the trigger sphere radius to the visual mesh bounds. */
	void SyncColliderToVisualMesh();

private:
	/** Original orbit plane set in the editor (restored on pool spawn). */
	EOrbitPlane OriginalOrbitPlane;

	/** Stored initial rotation. */
	FRotator InitialRotation;

	// Transition state
	bool bIsTransitioning;
	TObjectPtr<APlanetActor> TransitionTargetPlanet;
	FVector TransitionStartPos;
	float TransitionProgress;
	float LastTransitionTime;

	/** World-space radius of the visual mesh (for collider sizing). */
	float VisualWorldRadius;

	/** Cached max component of actor world scale. */
	float GetMaxWorldScale() const;
};
