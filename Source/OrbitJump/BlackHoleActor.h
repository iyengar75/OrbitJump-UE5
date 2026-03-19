// BlackHoleActor.h — Black hole hazard that sucks and destroys objects
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OrbitJumpTypes.h"
#include "BlackHoleActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProceduralMeshComponent;
class UTimelineComponent;
class UCurveFloat;

/**
 * Black hole hazard.
 *
 * When an asteroid or rubble overlaps the trigger sphere the object is
 * sucked toward the centre over SuckDuration, scaled to zero, then
 * deactivated.  If the sucked object is the player asteroid a game-over
 * delegate fires.
 *
 * Ignores the asteroid while the EndlessGenerationSubsystem is in the
 * middle of a spawn/slide transition.
 *
 * Draws a visual orbit ring (magenta by default) identical in style to
 * APlanetActor's ring.
 *
 * Ported from Unity BlackHole.cs.
 */
UCLASS(Blueprintable)
class ORBITJUMP_API ABlackHoleActor : public AActor
{
	GENERATED_BODY()

public:
	ABlackHoleActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	// ------------------------------------------------------------------
	// Components
	// ------------------------------------------------------------------

	/** Trigger sphere — radius = CaptureDistance. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> TriggerSphere;

	/** Visual mesh of the black hole. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BlackHoleMesh;

	/** Procedural orbit ring (magenta). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> OrbitRingMesh;

	// ------------------------------------------------------------------
	// Suck settings
	// ------------------------------------------------------------------

	/** Radius of the trigger sphere (cm).  Unity 8 * ~25 ≈ 200 chosen for feel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Suck")
	float CaptureDistance;

	/** Time (seconds) the suck animation takes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Suck")
	float SuckDuration;

	// ------------------------------------------------------------------
	// Visual ring
	// ------------------------------------------------------------------

	/** Orbit ring display radius (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Ring")
	float OrbitRadius;

	/** Which plane the ring lies in. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Ring")
	EOrbitPlane OrbitPlane;

	/** Ring colour (default magenta). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Ring")
	FLinearColor OrbitColor;

	/** Ring line width (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Ring")
	float LineWidth;

	/** Number of segments in the ring circle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Ring", meta = (ClampMin = "16"))
	int32 Segments;

	/** Optional transform override for the ring centre (e.g. offset child mesh). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Ring")
	TObjectPtr<USceneComponent> VisualCenter;

	// ------------------------------------------------------------------
	// Delegates
	// ------------------------------------------------------------------

	/** Fired when the asteroid is sucked.  Static so any listener can subscribe. */
	static FOnBlackHoleSuckedAsteroid OnBlackHoleSuckedAsteroid;

protected:
	// ------------------------------------------------------------------
	// Overlap
	// ------------------------------------------------------------------

	UFUNCTION()
	void OnTriggerOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	/**
	 * Suck an overlapping object toward the centre.
	 * @param Obj          The actor to suck.
	 * @param bIsAsteroid  If true, fire the OnBlackHoleSuckedAsteroid delegate on completion.
	 */
	void SuckObject(AActor* Obj, bool bIsAsteroid);

	// ------------------------------------------------------------------
	// Visuals
	// ------------------------------------------------------------------

	/** Build the procedural orbit ring. */
	void SetupOrbitRing();

	/** Local rotation axis for the selected OrbitPlane. */
	FVector GetLocalAxis() const;

private:
	/** Cached position/rotation to detect movement and rebuild the ring. */
	FVector LastPosition;
	FRotator LastRotation;

	/** Float curve used internally for the suck timeline lerp. */
	UPROPERTY()
	TObjectPtr<UCurveFloat> SuckCurve;

	/** Track which objects are mid-suck to avoid double processing. */
	UPROPERTY()
	TSet<TObjectPtr<AActor>> SuckingActors;

	/** State for an actively-sucking object. */
	struct FSuckState
	{
		AActor* Target = nullptr;
		FVector StartPosition;
		FVector StartScale;
		float Elapsed = 0.0f;
		float Duration = 1.0f;
		bool bIsAsteroid = false;
		bool bActive = false;
	};

	/** All currently animating suck effects. */
	TArray<FSuckState> ActiveSucks;
};
