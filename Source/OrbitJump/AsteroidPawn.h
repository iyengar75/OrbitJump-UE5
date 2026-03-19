// AsteroidPawn.h — Player-controlled asteroid with orbit/jump mechanics
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "OrbitJumpTypes.h"
#include "AsteroidPawn.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UNiagaraComponent;
class UInputAction;
class UInputMappingContext;
class APlanetActor;
class AOrbitJumpGameMode;

/**
 * The player asteroid.
 *
 * Core loop:
 *  1. Orbits a planet (kinematic, position driven by APlanetActor).
 *  2. Player taps → released tangentially with orbital velocity.
 *  3. Flies freely (physics) until captured by another planet's trigger.
 *
 * Ported from Unity Asteroid.cs + AsteroidOffScreenDetector.cs.
 */
UCLASS(Blueprintable)
class ORBITJUMP_API AAsteroidPawn : public APawn, public IOrbitingObject
{
	GENERATED_BODY()

public:
	AAsteroidPawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// ------------------------------------------------------------------
	// IOrbitingObject interface
	// ------------------------------------------------------------------

	virtual void Capture(APlanetActor* Planet) override;
	virtual void Release() override;
	virtual bool GetIsOrbiting() const override { return CurrentPlanet != nullptr; }

	// ------------------------------------------------------------------
	// Components
	// ------------------------------------------------------------------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> SphereCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> AsteroidMesh;

	/** Niagara trail effect — assign in Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNiagaraComponent> TrailEffect;

	// ------------------------------------------------------------------
	// Jump tuning
	// ------------------------------------------------------------------

	/** Speed of free-space jump (upward) when not orbiting.  Unity 15 * 100. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump")
	float JumpSpeed;

	/** Cooldown after releasing from orbit before another jump is allowed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump")
	float ReleaseCooldown;

	/** Brief immunity after release so the same planet doesn't re-capture instantly. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump")
	float CaptureImmunityAfterRelease;

	// ------------------------------------------------------------------
	// Safety
	// ------------------------------------------------------------------

	/** If asteroid falls below this Y, perform a safety reset.  Unity -6.43 * 100. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety")
	float MinYPosition;

	/** Position to snap back to when no planet is available. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety")
	FVector ResetPosition;

	// ------------------------------------------------------------------
	// Off-screen detection (ports AsteroidOffScreenDetector)
	// ------------------------------------------------------------------

	/** Seconds the asteroid can be off-screen before triggering game-over. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Off-Screen")
	float OutsideThreshold;

	// ------------------------------------------------------------------
	// State queries
	// ------------------------------------------------------------------

	/** True while orbiting a planet. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "State")
	bool IsOrbiting() const { return CurrentPlanet != nullptr; }

	/** The planet we are currently orbiting (nullptr if free). */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "State")
	APlanetActor* GetCurrentPlanet() const { return CurrentPlanet; }

	/** Remaining capture-immunity time (seconds). */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "State")
	float GetCaptureImmunityTimer() const { return CaptureImmunityTimer; }

	// ------------------------------------------------------------------
	// Enhanced Input
	// ------------------------------------------------------------------

	/** Input mapping context for Jump / Touch. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> InputMappingContext;

	/** Jump / tap input action. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	// ------------------------------------------------------------------
	// Delegates
	// ------------------------------------------------------------------

	/** Fired every time a jump is performed. */
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnAsteroidJumped OnAsteroidJumped;

	// ------------------------------------------------------------------
	// Public helpers for external systems
	// ------------------------------------------------------------------

	/** Hide visuals & disable collision (called on game-over). */
	UFUNCTION(BlueprintCallable, Category = "State")
	void DisableAsteroid();

	/** Re-enable visuals & collision (called on restart). */
	UFUNCTION(BlueprintCallable, Category = "State")
	void EnableAsteroid();

protected:
	/** Execute a jump: release from orbit tangentially, or jump upward if free. */
	void PerformJump();

	/** Bound to the Enhanced Input jump action. */
	void HandleJumpInput();

	/** Safety reset if asteroid falls below MinYPosition. */
	void HandleSafetyReset();

	/** Off-screen detection tick. */
	void HandleOffScreenDetection(float DeltaTime);

	/** Check whether the asteroid mesh is inside the camera frustum. */
	bool IsVisibleFromCamera() const;

private:
	/** Planet we are currently orbiting (nullptr = free flight). */
	UPROPERTY()
	TObjectPtr<APlanetActor> CurrentPlanet;

	/** Cached game mode. */
	UPROPERTY()
	TObjectPtr<AOrbitJumpGameMode> GameModeRef;

	/** Current velocity while in free flight (simulated manually; no UE physics). */
	FVector Velocity;

	float CooldownTimer;
	float CaptureImmunityTimer;

	// Off-screen tracking
	float TimeOutsideCamera;
	bool bHasTriggeredOffScreen;
};
