// RubbleActor.h — Orbiting space rubble / debris hazard
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OrbitJumpTypes.h"
#include "RubbleActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class APlanetActor;

/**
 * A piece of space rubble that can orbit planets and collide with the player.
 *
 * Behaviour:
 *  - When free-floating: tumbles and drifts on a 2.5D plane.
 *  - When orbiting: position driven by APlanetActor, may auto-release.
 *  - Collision with the asteroid triggers game-over.
 *  - Disables itself after being off-camera for DisableDelay seconds.
 *
 * Implements IOrbitingObject so planets can capture/release it.
 *
 * Ported from Unity Rubble.cs.
 */
UCLASS(Blueprintable)
class ORBITJUMP_API ARubbleActor : public AActor, public IOrbitingObject
{
	GENERATED_BODY()

public:
	ARubbleActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	// ------------------------------------------------------------------
	// IOrbitingObject
	// ------------------------------------------------------------------

	virtual void Capture(APlanetActor* Planet) override;
	virtual void Release() override;
	virtual bool GetIsOrbiting() const override { return CurrentPlanet != nullptr; }

	// ------------------------------------------------------------------
	// Components
	// ------------------------------------------------------------------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> RubbleMesh;

	// ------------------------------------------------------------------
	// Auto-release from orbit
	// ------------------------------------------------------------------

	/** Minimum seconds before an auto-release check fires. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Release")
	float MinReleaseInterval;

	/** Maximum seconds before an auto-release check fires. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Release")
	float MaxReleaseInterval;

	/** Probability [0-1] of releasing on each check. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Release", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ReleaseChance;

	// ------------------------------------------------------------------
	// Off-camera disable
	// ------------------------------------------------------------------

	/** Seconds off-screen before the rubble deactivates itself. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Off-Camera")
	float DisableDelay;

	// ------------------------------------------------------------------
	// Free-float tumble
	// ------------------------------------------------------------------

	/** Which axes to tumble on. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tumble")
	ETumbleAxes TumbleAxes;

	/** Minimum tumble speed (degrees/sec). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tumble")
	float TumbleSpeedMin;

	/** Maximum tumble speed (degrees/sec). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tumble")
	float TumbleSpeedMax;

	// ------------------------------------------------------------------
	// Free-float drift (2.5D)
	// ------------------------------------------------------------------

	/** Which plane to drift in. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift")
	ETumbleAxes DriftAxes;

	/** Minimum drift speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift")
	float DriftSpeedMin;

	/** Maximum drift speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift")
	float DriftSpeedMax;

	// ------------------------------------------------------------------
	// State queries
	// ------------------------------------------------------------------

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "State")
	bool IsOrbiting() const { return CurrentPlanet != nullptr; }

	// ------------------------------------------------------------------
	// Delegates
	// ------------------------------------------------------------------

	/** Fired when this rubble touches the asteroid (game-over trigger).  Static so GameMode can listen. */
	static FOnRubbleTouchedAsteroid OnRubbleTouchedAsteroidStatic;

	/** Instance-level event. */
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnRubbleTouchedAsteroid OnTouchedEvent;

protected:
	// ------------------------------------------------------------------
	// Collision
	// ------------------------------------------------------------------

	/** Called on overlap/hit with the asteroid.  Virtual so AFuelCanActor can override. */
	UFUNCTION()
	virtual void OnCollisionOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	// ------------------------------------------------------------------
	// Internal helpers
	// ------------------------------------------------------------------

	void HandleVisibility(float DeltaTime);
	void HandleAutoRelease();
	void ScheduleNextReleaseCheck();
	void ReleaseFromOrbitWithVelocity();
	void RandomizeTumble();
	void RandomizeDrift();
	bool IsVisibleFromCamera() const;

	/** The planet this rubble is orbiting (nullptr = free). */
	UPROPERTY()
	TObjectPtr<APlanetActor> CurrentPlanet;

	FVector TumbleAngularVelocity;
	FVector DriftVelocity;

private:
	float NextReleaseCheckTime;
	float TimeSinceLastVisible;
	bool bWasVisibleLastFrame;
};
